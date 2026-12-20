/*
    * File:         conv_openmp.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "conv_internal.hpp"

Array2D<float> convolve(const Array2D<float>& image,
                        const Array2D<float>& kernel)
{
    ConvInternal::validate_array(image, "image");
    ConvInternal::validate_array(kernel, "kernel");

    Array2D<float> output = ConvInternal::make_output(image);
    const auto image_height = static_cast<std::ptrdiff_t>(image.height);

    #pragma omp parallel for collapse(2) schedule(static)
    for (std::ptrdiff_t y = 0; y < image_height; ++y) {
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
    return ConvInternal::dft_convolve(image, kernel);
}
