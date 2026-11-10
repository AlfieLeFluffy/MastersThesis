/*
    * File:         hdf_parser.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <cstddef>
#include <string>

#include "common/structs.hpp"

using HdfData = Array2D<float>;

enum class HdfParserError {
    success = 0,
    invalid_argument,
    file_error,
    dataset_not_found,
    invalid_dataset,
    read_error,
    write_error
};

namespace HDFParserIO
{
    HdfParserError load_hdf(const std::string& filename,
                            const std::string& dataset_path,
                            HdfData* data);

    HdfParserError save_hdf(const std::string& filename,
                            const std::string& dataset_path,
                            const HdfData* data);
}

namespace HDFParserKernel
{
    HdfParserError load_kernel(const std::string& filename, Array2D<float>* kernel);

    HdfParserError save_kernel(const std::string& filename, const Array2D<float>* kernel);
}

namespace HDFParserUtil
{
    bool checkHDFParserError(HdfParserError state, const std::string& filename);
}