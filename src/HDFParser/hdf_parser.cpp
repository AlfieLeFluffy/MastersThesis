/*
    * File:         hdf_parser.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <iostream>
#include <limits>
#include <string>
#include <utility>

#if __has_include(<hdf5.h>)
    #include <hdf5.h>
#elif __has_include(<hdf5/serial/hdf5.h>)
    #include <hdf5/serial/hdf5.h>
#else
    #error "HDF5 headers not found; install HDF5 development headers and configure the include path"
#endif

#include "hdf_parser.hpp"

namespace HDFParserInternal
{
    template <herr_t (*CloseFunction)(hid_t)>
    class HdfHandle
    {
    public:
        hid_t id;
        explicit HdfHandle(hid_t id = -1) noexcept : id(id) {}
        ~HdfHandle()
        {
            if (id >= 0)
                CloseFunction(id);
        }

        HdfHandle(const HdfHandle&) = delete;
        HdfHandle& operator=(const HdfHandle&) = delete;

        hid_t get() const noexcept { return id; }
        explicit operator bool() const noexcept { return id >= 0; }
    };

    bool valid_dataset_path(const std::string& path)
    {
        return path.size() > 1 && path.front() == '/' && path.back() != '/' &&
            path.find("//") == std::string::npos;
    }

    bool create_parent_groups(hid_t file, const std::string& dataset_path)
    {
        std::size_t separator = 1;
        while ((separator = dataset_path.find('/', separator)) != std::string::npos) {
            const std::string group_path = dataset_path.substr(0, separator);
            if (H5Lexists(file, group_path.c_str(), H5P_DEFAULT) > 0) {
                ++separator;
                continue;
            }

            HdfHandle<H5Gclose> group(
                H5Gcreate2(file, group_path.c_str(), H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
            if (!group)
                return false;
            ++separator;
        }
        return true;
    }

    bool valid_data(const HdfData& data)
    {
        return data.width != 0 && data.height != 0 &&
            data.height <= std::numeric_limits<std::size_t>::max() / data.width &&
            data.values.size() == data.width * data.height;
    }
}

namespace HDFParserIO
{
    HdfParserError load_hdf(const std::string& filename,
                            const std::string& dataset_path,
                            HdfData* data)
    {
        if (data == nullptr || filename.empty() || !HDFParserInternal::valid_dataset_path(dataset_path))
            return HdfParserError::invalid_argument;

        hid_t file_id = -1;
        H5E_BEGIN_TRY {
            file_id = H5Fopen(filename.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
        } H5E_END_TRY;
        HDFParserInternal::HdfHandle<H5Fclose> file(file_id);
        if (!file)
            return HdfParserError::file_error;

        hid_t dataset_id = -1;
        H5E_BEGIN_TRY {
            dataset_id = H5Dopen2(file.get(), dataset_path.c_str(), H5P_DEFAULT);
        } H5E_END_TRY;
        HDFParserInternal::HdfHandle<H5Dclose> dataset(dataset_id);
        if (!dataset)
            return HdfParserError::dataset_not_found;

        HDFParserInternal::HdfHandle<H5Sclose> dataspace(H5Dget_space(dataset.get()));
        if (!dataspace)
            return HdfParserError::read_error;

        if (H5Sget_simple_extent_ndims(dataspace.get()) != 2)
            return HdfParserError::invalid_dataset;

        hsize_t dimensions[2] = {};
        if (H5Sget_simple_extent_dims(dataspace.get(), dimensions, nullptr) < 0 ||
            dimensions[0] == 0 || dimensions[1] == 0 ||
            dimensions[0] > std::numeric_limits<std::size_t>::max() ||
            dimensions[1] > std::numeric_limits<std::size_t>::max()) {
            return HdfParserError::invalid_dataset;
        }

        HDFParserInternal::HdfHandle<H5Tclose> datatype(H5Dget_type(dataset.get()));
        if (!datatype)
            return HdfParserError::read_error;

        const H5T_class_t type_class = H5Tget_class(datatype.get());
        if (type_class != H5T_INTEGER && type_class != H5T_FLOAT)
            return HdfParserError::invalid_dataset;

        HdfData loaded;
        loaded.height = static_cast<std::size_t>(dimensions[0]);
        loaded.width = static_cast<std::size_t>(dimensions[1]);
        if (loaded.height > std::numeric_limits<std::size_t>::max() / loaded.width)
            return HdfParserError::invalid_dataset;
        loaded.values.resize(loaded.height * loaded.width);

        if (H5Dread(dataset.get(), H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL,
                    H5P_DEFAULT, loaded.values.data()) < 0) {
            return HdfParserError::read_error;
        }

        *data = std::move(loaded);
        return HdfParserError::success;
    }

    HdfParserError save_hdf(const std::string& filename,
                            const std::string& dataset_path,
                            const HdfData* data)
    {
        if (data == nullptr || filename.empty() || !HDFParserInternal::valid_dataset_path(dataset_path) ||
            !HDFParserInternal::valid_data(*data)) {
            return HdfParserError::invalid_argument;
        }

        hid_t file_id = -1;
        H5E_BEGIN_TRY {
            file_id = H5Fopen(filename.c_str(), H5F_ACC_RDWR, H5P_DEFAULT);
        } H5E_END_TRY;
        if (file_id < 0) {
            H5E_BEGIN_TRY {
                file_id = H5Fcreate(filename.c_str(), H5F_ACC_EXCL, H5P_DEFAULT, H5P_DEFAULT);
            } H5E_END_TRY;
        }
        HDFParserInternal::HdfHandle<H5Fclose> file(file_id);
        if (!file)
            return HdfParserError::file_error;

        if (!HDFParserInternal::create_parent_groups(file.get(), dataset_path))
            return HdfParserError::write_error;

        if (H5Lexists(file.get(), dataset_path.c_str(), H5P_DEFAULT) > 0 &&
            H5Ldelete(file.get(), dataset_path.c_str(), H5P_DEFAULT) < 0) {
            return HdfParserError::write_error;
        }

        const hsize_t dimensions[2] = {
            static_cast<hsize_t>(data->height),
            static_cast<hsize_t>(data->width)
        };
        HDFParserInternal::HdfHandle<H5Sclose> dataspace(H5Screate_simple(2, dimensions, nullptr));
        if (!dataspace)
            return HdfParserError::write_error;

        HDFParserInternal::HdfHandle<H5Dclose> dataset(
            H5Dcreate2(file.get(), dataset_path.c_str(), H5T_IEEE_F32LE,
                    dataspace.get(), H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
        if (!dataset)
            return HdfParserError::write_error;

        if (H5Dwrite(dataset.get(), H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL,
                    H5P_DEFAULT, data->values.data()) < 0) {
            return HdfParserError::write_error;
        }

        return HdfParserError::success;
    }
}

namespace HDFParserKernel
{

    /*
    *   Loads a kernel structure from a .h5 file.
    *
    *   @param filename The kernel filname.
    *   @param kernel Array2D kernel structure.
    * 
    *   @return HdfParserError
    */
    HdfParserError load_kernel(const std::string& filename, Array2D<float>* kernel)
    {
        return HDFParserIO::load_hdf(filename, "/kernel", kernel);
    }

    /*
    *   Saves a kernel structure into a .h5 file.
    *
    *   @param filename The kernel filname.
    *   @param kernel Array2D kernel structure.
    * 
    *   @return HdfParserError
    */
    HdfParserError save_kernel(const std::string& filename, const Array2D<float>* kernel)
    {
        return HDFParserIO::save_hdf(filename, "/kernel", kernel);
    }
}

namespace HDFParserUtil
{
    /*
    *   Check the output of the HDF5 Parser and writes out an error message.
    *
    *   @param state The return of the HDF5 Parser
    *   @param filename The kernel filename
    *
    *   @return A bool state that signals to terminate the program.
    */
    bool checkHDFParserError(HdfParserError state, const std::string& filename)
    {
        if (state == HdfParserError::success)
            return false;

        std::cerr << "ERROR: HDF5 operation failed for '" << filename << "': ";
        switch (state) {
        case HdfParserError::success:
            break;
        case HdfParserError::invalid_argument:
            std::cerr << "invalid filename or output pointer";
            break;
        case HdfParserError::file_error:
            std::cerr << "could not open HDF5 file";
            break;
        case HdfParserError::dataset_not_found:
            std::cerr << "dataset was not found";
            break;
        case HdfParserError::invalid_dataset:
            std::cerr << "dataset must be a non-empty 2D numeric array";
            break;
        case HdfParserError::read_error:
            std::cerr << "could not read dataset";
            break;
        case HdfParserError::write_error:
            std::cerr << "could not write dataset";
            break;
        }
        std::cerr << '\n';
        return true;
    }
}