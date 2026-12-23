/*
    * File:         deconv_wrl.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "Conv/conv_internal.hpp"
#include "common/wt.hpp"
#include "Deconv/backends/deconv_errors.hpp"

using namespace std;

namespace DeconvWRL
{
    inline Array2D<double> generate_sensitivity(const Array2D<float>& image, const Array2D<float>& normalized_kernel){
        Array2D<float> ones = Array2D<float>::ones(image.width, image.height);
        Array2D<double> sensitivity = Array2D<double>::zeros(image.width, image.height);
        const ptrdiff_t loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        const size_t image_width = image.width; 
        int sensitivity_error = 0;

        
        #pragma omp parallel for schedule(static) reduction(|:sensitivity_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double value = ConvInternal::correlate_pixel<double>(
                ones, normalized_kernel, x, y, false);
            if (!isfinite(value) || value < 0.0) {
                sensitivity_error = 1;
                continue;
            }
            sensitivity.values[static_cast<size_t>(index)] = value;
        }
        check_wrl_error(sensitivity_error);

        return sensitivity;
    }

    void soft_threshold(Array2D<float>& detail, double threshold)
    {
        const auto loop_count = static_cast<ptrdiff_t>(detail.values.size());

        
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double value = detail.values[index];
            const double magnitude = max(0.0, abs(value) - threshold);
            detail.values[index] = static_cast<float>(copysign(magnitude, value));
        }
    }

    Array2D<float> multilevel_wavelet_shrink(
        const Array2D<float>& input,
        double threshold,
        size_t maximum_levels
    )
    {
        struct WaveletLevel
        {
            size_t width;
            size_t height;
            WaveletTransform::DWCoefficients coefficients;
        };

        const double haar_scale = 1.0 / sqrt(2.0);
        const vector<double> haar_low{haar_scale, haar_scale};
        const vector<double> haar_high{haar_scale, -haar_scale};
        const double diagonal_threshold = threshold * sqrt(2.0);
        if (!isfinite(diagonal_threshold)){
            int error = 64;
            check_wrl_error(error);
        }

        Array2D<float> approximation = input;
        vector<WaveletLevel> levels;
        for (size_t level = 0;
             level < maximum_levels &&
             approximation.width > 1 && approximation.height > 1;
             ++level) {
            auto coefficients = WaveletTransform::dwt(
                approximation, 
                haar_low, 
                haar_high, 
                WaveletTransform::WaveletBoundaryMode::zero
            );
            soft_threshold(coefficients.horizontal_detail, threshold);
            soft_threshold(coefficients.vertical_detail, threshold);
            soft_threshold(coefficients.diagonal_detail, diagonal_threshold);

            Array2D<float> next_approximation = coefficients.approximation;
            levels.push_back({
                approximation.width,
                approximation.height,
                move(coefficients)
            });
            approximation = move(next_approximation);
        }

        for (size_t level = levels.size(); level > 0; --level) {
            auto& current = levels[level - 1];
            current.coefficients.approximation = move(approximation);
            approximation =
                WaveletTransform::idwt(
                    current.coefficients,
                    current.width,
                    current.height,
                    haar_low,
                    haar_high,
                    WaveletTransform::WaveletBoundaryMode::zero
            );
        }
        return approximation;
    }

    inline Array2D<float> generate_ratio(
            const Array2D<float>& image, 
            const Array2D<float>& estimate, 
            const Array2D<float>& normalized_kernel, 
            Array2D<float>& ratios
        ){
        const size_t pixel_count = image.pixel_count;
        const auto loop_count = static_cast<ptrdiff_t>(pixel_count);
        const size_t image_width = image.width;
        const double max_double = numeric_limits<float>::max();
        int ratio_error = 0;

        
        #pragma omp parallel for schedule(static) reduction(|:ratio_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double prediction = ConvInternal::convolve_pixel<double>(
                estimate, normalized_kernel, x, y, false);
            const double observation = image.values[static_cast<size_t>(index)];
            if (!isfinite(prediction) || prediction < 0.0) {
                ratio_error |= 2;
            } else if (prediction == 0.0) {
                if (observation > 0.0)
                    ratio_error |= 4;
                ratios.values[static_cast<size_t>(index)] = 0.0f;
            } else {
                const double ratio = observation / prediction;
                if (!isfinite(ratio) || ratio > max_double) {
                    ratio_error |= 8;
                } else {
                    ratios.values[static_cast<size_t>(index)] =
                        static_cast<float>(ratio);
                }
            }
        }
        check_wrl_error(ratio_error);
        
        return ratios;
    }

    inline Array2D<double> generate_correction(
            const Array2D<float>& ratios, 
            const Array2D<float>& normalized_kernel
        ){
        const size_t pixel_count = ratios.pixel_count;
        const auto loop_count = static_cast<ptrdiff_t>(pixel_count);
        const size_t image_width = ratios.width;
        Array2D<double> corrections = Array2D<double>::zeros(ratios.width, ratios.height);
        int correction_error = 0;

            
        #pragma omp parallel for schedule(static) reduction(|:correction_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const ptrdiff_t x = index % image_width;
            const ptrdiff_t y = index / image_width;
            const double value = ConvInternal::correlate_pixel<double>(
                ratios, normalized_kernel, x, y, false);
            if (!isfinite(value) || value < 0.0) {
                correction_error |= 1;
                continue;
            }
            corrections.values[static_cast<size_t>(index)] = value;
        }
        check_wrl_error(correction_error);

        return corrections;
    }

    inline Array2D<float> generate_update(const Array2D<float>& estimate, const Array2D<double>& corrections, const Array2D<double>& sensitivity){
        const auto loop_count = static_cast<ptrdiff_t>(estimate.pixel_count);
        Array2D<float> update = Array2D<float>::zeros(estimate.width, estimate.height);
        int update_error = 0;

        #pragma omp parallel for schedule(static) reduction(|:update_error) if(loop_count >= 4096)
        for (ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            const double norm = sensitivity.values[pixel];
            if (norm == 0.0) {
                update.values[pixel] = 0.0f;
                continue;
            }
            const double value =
                static_cast<double>(estimate.values[pixel]) *
                corrections.values[pixel] / norm;
            if (!isfinite(value) || value < 0.0 || value > numeric_limits<float>::max()) {
                update_error |= 16;
                continue;
            }
            update.values[pixel] = static_cast<float>(value);
        }
        check_wrl_error(update_error);

        return update;
    }

    Array2D<float> wavelet_richardson_lucy_deconvolve(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        const ProgramArgs& args)
    {
        image.validate_array("image");
        kernel.validate_array("kernel");

        const Array2D<float> normalized_kernel = kernel.normalize();

        const double initial_estimate = image.sum() / static_cast<double>(image.pixel_count);
        if (!is_finite_abs(initial_estimate)){
            int error = 128;
            check_wrl_error(error);
        }
        
        Array2D<double> sensitivity = generate_sensitivity(image, normalized_kernel);
        Array2D<float> estimate = Array2D<float>::ones(image.width, image.height) * static_cast<float>(initial_estimate);
        Array2D<float> ratios = Array2D<float>::zeros(image.width, image.height);
        Array2D<double> corrections = Array2D<double>::zeros(image.width, image.height);
        Array2D<float> update = Array2D<float>::zeros(image.width, image.height);
        

        for (size_t iteration = 0;
            iteration < args.richardson_lucy_iterations;
            ++iteration) 
        {
            ratios = generate_ratio(image, estimate, normalized_kernel, ratios);
            corrections = generate_correction(ratios, normalized_kernel);
            update = generate_update(estimate, corrections, sensitivity);
            estimate = multilevel_wavelet_shrink(update, args.wavelet_threshold, args.wavelet_levels);

            int estimate_error = 0;
            const auto loop_count = static_cast<ptrdiff_t>(estimate.values.size());
            #pragma omp parallel for schedule(static) reduction(|:estimate_error) if(loop_count >= 4096)
            for (ptrdiff_t index = 0; index < loop_count; ++index) {
                float& value = estimate.values[static_cast<size_t>(index)];
                if (!isfinite(value)) {
                    estimate_error |= 32;
                    continue;
                }
                value = max(value, 0.0f);
            }
            check_wrl_error(estimate_error);
        }

        Array2D<float> output = estimate.clamp(0.0f, 1.0f);
        return output;
    }
}