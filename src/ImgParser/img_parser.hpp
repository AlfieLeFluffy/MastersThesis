/*
    * File:         img_parser.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <string>
#include <array>

#include "common/structs.hpp"

using namespace std;

/*
*   Enum class classifying image parser errors.
*/
enum class ImageParserError {
    success = 0,
    invalid_argument,
    unsupported_format,
    read_error,
    write_error
};

namespace ImageParserUtil
{
    array<Array2D<int>, 3> split_image_channels(const Array2D<int>& image);

    Array2D<float> convert_to_grayscale(const Array2D<int>& image);

    bool check_image_parser_error(ImageParserError state, const std::string& filename);
}

namespace ImageParserIO
{
    ImageParserError load_image(const std::string& filename, Array2D<int>* image);

    ImageParserError save_image(const std::string& filename, const Array2D<int>& image);

    ImageParserError save_image(const std::string& filename, const Array2D<float>& image);
}
