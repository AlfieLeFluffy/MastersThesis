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

namespace DeconvLinear
{
    inline void validate_deconvolution_array(
        const Array2D<float>& array,
        const char* name)
    {
        if (array.width == 0 || array.height == 0 ||
            array.height > std::numeric_limits<size_t>::max() / array.width ||
            array.values.size() != array.width * array.height) {
            throw std::invalid_argument(
                std::string(name) + " must have non-zero dimensions and matching data");
        }
        const auto max_dimension =
            static_cast<size_t>(std::numeric_limits<ptrdiff_t>::max());
        if (array.width > max_dimension || array.height > max_dimension ||
            array.values.size() > max_dimension) {
            throw std::invalid_argument(std::string(name) + " dimensions are too large");
        }

        if (std::any_of(array.values.begin(), array.values.end(),
                        [](float value) { return !std::isfinite(value); })) {
            throw std::invalid_argument(std::string(name) + " values must be finite");
        }
    }

    inline size_t shift_kernel_coordinate(size_t coordinate,
                                          size_t center,
                                          size_t extent)
    {
        const size_t coordinate_mod = coordinate % extent;
        const size_t center_mod = center % extent;
        return coordinate_mod >= center_mod
            ? coordinate_mod - center_mod
            : extent - (center_mod - coordinate_mod);
    }

    struct FrequencyDomainData
    {
        Array2D<ComplexFloat> image_spectrum;
        Array2D<std::complex<double>> conjugated_kernel_spectrum;
        Array2D<double> response_power;
    };

    inline FrequencyDomainData prepare_frequency_domain_data(
        const Array2D<float>& image,
        const Array2D<float>& kernel)
    {
        validate_deconvolution_array(image, "image");
        validate_deconvolution_array(kernel, "kernel");

        Array2D<float> centered_kernel =
            Array2D<float>::zeros(image.width, image.height);
        const size_t center_x = kernel.width / 2;
        const size_t center_y = kernel.height / 2;
        for (size_t y = 0; y < kernel.height; ++y) {
            for (size_t x = 0; x < kernel.width; ++x) {
                const size_t shifted_x =
                    shift_kernel_coordinate(x, center_x, image.width);
                const size_t shifted_y =
                    shift_kernel_coordinate(y, center_y, image.height);
                centered_kernel.values[shifted_y * image.width + shifted_x] +=
                    kernel.values[y * kernel.width + x];
            }
        }

        auto image_spectrum = dft(image);
        const auto kernel_spectrum = dft(centered_kernel);
        const auto spectrum_size =
            static_cast<ptrdiff_t>(image_spectrum.values.size());
        Array2D<std::complex<double>> conjugated_kernel_spectrum =
            Array2D<std::complex<double>>::zeros(image.width, image.height);
        Array2D<double> response_norms =
            Array2D<double>::zeros(image.width, image.height);
        
        #pragma omp parallel for schedule(static) if(spectrum_size >= 4096)
        for (ptrdiff_t offset = 0; offset < spectrum_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const auto response = kernel_spectrum.values[index];
            const std::complex<double> response_double(
                response.real(), response.imag());
            conjugated_kernel_spectrum.values[index] =
                std::conj(response_double);
            response_norms.values[index] = std::norm(response_double);
        }
        return {
            std::move(image_spectrum),
            std::move(conjugated_kernel_spectrum),
            std::move(response_norms)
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

        std::vector<double> derivative_x(width);
        std::vector<double> derivative_y(height);
        for (size_t x = 0; x < width; ++x) {
            const double sine =
                std::sin(pi * static_cast<double>(x) / static_cast<double>(width));
            derivative_x[x] = 4.0 * sine * sine;
        }
        for (size_t y = 0; y < height; ++y) {
            const double sine =
                std::sin(pi * static_cast<double>(y) / static_cast<double>(height));
            derivative_y[y] = 4.0 * sine * sine;
        }

        const auto loop_count = static_cast<ptrdiff_t>(weights.values.size());
        
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double derivative =
                derivative_x[index % width] + derivative_y[index / width];
            weights.values[index] =
                order == TikhonovRegularizationOrder::laplacian
                    ? derivative * derivative
                    : derivative;
        }
        return weights;
    }

    inline Array2D<float> apply_frequency_denominators(
        Array2D<ComplexFloat> image_spectrum,
        const Array2D<std::complex<double>>& conjugated_kernel_spectrum,
        const Array2D<double>& denominators)
    {
        const auto numerator_spectrum =
            image_spectrum.emul(conjugated_kernel_spectrum);
        const auto spectrum_size =
            static_cast<ptrdiff_t>(image_spectrum.values.size());

        int frequency_error = 0;
        
        #pragma omp parallel for schedule(static) reduction(|:frequency_error) if(spectrum_size >= 4096)
        for (ptrdiff_t offset = 0; offset < spectrum_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double denominator = denominators.values[index];
            if (!std::isfinite(denominator)) {
                frequency_error |= 1;
                continue;
            }

            std::complex<double> estimate;
            if (denominator > 0.0)
                estimate = numerator_spectrum.values[index] / denominator;
            if (!std::isfinite(estimate.real()) || !std::isfinite(estimate.imag()) ||
                std::abs(estimate.real()) > std::numeric_limits<float>::max() ||
                std::abs(estimate.imag()) > std::numeric_limits<float>::max()) {
                frequency_error |= 2;
                continue;
            }
            image_spectrum.values[index] = {
                static_cast<float>(estimate.real()),
                static_cast<float>(estimate.imag())
            };
        }
        if (frequency_error & 1)
            throw std::overflow_error("deconvolution frequency response is not finite");
        if (frequency_error & 2)
            throw std::overflow_error("deconvolution estimate exceeds the supported range");

        const auto restored = idft(image_spectrum);
        Array2D<float> output =
            Array2D<float>::zeros(image_spectrum.width, image_spectrum.height);
        int output_error = 0;
        const auto output_size = static_cast<ptrdiff_t>(output.values.size());
        
        #pragma omp parallel for schedule(static) reduction(|:output_error) if(output_size >= 4096)
        for (ptrdiff_t offset = 0; offset < output_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const float value = restored.values[index].real();
            if (!std::isfinite(value)) {
                output_error = 1;
                continue;
            }
            output.values[index] = std::clamp(value, 0.0f, 1.0f);
        }
        if (output_error)
            throw std::overflow_error("deconvolution output contains a non-finite value");
        return output;
    }

    inline Array2D<float> wiener_deconvolve(const Array2D<float>& image,
                                            const Array2D<float>& kernel,
                                            const ProgramArgs& args)
    {
        auto frequency_data = prepare_frequency_domain_data(image, kernel);
        const auto denominators = frequency_data.response_power + args.wiener_k;

        return apply_frequency_denominators(
            std::move(frequency_data.image_spectrum),
            frequency_data.conjugated_kernel_spectrum,
            denominators
        );
    }

    inline Array2D<float> tikhonov_deconvolve(const Array2D<float>& image,
                                              const Array2D<float>& kernel,
                                              const ProgramArgs& args)
    {
        const double regularization = args.tikhonov_lambda * args.tikhonov_lambda;
        auto frequency_data = prepare_frequency_domain_data(image, kernel);
        const auto weights = make_tikhonov_weights(image.width, image.height, args.tikhonov_order);
        const auto denominators = frequency_data.response_power + weights * regularization;

        return apply_frequency_denominators(
            std::move(frequency_data.image_spectrum),
            frequency_data.conjugated_kernel_spectrum,
            denominators
        );
    }
}
