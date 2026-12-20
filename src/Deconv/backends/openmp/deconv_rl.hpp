/*
    * File:         deconv_rl.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>

#include "Conv/conv_internal.hpp"
#include "common/structs.hpp"

namespace DeconvRL
{

    inline void validate_richardson_lucy_array(
        const Array2D<float>& array,
        const char* name)
    {
        if (array.width == 0 || array.height == 0 ||
            array.height > std::numeric_limits<size_t>::max() / array.width ||
            array.values.size() != array.width * array.height) {
            throw std::invalid_argument(
                std::string(name) + " must have non-zero dimensions and matching data");
        }

        const size_t max_dimension =
            static_cast<size_t>(std::numeric_limits<ptrdiff_t>::max());
        if (array.width > max_dimension || array.height > max_dimension ||
            array.values.size() > max_dimension) {
            throw std::invalid_argument(std::string(name) + " dimensions are too large");
        }

        for (const float value : array.values) {
            if (!std::isfinite(value) || value < 0.0f)
                throw std::invalid_argument(std::string(name) + " values must be finite and non-negative");
        }
    }

    inline Array2D<float> richardson_lucy_deconvolve(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        const ProgramArgs& args)
    {
        validate_richardson_lucy_array(image, "image");
        validate_richardson_lucy_array(kernel, "kernel");

        double kernel_sum = kernel.sum();
        if (!std::isfinite(kernel_sum) || kernel_sum <= 0.0)
            throw std::invalid_argument("Richardson-Lucy kernel must have positive finite mass");

        const Array2D<float> normalized_kernel = kernel / kernel_sum;

        const size_t pixel_count = image.values.size();
        const auto loop_count = static_cast<ptrdiff_t>(pixel_count);
        const auto image_width = static_cast<ptrdiff_t>(image.width);
        Array2D<float> ones = Array2D<float>::ones(image.width, image.height);
        Array2D<double> sensitivity = Array2D<double>::zeros(image.width, image.height);
        int sensitivity_error = 0;
        
        #pragma omp parallel for schedule(static) reduction(|:sensitivity_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) 
        {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double value = ConvInternal::correlate_pixel<double>(
                ones, normalized_kernel, x, y, false);
            if (!std::isfinite(value) || value < 0.0) {
                sensitivity_error = 1;
                continue;
            }
            sensitivity.values[static_cast<size_t>(index)] = value;
        }

        if (sensitivity_error)
            throw std::overflow_error("Richardson-Lucy sensitivity is not finite");

        double image_sum = 0.0;
        for (const float value : image.values)
            image_sum += value;
        const float initial_estimate =
            static_cast<float>(image_sum / static_cast<double>(pixel_count));
        Array2D<float> estimate =
            Array2D<float>::ones(image.width, image.height) * initial_estimate;
        Array2D<float> ratios = Array2D<float>::zeros(image.width, image.height);
        Array2D<double> corrections =
            Array2D<double>::zeros(image.width, image.height);
        const double max_float = std::numeric_limits<float>::max();

        for (size_t iteration = 0;
             iteration < args.richardson_lucy_iterations;
             ++iteration) 
        {
            int ratio_error = 0;
            
            #pragma omp parallel for schedule(static) reduction(|:ratio_error) if(loop_count >= 4096)
            for (ptrdiff_t index = 0; index < loop_count; ++index) {
                const ptrdiff_t x = index % image_width;
                const ptrdiff_t y = index / image_width;
                const double prediction = ConvInternal::convolve_pixel<double>(
                    estimate, normalized_kernel, x, y, false);
                const double observation = image.values[static_cast<size_t>(index)];
                if (!std::isfinite(prediction) || prediction < 0.0) {
                    ratio_error |= 1;
                } else if (prediction == 0.0) {
                    if (observation > 0.0)
                        ratio_error |= 2;
                    ratios.values[static_cast<size_t>(index)] = 0.0f;
                } else {
                    const double ratio = observation / prediction;
                    if (!std::isfinite(ratio) || ratio > max_float) {
                        ratio_error |= 4;
                    } else {
                        ratios.values[static_cast<size_t>(index)] =
                            static_cast<float>(ratio);
                    }
                }
            }
            if (ratio_error & 1)
                throw std::overflow_error("Richardson-Lucy forward projection is not finite");
            if (ratio_error & 2)
                throw std::domain_error("Richardson-Lucy kernel cannot explain a positive image pixel");
            if (ratio_error & 4)
                throw std::overflow_error("Richardson-Lucy ratio exceeds the supported range");

            int correction_error = 0;
            
            #pragma omp parallel for schedule(static) reduction(|:correction_error) if(loop_count >= 4096)
            for (ptrdiff_t index = 0; index < loop_count; ++index) {
                const ptrdiff_t x = index % image_width;
                const ptrdiff_t y = index / image_width;
                const double value = ConvInternal::correlate_pixel<double>(
                    ratios, normalized_kernel, x, y, false);
                if (!std::isfinite(value) || value < 0.0) {
                    correction_error = 1;
                    continue;
                }
                corrections.values[static_cast<size_t>(index)] = value;
            }
            if (correction_error)
                throw std::overflow_error("Richardson-Lucy back-projection is not finite");

            const auto multiplicative_update = estimate.emul(corrections);

            int update_error = 0;
            
            #pragma omp parallel for schedule(static) reduction(|:update_error) if(loop_count >= 4096)
            for (ptrdiff_t index = 0; index < loop_count; ++index) {
                const size_t pixel = static_cast<size_t>(index);
                const double norm = sensitivity.values[pixel];
                if (norm == 0.0) {
                    estimate.values[pixel] = 0.0f;
                    continue;
                }
                const double updated = multiplicative_update.values[pixel] / norm;
                if (!std::isfinite(updated) || updated < 0.0 || updated > max_float) {
                    update_error = 1;
                    continue;
                }
                estimate.values[pixel] = static_cast<float>(updated);
            }
            if (update_error)
                throw std::overflow_error("Richardson-Lucy estimate exceeds the supported range");
        }

        Array2D<float> output = Array2D<float>::zeros(image.width, image.height);
        
        
        #pragma omp parallel for schedule(static)
        for (size_t index = 0; index < pixel_count; ++index)
            output.values[index] =
                std::clamp(estimate.values[index], 0.0f, 1.0f);
        return output;
    }
}
