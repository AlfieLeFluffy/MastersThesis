/*
    * File:         img_parser.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <cmath>
#include <ios>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include <boost/gil.hpp>
#include <boost/gil/extension/io/bmp.hpp>
#include <boost/gil/extension/io/jpeg.hpp>
#include <boost/gil/extension/io/pnm.hpp>
#include <boost/gil/extension/io/png.hpp>

#include "img_parser.hpp"

using namespace std;
using namespace boost;

namespace ImgParserInternal
{
    constexpr size_t channel_count = 3;
    constexpr int max_channel_value = 255;

    string image_extension(const string& filename)
    {
        string extension = filesystem::path(filename).extension().string();
        transform(extension.begin(), extension.end(), extension.begin(),
                [](unsigned char character) {
                    return static_cast<char>(tolower(character));
                });
        return extension;
    }

    bool supported_image_extension(const string& extension)
    {
        return extension == ".png" || extension == ".jpg" || extension == ".jpeg" ||
            extension == ".bmp" || extension == ".pnm" || extension == ".ppm" ||
            extension == ".pgm";
    }

    size_t validate_rgb_image(const Array2D<int>& image)
    {
        if (image.width == 0 || image.height == 0 ||
            image.height > numeric_limits<size_t>::max() / image.width) {
            throw invalid_argument("RGB image dimensions must be non-zero and valid");
        }

        const size_t pixel_count = image.width * image.height;
        if (pixel_count > numeric_limits<size_t>::max() / channel_count ||
            image.values.size() != pixel_count * channel_count) {
            throw invalid_argument("RGB image must contain three values per pixel");
        }

        if (any_of(image.values.begin(), image.values.end(),
                [](int value) { return value < 0 || value > max_channel_value; })) {
            throw invalid_argument("RGB image values must be in the range 0 to 255");
        }

        return pixel_count;
    }

    template <typename Image>
    void write_image(const string& filename, const Image& image, const string& extension)
    {
        const auto view = gil::const_view(image);
        if (extension == ".png")
            gil::write_view(filename, view, gil::png_tag{});
        else if (extension == ".jpg" || extension == ".jpeg")
            gil::write_view(filename, view, gil::jpeg_tag{});
        else if (extension == ".bmp")
            gil::write_view(filename, view, gil::bmp_tag{});
        else
            gil::write_view(filename, view, gil::pnm_tag{});
    }

    template <typename Image>
    void write_grayscale_image(const string& filename,
                            const Image& image,
                            const string& extension)
    {
        const auto view = gil::const_view(image);
        if (extension == ".png")
            gil::write_view(filename, view, gil::png_tag{});
        else if (extension == ".jpg" || extension == ".jpeg")
            gil::write_view(filename, view, gil::jpeg_tag{});
        else
            gil::write_view(filename, view, gil::pnm_tag{});
    }

    template <typename FormatTag>
    Array2D<int> load_image_as_rgb8(const string& filename, FormatTag tag)
    {
        gil::rgb8_image_t source;
        gil::read_and_convert_image(filename, source, tag);

        Array2D<int> image;
        image.width = source.width();
        image.height = source.height();
        image.values.resize(
            image.width * image.height * channel_count);

        const auto view = gil::const_view(source);
        const auto* bytes = gil::interleaved_view_get_raw_data(view);
        const size_t count = image.values.size();
        transform(bytes, bytes + count, image.values.begin(),
                    [](unsigned char value) { return value; });

        return image;
    }

    Array2D<int> load_image_png(const string& filename)
    {
        return load_image_as_rgb8(filename, gil::png_tag{});
    }

    Array2D<int> load_image_jpeg(const string& filename)
    {
        return load_image_as_rgb8(filename, gil::jpeg_tag{});
    }

    Array2D<int> load_image_bmp(const string& filename)
    {
        return load_image_as_rgb8(filename, gil::bmp_tag{});
    }

    Array2D<int> load_image_pnm(const string& filename)
    {
        return load_image_as_rgb8(filename, gil::pnm_tag{});
    }
}

namespace ImageParserUtil{
    array<Array2D<int>, 3> split_image_channels(const Array2D<int>& image)
    {
        const size_t pixel_count = ImgParserInternal::validate_rgb_image(image);
        array<Array2D<int>, ImgParserInternal::channel_count> channels;
        for (auto& channel : channels) {
            channel.width = image.width;
            channel.height = image.height;
            channel.values.resize(pixel_count);
        }

        for (size_t pixel = 0; pixel < pixel_count; ++pixel) {
            for (size_t channel = 0; channel < ImgParserInternal::channel_count; ++channel)
                channels[channel].values[pixel] =
                    image.values[pixel * ImgParserInternal::channel_count + channel];
        }

        return channels;
    }

    Array2D<float> convert_to_grayscale(const Array2D<int>& image)
    {
        const size_t pixel_count = ImgParserInternal::validate_rgb_image(image);
        Array2D<float> grayscale;
        grayscale.width = image.width;
        grayscale.height = image.height;
        grayscale.pixel_count = pixel_count;
        grayscale.values.resize(pixel_count);

        for (size_t pixel = 0; pixel < pixel_count; ++pixel) {
            const size_t offset = pixel * ImgParserInternal::channel_count;
            const float red = static_cast<float>(image.values[offset]) / ImgParserInternal::max_channel_value;
            const float green = static_cast<float>(image.values[offset + 1]) / ImgParserInternal::max_channel_value;
            const float blue = static_cast<float>(image.values[offset + 2]) / ImgParserInternal::max_channel_value;
            grayscale.values[pixel] = 0.299f * red + 0.587f * green + 0.114f * blue;
        }

        return grayscale;
    }

    /*
    *   Check the output of the Image Parser and writes out an error message.
    *
    *   @param state The return of the Image Parser
    *   @param filename The image filename
    *
    *   @return A bool state that signals to terminate the program.
    */
    bool check_image_parser_error(ImageParserError state, const string& filename){
        if (state != ImageParserError::success) {
            cerr << "ERROR: Image operation failed for '" << filename << "': ";
            switch (state) {
            case ImageParserError::invalid_argument:
                cerr << "invalid image output pointer";
                break;
            case ImageParserError::unsupported_format:
                cerr << "unsupported image format";
                break;
            case ImageParserError::read_error:
                cerr << "could not read image";
                break;
            case ImageParserError::write_error:
                cerr << "could not write image";
                break;
            case ImageParserError::success:
                break;
            }
            cerr << '\n';
            return true;
        }
        return false;
    }
}

