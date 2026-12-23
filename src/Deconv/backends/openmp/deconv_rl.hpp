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
#include "Deconv/backends/deconv_errors.hpp"

namespace DeconvRL
{
    inline Array2D<double> generate_sensitivity(const Array2D<float>& image, const Array2D<float>& normalized_kernel){
        Array2D<float> ones = Array2D<float>::ones(image.width, image.height);
        Array2D<double> sensitivity = Array2D<double>::zeros(image.width, image.height);
        const ptrdiff_t loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        const size_t image_width = image.width; 
        int sensitivity_error = 0;

        #pragma omp parallel for schedule(static) reduction(|:sensitivity_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) 
        {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double value = ConvInternal::correlate_pixel<double>(
                ones, normalized_kernel, x, y, false);
            if (!std::isfinite(value) || value < 0.0) {
                sensitivity_error = 8;
                continue;
            }
            sensitivity.values[static_cast<size_t>(index)] = value;
        }
        check_rl_error(sensitivity_error);

        return sensitivity;
    }

    inline Array2D<float> generate_ratio(
            const Array2D<float>& image, 
            const Array2D<float>& estimate, 
            const Array2D<float>& normalized_kernel, 
            Array2D<float>& ratios
        ){
        const auto loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        const size_t image_width = image.width;
        const double max_double = std::numeric_limits<float>::max();
        int ratio_error = 0;
        
        #pragma omp parallel for schedule(static) reduction(|:ratio_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double prediction = ConvInternal::convolve_pixel<double>(estimate, normalized_kernel, x, y, false);
            const double observation = image.values[static_cast<size_t>(index)];
            if (!std::isfinite(prediction) || prediction < 0.0) {
                ratio_error |= 1;
            } else if (prediction == 0.0) {
                if (observation > 0.0)
                    ratio_error |= 2;
                ratios.values[static_cast<size_t>(index)] = 0.0f;
            } else {
                const double ratio = observation / prediction;
                if (!std::isfinite(ratio) || ratio > max_double) {
                    ratio_error |= 4;
                } else {
                    ratios.values[static_cast<size_t>(index)] = static_cast<float>(ratio);
                }
            }
        }
        check_rl_error(ratio_error);
        
        return ratios;
    }

    inline Array2D<double> generate_correction(
            const Array2D<float>& ratios, 
            const Array2D<float>& normalized_kernel
        ){
        const auto loop_count = static_cast<ptrdiff_t>(ratios.pixel_count);
        const size_t image_width = ratios.width;
        Array2D<double> corrections = Array2D<double>::zeros(ratios.width, ratios.height);
        int correction_error = 0;
        
        #pragma omp parallel for schedule(static) reduction(|:correction_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double value = ConvInternal::correlate_pixel<double>(ratios, normalized_kernel, x, y, false);
            if (!std::isfinite(value) || value < 0.0) {
                correction_error = 16;
                continue;
            }
            corrections.values[static_cast<size_t>(index)] = value;
        }
        check_rl_error(correction_error);

        return corrections;
    }

    inline Array2D<float> update_estimate(const Array2D<float>& estimate, const Array2D<double>& corrections, const Array2D<double>& sensitivity){
        const auto loop_count = static_cast<ptrdiff_t>(estimate.pixel_count);
        const double max_float = std::numeric_limits<float>::max();
        Array2D<float> updated_estimate = Array2D<float>::zeros(estimate.width, estimate.height);
        int update_error = 0;

        #pragma omp parallel for schedule(static) reduction(|:update_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            const double norm = sensitivity.values[pixel];
            if (norm == 0.0) {
                updated_estimate.values[pixel] = 0.0f;
                continue;
            }
            const double updated = (static_cast<double>(estimate.values[pixel]) * corrections.values[pixel]) / norm;
            if (!std::isfinite(updated) || updated < 0.0 || updated > max_float) {
                update_error = 1;
                continue;
            }
            updated_estimate.values[pixel] = static_cast<float>(updated);
        }
        check_rl_error(update_error);

        return updated_estimate;
    }

    inline Array2D<float> richardson_lucy_deconvolve(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        const ProgramArgs& args)
    {
        image.validate_array("image");
        kernel.validate_array("kernel");

        const double initial_estimate = image.sum() / static_cast<double>(image.pixel_count);
        const Array2D<float> normalized_kernel = kernel.normalize();
        Array2D<float> estimate = Array2D<float>::ones(image.width, image.height) * initial_estimate;
        Array2D<float> ratios = Array2D<float>::zeros(image.width, image.height);
        Array2D<double> corrections = Array2D<double>::zeros(image.width, image.height);
        Array2D<double> sensitivity = generate_sensitivity(image, normalized_kernel);
        

        for (size_t iteration = 0;
             iteration < args.richardson_lucy_iterations;
             ++iteration) 
        {
            ratios = generate_ratio(image, estimate, normalized_kernel, ratios);
            corrections = generate_correction(ratios, normalized_kernel);
            const auto multiplicative_update = estimate.emul(corrections);
            estimate = update_estimate(estimate, corrections, sensitivity);
        }

        Array2D<float> output = estimate.clamp(0.0f, 1.0f);
        return output;
    }
}
