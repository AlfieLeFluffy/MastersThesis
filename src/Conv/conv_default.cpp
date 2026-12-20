/*
    * File:         conv_default.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "conv_internal.hpp"

#include <iostream>

Array2D<float> convolve(const Array2D<float>& image,
                        const Array2D<float>& kernel)
{
    std::cerr << "\tWARNING: No convolution acceleration available\n";
    ConvInternal::validate_array(image, "image");
    ConvInternal::validate_array(kernel, "kernel");

    Array2D<float> output = ConvInternal::make_output(image);
    for (std::ptrdiff_t y = 0; y < static_cast<std::ptrdiff_t>(image.height); ++y) {
        for (std::ptrdiff_t x = 0; x < static_cast<std::ptrdiff_t>(image.width); ++x) {
            const size_t outputIndex = static_cast<std::size_t>(y) * image.width + static_cast<std::size_t>(x);
            output.values[outputIndex] = ConvInternal::convolve_pixel(image, kernel, x, y);
        }
    }
    return output;
}

Array2D<float> dftconvolve(const Array2D<float>& image,
                           const Array2D<float>& kernel)
{
    std::cerr << "\tWARNING: No convolution acceleration available\n";
    return ConvInternal::dft_convolve(image, kernel);
}