namespace ImageParserIO
{
    /*
    *   Loads an image from the filesystem. Switches between implementations 
    *   based on the file format.
    * 
    *   @param filename Image filename
    *   @param image Array2D image structure pointer
    * 
    *   @return ImageParserError that can be checked by check_image_parser_error
    */
    ImageParserError load_image(const string& filename, Array2D<int>* image)
    {
        if (filename.empty() || image == nullptr)
            return ImageParserError::invalid_argument;

        const string extension = ImgParserInternal::image_extension(filename);

        try {
            Array2D<int> loaded_image;
            if (extension == ".png")
                loaded_image = ImgParserInternal::load_image_png(filename);
            else if (extension == ".jpg" || extension == ".jpeg")
                loaded_image = ImgParserInternal::load_image_jpeg(filename);
            else if (extension == ".bmp")
                loaded_image = ImgParserInternal::load_image_bmp(filename);
            else if (extension == ".pnm" || extension == ".ppm" || extension == ".pgm")
                loaded_image = ImgParserInternal::load_image_pnm(filename);
            else
                return ImageParserError::unsupported_format;

            *image = move(loaded_image);
            return ImageParserError::success;
        } catch (const ios_base::failure&) {
            return ImageParserError::read_error;
        }
    }

    
    /*
    *   Save an int image to the filesystem based on its filename extension.
    * 
    *   @param filename Image filename
    *   @param image Array2D image structure pointer
    * 
    *   @return ImageParserError that can be checked by check_image_parser_error
    */
    ImageParserError save_image(const string& filename, const Array2D<int>& image)
    {
        if (filename.empty())
            return ImageParserError::invalid_argument;

        const string extension = ImgParserInternal::image_extension(filename);
        if (!ImgParserInternal::supported_image_extension(extension))
            return ImageParserError::unsupported_format;

        try {
            ImgParserInternal::validate_rgb_image(image);
            gil::rgb8_image_t output(image.width, image.height);
            auto view = gil::view(output);
            for (size_t y = 0; y < image.height; ++y) {
                for (size_t x = 0; x < image.width; ++x) {
                    const size_t offset = (y * image.width + x) * ImgParserInternal::channel_count;
                    auto& pixel = view(x, y);
                    gil::at_c<0>(pixel) = static_cast<unsigned char>(image.values[offset]);
                    gil::at_c<1>(pixel) = static_cast<unsigned char>(image.values[offset + 1]);
                    gil::at_c<2>(pixel) = static_cast<unsigned char>(image.values[offset + 2]);
                }
            }
            ImgParserInternal::write_image(filename, output, extension);
            return ImageParserError::success;
        } catch (const invalid_argument&) {
            return ImageParserError::invalid_argument;
        } catch (const ios_base::failure&) {
            return ImageParserError::write_error;
        }
    }

