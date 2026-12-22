/*
    * File:         deconv_linear.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Deconv/deconv.hpp"
#include "common/dft.hpp"
#include "common/common.hpp"
#include "Deconv/backends/deconv_errors.hpp"

using namespace std;

namespace DeconvLinear
{
    struct FDData
    {
        Array2D<ComplexFloat> image_spectrum;
        Array2D<ComplexDouble> conjugated_kernel_spectrum;
        Array2D<double> response_power;
    };

    inline size_t shift_kernel_coordinate(size_t coordinate,
                                          size_t center,
                                          size_t extent)
    {
        const size_t coordinate_mod = coordinate % extent;
        const size_t center_mod = center % extent;
        return coordinate_mod >= center_mod ? coordinate_mod - center_mod : extent - (center_mod - coordinate_mod);
    }

    inline Array2D<float> shift_kernel(
        const Array2D<float>& kernel,
        size_t width,
        size_t height)
    {
        const size_t center_x = kernel.width / 2;
        const size_t center_y = kernel.height / 2;
        Array2D<float> centered_kernel = Array2D<float>::zeros(width, height);
        #pragma omp parallel for schedule(static) if(kernel.values.size() >= 4096 && kernel.width <= width && kernel.height <= height)
        for (ptrdiff_t y = 0; y < static_cast<ptrdiff_t>(kernel.height); ++y) {
            for (ptrdiff_t x = 0; x < static_cast<ptrdiff_t>(kernel.width); ++x) {
                const size_t shifted_x = shift_kernel_coordinate(static_cast<size_t>(x), center_x, width);
                const size_t shifted_y = shift_kernel_coordinate(static_cast<size_t>(y), center_y, height);
                centered_kernel.values[shifted_y * width + shifted_x] += kernel.values[y * kernel.width + x];
            }
        }
        return centered_kernel;

    };

    inline FDData prepare_frequency_domain_data(
        const Array2D<float>& image,
        const Array2D<float>& kernel)
    {
        image.validate_array("image");
        kernel.validate_array("kernel");

        Array2D<float> centered_kernel = shift_kernel(kernel, image.width, image.height);

        Array2D<ComplexFloat> image_spectrum = dft(image);
        const Array2D<ComplexFloat> kernel_spectrum = dft(centered_kernel);
        const ptrdiff_t spectrum_size = static_cast<ptrdiff_t>(image_spectrum.pixel_count);
        Array2D<ComplexDouble> conjugated_kernel_spectrum = Array2D<ComplexDouble>::zeros(image.width, image.height);
        Array2D<double> response_norms = Array2D<double>::zeros(image.width, image.height);
        
        #pragma omp parallel for schedule(static) if(spectrum_size >= 4096)
        for (ptrdiff_t offset = 0; offset < spectrum_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const auto response = kernel_spectrum.values[index];
            const ComplexDouble response_double(response.real(), response.imag());
            conjugated_kernel_spectrum.values[index] = conj(response_double);
            response_norms.values[index] = norm(response_double);
        }
        return {
            move(image_spectrum),
            move(conjugated_kernel_spectrum),
            move(response_norms)
        };
    }

    inline Array2D<double> make_tikhonov_weights(
        size_t width,
        size_t height,
        TikhonovRegularizationOrder order)
    {
        Array2D<double> weights = Array2D<double>::ones(width, height);
        if (order == TikhonovRegularizationOrder::identity)
            return weights;

        vector<double> derivative_x(width);
        vector<double> derivative_y(height);
        #pragma omp parallel for schedule(static) if(width >= 4096)
        for (size_t x = 0; x < width; ++x) {
            const double sine = sin(pi * static_cast<double>(x) / static_cast<double>(width));
            derivative_x[x] = 4.0 * sine * sine;
        }
        #pragma omp parallel for schedule(static) if(height >= 4096)
        for (size_t y = 0; y < height; ++y) {
            const double sine = sin(pi * static_cast<double>(y) / static_cast<double>(height));
            derivative_y[y] = 4.0 * sine * sine;
        }

        const auto loop_count = static_cast<ptrdiff_t>(weights.pixel_count);
        
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double derivative = derivative_x[index % width] + derivative_y[index / width];
            weights.values[index] = order == TikhonovRegularizationOrder::laplacian
                    ? derivative * derivative
                    : derivative;
        }
        return weights;
    }

    inline Array2D<float> frequency_deconvolution(
        Array2D<ComplexFloat> image_spectrum,
        const Array2D<ComplexDouble>& conjugated_kernel_spectrum,
        const Array2D<double>& denominators)
    {
        const Array2D<ComplexDouble> numerator_spectrum = image_spectrum.emul(conjugated_kernel_spectrum);
        const ptrdiff_t spectrum_size = static_cast<ptrdiff_t>(image_spectrum.pixel_count);

        int frequency_error = 0;
        
        #pragma omp parallel for schedule(static) reduction(|:frequency_error) if(spectrum_size >= 4096)
        for (ptrdiff_t offset = 0; offset < spectrum_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double denominator = denominators.values[index];
            if (!isfinite(denominator)) {
                frequency_error |= 1;
                continue;
            }

            ComplexDouble estimate;
            estimate = denominator > 0.0 ? numerator_spectrum.values[index] / denominator : ComplexDouble(0.0, 0.0);

            if (!isfinite(estimate.real()) 
                || !isfinite(estimate.imag()) 
                || abs(estimate.real()) > numeric_limits<float>::max()
                || abs(estimate.imag()) > numeric_limits<float>::max()
            ) {
                frequency_error |= 2;
                continue;
            }

            image_spectrum.values[index] = {static_cast<float>(estimate.real()), static_cast<float>(estimate.imag())};
        }
        check_linear_error(frequency_error);

        const auto restored = idft(image_spectrum);
        Array2D<float> output = Array2D<float>::zeros(image_spectrum.width, image_spectrum.height);
        int output_error = 0;
        const auto output_size = static_cast<ptrdiff_t>(output.values.size());
        
        #pragma omp parallel for schedule(static) reduction(|:output_error) if(output_size >= 4096)
        for (ptrdiff_t offset = 0; offset < output_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const float value = restored.values[index].real();
            if (!isfinite(value)) {
                output_error |= 1;
                continue;
            }
            output.values[index] = clamp(value, 0.0f, 1.0f);
        }
        check_linear_error(output_error);
        return output;
    }

    inline Array2D<float> wiener_deconvolve(const Array2D<float>& image,
                                            const Array2D<float>& kernel,
                                            const ProgramArgs& args)
    {
        FDData frequency_data = prepare_frequency_domain_data(image, kernel);
        const Array2D<double> regularised_response = frequency_data.response_power + args.wiener_k;

        return frequency_deconvolution(
            move(frequency_data.image_spectrum),
            frequency_data.conjugated_kernel_spectrum,
            regularised_response
        );
    }

    inline Array2D<float> tikhonov_deconvolve(const Array2D<float>& image,
                                              const Array2D<float>& kernel,
                                              const ProgramArgs& args)
    {
        const double regularization = args.tikhonov_lambda * args.tikhonov_lambda;
        FDData frequency_data = prepare_frequency_domain_data(image, kernel);
        const Array2D<double> weights = make_tikhonov_weights(image.width, image.height, args.tikhonov_order);
        const Array2D<double> regularised_response = frequency_data.response_power + weights * regularization;

        return frequency_deconvolution(
            move(frequency_data.image_spectrum),
            frequency_data.conjugated_kernel_spectrum,
            regularised_response
        );
    }
}
