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

#include "common/dft.hpp"
#include "common/common.hpp"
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

        if (array.width > SC_ST(
                            numeric_limits<ptrdiff_t>::max()) ||
            array.height > SC_ST(
                            numeric_limits<ptrdiff_t>::max())) {
            throw invalid_argument(string(name) + " dimensions are too large");
        }
    }

    template <typename Accumulator = float>
    inline Accumulator convolve_pixel(const float* image_values,
                                      size_t image_width,
                                      size_t image_height,
                                      const float* kernel_values,
                                      size_t kernel_width,
                                      size_t kernel_height,
                                      ptrdiff_t x,
                                      ptrdiff_t y,
                                      bool clamp_output = true)
    {
        const auto image_width_signed = SC_PD(image_width);
        const auto image_height_signed = SC_PD(image_height);
        const auto kernel_width_signed = SC_PD(kernel_width);
        const auto kernel_height_signed = SC_PD(kernel_height);
        const auto center_x = kernel_width_signed / 2;
        const auto center_y = kernel_height_signed / 2;

        Accumulator sum = 0.0;
        const ptrdiff_t left = x < center_x ? x : center_x;
        const ptrdiff_t right_image = image_width_signed - x - 1;
        const ptrdiff_t right_kernel = kernel_width_signed - center_x - 1;
        const ptrdiff_t right = right_image < right_kernel ? right_image : right_kernel;
        const ptrdiff_t kernel_x_begin = center_x - left;
        const ptrdiff_t kernel_x_end = center_x + right + 1;

        for (ptrdiff_t kernel_y = 0;
             kernel_y < kernel_height_signed;
             ++kernel_y) 
        {
            const auto offset_y = kernel_y - center_y;
            ptrdiff_t image_y = y;
            const bool y_in_bounds = offset_y < 0 ? -offset_y <= y : offset_y < image_height_signed - y;

            if (!y_in_bounds)
                continue;
            image_y += offset_y;

            #ifdef OPENMP
            #pragma omp simd reduction(+:sum)
            #endif
            for (ptrdiff_t kernel_x = kernel_x_begin;
                 kernel_x < kernel_x_end;
                 ++kernel_x) 
            {
                const ptrdiff_t image_x = x + (kernel_x - center_x);

                const size_t image_index =SC_ST(image_y) * image_width + SC_ST(image_x);
                const size_t kernel_index = SC_ST(kernel_height_signed - 1 - kernel_y) * kernel_width + SC_ST(kernel_width_signed - 1 - kernel_x);

                sum += static_cast<Accumulator>(image_values[image_index]) * static_cast<Accumulator>(kernel_values[kernel_index]);
            }
        }

        if (!clamp_output)
            return sum;
        
        sum = sum < Accumulator{0} ? Accumulator{0} : sum;
        sum = sum > Accumulator{1} ? Accumulator{1} : sum;
        return sum;
    }

    template <typename Accumulator = float>
    inline Accumulator convolve_pixel(const Array2D<float>& image,
                                      const Array2D<float>& kernel,
                                      ptrdiff_t x,
                                      ptrdiff_t y,
                                      bool clamp_output = true)
    {
        return convolve_pixel<Accumulator>(
            image.values.data(),
            image.width,
            image.height,
            kernel.values.data(),
            kernel.width,
            kernel.height,
            x,
            y,
            clamp_output);
    }

    // This is the transpose of convolve_pixel for the same zero-boundary domain.
    template <typename Accumulator = float>
    inline Accumulator correlate_pixel(const float* image_values,
                                      size_t image_width,
                                      size_t image_height,
                                      const float* kernel_values,
                                      size_t kernel_width,
                                      size_t kernel_height,
                                      ptrdiff_t x,
                                      ptrdiff_t y,
                                      bool clamp_output = true)
    {
        const auto image_width_signed = SC_PD(image_width);
        const auto image_height_signed = SC_PD(image_height);
        const auto kernel_width_signed = SC_PD(kernel_width);
        const auto kernel_height_signed = SC_PD(kernel_height);
        const auto center_x = kernel_width_signed / 2;
        const auto center_y = kernel_height_signed / 2;

        Accumulator sum = 0.0;
        const ptrdiff_t right_output = image_width_signed - x - 1;
        const ptrdiff_t right_kernel = center_x;
        const ptrdiff_t right = right_output < right_kernel ? right_output : right_kernel;
        const ptrdiff_t kernel_x_begin = center_x - right;

        const ptrdiff_t left_output = x;
        const ptrdiff_t left_kernel = kernel_width_signed - center_x - 1;
        const ptrdiff_t left = left_output < left_kernel ? left_output : left_kernel;
        const ptrdiff_t kernel_x_end = center_x + left + 1;

        for (ptrdiff_t kernel_y = 0;
             kernel_y < kernel_height_signed;
             ++kernel_y) 
        {
            const ptrdiff_t offset_y = kernel_y - center_y;
            const bool y_in_bounds = offset_y < 0 ? -offset_y < image_height_signed - y : offset_y <= y;

            if (!y_in_bounds)
                continue;
            const ptrdiff_t output_y = y - offset_y;

            #ifdef OPENMP
            #pragma omp simd reduction(+:sum)
            #endif
            for (ptrdiff_t kernel_x = kernel_x_begin;
                 kernel_x < kernel_x_end;
                 ++kernel_x) 
            {
                const ptrdiff_t output_x = x - (kernel_x - center_x);
                const size_t image_index = SC_ST(output_y) * image_width + SC_ST(output_x);
                const size_t kernel_index = SC_ST(kernel_height_signed - 1 - kernel_y) * kernel_width + SC_ST(kernel_width_signed - 1 - kernel_x);
                sum += static_cast<Accumulator>(image_values[image_index]) * static_cast<Accumulator>(kernel_values[kernel_index]);
            }
        }

        if (!clamp_output)
            return sum;
        
        sum = sum < Accumulator{0} ? Accumulator{0} : sum;
        sum = sum > Accumulator{1} ? Accumulator{1} : sum;
        return sum;
    }

    template <typename Accumulator = float>
    inline Accumulator correlate_pixel(const Array2D<float>& image,
                                      const Array2D<float>& kernel,
                                      ptrdiff_t x,
                                      ptrdiff_t y,
                                      bool clamp_output = true)
    {
        return correlate_pixel<Accumulator>(
            image.values.data(),
            image.width,
            image.height,
            kernel.values.data(),
            kernel.width,
            kernel.height,
            x,
            y,
            clamp_output);
    }

    inline Array2D<float> make_output(const Array2D<float>& image)
    {
        Array2D<float> output;
        output.width = image.width;
        output.height = image.height;
        output.values.resize(image.values.size());
        return output;
    }

    inline size_t next_power_of_two(size_t value)
    {
        size_t result = 1;
        while (result < value) {
            if (result > numeric_limits<size_t>::max() / 2)
                throw length_error("convolution dimensions are too large");
            result <<= 1;
        }
        return result;
    }

    inline size_t linear_convolution_extent(size_t image_size,
                                            size_t kernel_size)
    {
        const size_t extra = kernel_size - 1;
        if (extra > numeric_limits<size_t>::max() - image_size)
            throw length_error("convolution dimensions are too large");
        return image_size + extra;
    }

    inline Array2D<float> dft_convolve(const Array2D<float>& image,
                                       const Array2D<float>& kernel)
    {
        validate_array(image, "image");
        validate_array(kernel, "kernel");

        const size_t transform_width = next_power_of_two(
            linear_convolution_extent(image.width, kernel.width));
        const size_t transform_height = next_power_of_two(
            linear_convolution_extent(image.height, kernel.height));
        const size_t max_dimension =
            SC_ST(numeric_limits<ptrdiff_t>::max());
        if (transform_width > max_dimension ||
            transform_height > max_dimension ||
            transform_height > numeric_limits<size_t>::max() / transform_width) {
            throw length_error("convolution dimensions are too large");
        }
        const size_t spectrum_count = transform_width * transform_height;
        if (spectrum_count > max_dimension)
            throw length_error("convolution dimensions are too large");

        Array2D<float> padded_image;
        padded_image.width = transform_width;
        padded_image.height = transform_height;
        padded_image.values.resize(transform_width * transform_height, 0.0f);

        Array2D<float> padded_kernel;
        padded_kernel.width = transform_width;
        padded_kernel.height = transform_height;
        padded_kernel.values.resize(transform_width * transform_height, 0.0f);

        #ifdef OPENMP
        #pragma omp parallel for collapse(2) schedule(static) if(spectrum_count >= 4096)
        #endif
        for (size_t y = 0; y < image.height; ++y) {
            for (size_t x = 0; x < image.width; ++x) {
                padded_image.values[y * transform_width + x] = image.values[y * image.width + x];
            }
        }
        
        #ifdef OPENMP
        #pragma omp parallel for collapse(2) schedule(static) if(spectrum_count >= 4096)
        #endif
        for (size_t y = 0; y < kernel.height; ++y) {
            for (size_t x = 0; x < kernel.width; ++x) {
                padded_kernel.values[y * transform_width + x] = kernel.values[y * kernel.width + x];
            }
        }

        auto image_spectrum = dft(padded_image, transform_width, transform_height);
        const auto kernel_spectrum = dft(padded_kernel, transform_width, transform_height);
        const auto spectrum_size = SC_PD(spectrum_count);

        #ifdef OPENMP
        #pragma omp parallel for schedule(static)
        #endif
        for (ptrdiff_t index = 0; index < spectrum_size; ++index) {
            image_spectrum.values[SC_ST(index)] *= kernel_spectrum.values[SC_ST(index)];
        }

        const auto full_convolution = idft(image_spectrum, transform_width, transform_height);
        Array2D<float> output = make_output(image);
        const size_t offset_x = kernel.width - 1 - kernel.width / 2;
        const size_t offset_y = kernel.height - 1 - kernel.height / 2;
        for (size_t y = 0; y < image.height; ++y) {
            for (size_t x = 0; x < image.width; ++x) {
                const float value = full_convolution.values[(y + offset_y) * transform_width + x + offset_x].real();
                output.values[y * image.width + x] = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
            }
        }
        return output;
    }
}