    /*
    *   Save a float image to the filesystem based on its filename extension.
    * 
    *   @param filename Image filename
    *   @param image Array2D image structure pointer
    * 
    *   @return ImageParserError that can be checked by check_image_parser_error
    */
    ImageParserError save_image(const string& filename, const Array2D<float>& image)
    {
        if (filename.empty())
            return ImageParserError::invalid_argument;

        const string extension = ImgParserInternal::image_extension(filename);
        if (!ImgParserInternal::supported_image_extension(extension))
            return ImageParserError::unsupported_format;
        if (image.width == 0 || image.height == 0 ||
            image.height > numeric_limits<size_t>::max() / image.width ||
            image.values.size() != image.width * image.height) {
            return ImageParserError::invalid_argument;
        }

        try {
            const bool write_grayscale =
                extension != ".bmp" && extension != ".ppm";
            if (write_grayscale) {
                gil::gray8_image_t output(image.width, image.height);
                auto* bytes = gil::interleaved_view_get_raw_data(
                    gil::view(output));
                for (size_t index = 0; index < image.values.size(); ++index) {
                    const float value = image.values[index];
                    if (!isfinite(value) || value < 0.0f || value > 1.0f)
                        return ImageParserError::invalid_argument;
                    bytes[index] = static_cast<unsigned char>(
                        value * ImgParserInternal::max_channel_value + 0.5f);
                }
                ImgParserInternal::write_grayscale_image(filename, output, extension);
            } else {
                gil::rgb8_image_t output(image.width, image.height);
                auto* bytes = gil::interleaved_view_get_raw_data(
                    gil::view(output));
                for (size_t index = 0; index < image.values.size(); ++index) {
                    const float value = image.values[index];
                    if (!isfinite(value) || value < 0.0f || value > 1.0f)
                        return ImageParserError::invalid_argument;
                    const auto byte = static_cast<unsigned char>(
                        value * ImgParserInternal::max_channel_value + 0.5f);
                    const size_t offset = index * ImgParserInternal::channel_count;
                    bytes[offset] = byte;
                    bytes[offset + 1] = byte;
                    bytes[offset + 2] = byte;
                }
                ImgParserInternal::write_image(filename, output, extension);
            }
            return ImageParserError::success;
        } catch (const ios_base::failure&) {
            return ImageParserError::write_error;
        }
    }
}