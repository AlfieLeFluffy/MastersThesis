/*
    * File:         conv_internal.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>

#include "conv.hpp"

using namespace std;

namespace ConvInternal
{
    inline void validate_array(const Array2D<float>& array, const char* name)
    {
        if (array.width == 0 || array.height == 0 ||
            array.height > numeric_limits<size_t>::max() / array.width ||
            array.values.size() != array.width * array.height) {
            throw invalid_argument(string(name) +
                                        " must have non-zero dimensions and matching data");
        }

        if (array.width > static_cast<size_t>(
                            numeric_limits<ptrdiff_t>::max()) ||
            array.height > static_cast<size_t>(
                            numeric_limits<ptrdiff_t>::max())) {
            throw invalid_argument(string(name) + " dimensions are too large");
        }
    }

    inline float convolve_pixel(const Array2D<float>& image,
                                const Array2D<float>& kernel,
                                ptrdiff_t x,
                                ptrdiff_t y)
    {
        const auto image_width = static_cast<ptrdiff_t>(image.width);
        const auto image_height = static_cast<ptrdiff_t>(image.height);
        const auto kernel_width = static_cast<ptrdiff_t>(kernel.width);
        const auto kernel_height = static_cast<ptrdiff_t>(kernel.height);
        const auto center_x = kernel_width / 2;
        const auto center_y = kernel_height / 2;

        float sum = 0.0f;
        for (ptrdiff_t kernel_y = 0; kernel_y < kernel_height; ++kernel_y) {

            #ifdef OPENMP
            const auto offset_y = kernel_y - center_y;
            ptrdiff_t image_y = y;
            const bool y_in_bounds = offset_y < 0 ? -offset_y <= y : offset_y < image_height - y;
            if (!y_in_bounds)
                continue;
            image_y += offset_y;

            const ptrdiff_t left = x < center_x ? x : center_x;
            const ptrdiff_t right_image = image_width - x - 1;
            const ptrdiff_t right_kernel = kernel_width - center_x - 1;
            const ptrdiff_t right =
                right_image < right_kernel ? right_image : right_kernel;

            const ptrdiff_t kernel_x_begin = center_x - left;
            const ptrdiff_t kernel_x_end = center_x + right + 1;

            #pragma omp simd reduction(+:sum)
            for (ptrdiff_t kernel_x = kernel_x_begin;
                kernel_x < kernel_x_end;
                ++kernel_x) {
                const ptrdiff_t image_x = x + (kernel_x - center_x);

                const size_t image_index =
                    static_cast<size_t>(image_y) * image.width +
                    static_cast<size_t>(image_x);
                const size_t kernel_index =
                    static_cast<size_t>(kernel_height - 1 - kernel_y) * kernel.width +
                    static_cast<size_t>(kernel_width - 1 - kernel_x);

                sum += image.values[image_index] * kernel.values[kernel_index];
            }

            #else

            const auto offset_y = kernel_y - center_y;
            ptrdiff_t image_y = y;
            const bool y_in_bounds = offset_y < 0 ? -offset_y <= y : offset_y < image_height - y;
            if (!y_in_bounds)
                continue;
            image_y += offset_y;

            for (ptrdiff_t kernel_x = 0; kernel_x < kernel_width; ++kernel_x) {
                const auto offset_x = kernel_x - center_x;
                ptrdiff_t image_x = x;
                const bool x_in_bounds = offset_x < 0 ? -offset_x <= x : offset_x < image_width - x;
                if (!x_in_bounds)
                    continue;
                image_x += offset_x;

                const size_t image_index =
                    static_cast<size_t>(image_y) * image.width +
                    static_cast<size_t>(image_x);
                const size_t kernel_index =
                    static_cast<size_t>(kernel_height - 1 - kernel_y) * kernel.width +
                    static_cast<size_t>(kernel_width - 1 - kernel_x);
                sum += image.values[image_index] * kernel.values[kernel_index];
            }
            
            #endif
        }

        sum = sum < 0.0f ? 0.0f : sum;
        sum = sum > 1.0f ? 1.0f : sum;
        return sum;
    }

    inline Array2D<float> make_output(const Array2D<float>& image)
    {
        Array2D<float> output;
        output.width = image.width;
        output.height = image.height;
        output.values.resize(image.values.size());
        return output;
    }
}
