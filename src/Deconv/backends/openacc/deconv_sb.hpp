/*
    * File:         deconv_sb.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <utility>

#include "common/dft.hpp"
#include "common/common.hpp"
#include "Deconv/backends/openmp/deconv_linear.hpp"
#include "Deconv/backends/deconv_errors.hpp"

using namespace std;

namespace DeconvSplitBregman
{
    struct SBFData
    {
        Array2D<ComplexDouble> data;
        Array2D<ComplexDouble> gradient_x;
        Array2D<ComplexDouble> gradient_y;
        Array2D<double> denominator;
    };

    inline SBFData setup_frequency_data(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        double penalty)
    {
        DeconvLinear::FDData linear_data = DeconvLinear::prepare_frequency_domain_data(image, kernel);
        Array2D<ComplexDouble> data = linear_data.image_spectrum.emul(linear_data.conjugated_kernel_spectrum);
        Array2D<ComplexDouble> gradient_array_x = Array2D<ComplexDouble>::zeros(image.width, image.height);
        Array2D<ComplexDouble> gradient_array_y = Array2D<ComplexDouble>::zeros(image.width, image.height);
        Array2D<double> denominator = Array2D<double>::zeros(image.width, image.height);

        const auto loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        int frequency_error = 0;
        #pragma omp parallel for schedule(static) reduction(|:frequency_error) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const size_t x = index % image.width;
            const size_t y = index / image.width;

            const double angle_x = 2.0 * pi * static_cast<double>(x) / static_cast<double>(image.width);
            const double angle_y = 2.0 * pi * static_cast<double>(y) / static_cast<double>(image.height);

            const ComplexDouble gradient_x(cos(angle_x) - 1.0, sin(angle_x));
            const ComplexDouble gradient_y(cos(angle_y) - 1.0, sin(angle_y));

            gradient_array_x.values[index] = conj(gradient_x);
            gradient_array_y.values[index] = conj(gradient_y);

            const double value = linear_data.response_power.values[index] + penalty * (norm(gradient_x) + norm(gradient_y));
            if (!isfinite(value) || value < 0.0) {
                frequency_error |= 1;
                continue;
            }
            denominator.values[index] = value;
        }
        check_sb_error(frequency_error);

        return {
            move(data),
            move(gradient_array_x),
            move(gradient_array_y),
            move(denominator)
        };
    }

    inline void generate_periodic_gradient(
        const Array2D<float>& image,
        Array2D<float>& gradient_x,
        Array2D<float>& gradient_y)
    {
        const auto loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        int gradient_error = 0;

        #pragma omp parallel for schedule(static) reduction(|:gradient_error) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const size_t x = index % image.width;
            const size_t y = index / image.width;
            const size_t next_x = (x + 1) % image.width;
            const size_t next_y = (y + 1) % image.height;
            const double dx = static_cast<double>(image.values[y * image.width + next_x]) - image.values[index];
            const double dy = static_cast<double>(image.values[next_y * image.width + x]) - image.values[index];
            if (!is_finite_abs(dx, dy))
            {
                gradient_error |= 2;
                continue;
            }
            gradient_x.values[index] = static_cast<float>(dx);
            gradient_y.values[index] = static_cast<float>(dy);
        }
        check_sb_error(gradient_error);
    }

    inline void update_split_variables(
        const Array2D<float>& estimate,
        Array2D<float>& split_x,
        Array2D<float>& split_y,
        Array2D<float>& dual_x,
        Array2D<float>& dual_y,
        double tv_weight,
        double penalty)
    {
        Array2D<float> gradient_array_x = Array2D<float>::zeros(estimate.width, estimate.height);
        Array2D<float> gradient_array_y = Array2D<float>::zeros(estimate.width, estimate.height);
        generate_periodic_gradient(estimate, gradient_array_x, gradient_array_y);

        const auto loop_count = static_cast<ptrdiff_t>(estimate.pixel_count);
        const double threshold = tv_weight / penalty;
        int update_error = 0;

        #pragma omp parallel for schedule(static) reduction(|:update_error) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const double value_x = static_cast<double>(gradient_array_x.values[index]) + dual_x.values[index];
            const double value_y = static_cast<double>(gradient_array_y.values[index]) + dual_y.values[index];
            const double magnitude = hypot(value_x, value_y);

            if (!is_finite(magnitude))
            {
                update_error |= 4;
                continue;
            }

            const double scale = magnitude > threshold ? (magnitude - threshold) / magnitude : 0.0;
            const double next_split_x = scale * value_x;
            const double next_split_y = scale * value_y;
            const double next_dual_x = dual_x.values[index] + gradient_array_x.values[index] - next_split_x;
            const double next_dual_y = dual_y.values[index] + gradient_array_y.values[index] - next_split_y;
            if (!is_finite_abs(next_split_x, next_split_y, next_dual_x, next_dual_y))
            {
                update_error |= 4;
                continue;
            }
            split_x.values[index] = static_cast<float>(next_split_x);
            split_y.values[index] = static_cast<float>(next_split_y);
            dual_x.values[index] = static_cast<float>(next_dual_x);
            dual_y.values[index] = static_cast<float>(next_dual_y);
        }
        check_sb_error(update_error);
    }

    inline Array2D<float> split_bregman_deconvolve(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        const ProgramArgs& args)
    {
        image.validate_array("image");
        kernel.validate_array("kernel");

        double kernel_sum = kernel.sum();
        if (!is_finite_positive(kernel_sum)){
            int error = 64;
            check_sb_error(error);
        }

        const Array2D<float> normalized_kernel = kernel.normalize();

        const SBFData frequency_data = setup_frequency_data(image, normalized_kernel, args.split_bregman_mu);
        const auto loop_count = static_cast<ptrdiff_t>(image.pixel_count);
        const double max_float = numeric_limits<float>::max();

        Array2D<float> estimate = image.copy();
        Array2D<float> split_x = Array2D<float>::zeros(image.width, image.height);
        Array2D<float> split_y = Array2D<float>::zeros(image.width, image.height);
        Array2D<float> dual_x = Array2D<float>::zeros(image.width, image.height);
        Array2D<float> dual_y = Array2D<float>::zeros(image.width, image.height);
        generate_periodic_gradient(estimate, split_x, split_y);

        for (size_t iteration = 0;
             iteration < args.split_bregman_iterations;
             ++iteration) 
        {
            Array2D<float> rhs_x = Array2D<float>::zeros(image.width, image.height);
            Array2D<float> rhs_y = Array2D<float>::zeros(image.width, image.height);
            int rhs_error = 0;
            
            #pragma omp parallel for schedule(static) reduction(|:rhs_error) if(loop_count >= 4096)
            for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
                const size_t index = static_cast<size_t>(offset);
                const double value_x = static_cast<double>(split_x.values[index]) - dual_x.values[index];
                const double value_y = static_cast<double>(split_y.values[index]) - dual_y.values[index];
                if (!is_finite_abs(value_x, value_y)) 
                {
                    rhs_error |= 8;
                    continue;
                }
                rhs_x.values[index] = static_cast<float>(value_x);
                rhs_y.values[index] = static_cast<float>(value_y);
            }
            check_sb_error(rhs_error);

            const auto rhs_x_spectrum = dft(rhs_x);
            const auto rhs_y_spectrum = dft(rhs_y);
            Array2D<ComplexFloat> estimate_spectrum = Array2D<ComplexFloat>::zeros(image.width, image.height);
            int solve_error = 0;

            #pragma omp parallel for schedule(static) reduction(|:solve_error) if(loop_count >= 4096)
            for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
                const size_t index = static_cast<size_t>(offset);
                const ComplexDouble x_term = ComplexDouble(rhs_x_spectrum.values[index].real(), rhs_x_spectrum.values[index].imag());
                const ComplexDouble y_term = ComplexDouble(rhs_y_spectrum.values[index].real(), rhs_y_spectrum.values[index].imag());
                const ComplexDouble numerator = frequency_data.data.values[index] + args.split_bregman_mu * (frequency_data.gradient_x.values[index] * x_term + frequency_data.gradient_y.values[index] * y_term);
                const double denominator = frequency_data.denominator.values[index];
                
                if (!is_finite(denominator) 
                    || !is_finite(numerator)) 
                {
                    solve_error |= 16;
                    continue;
                }

                const ComplexDouble value = denominator > 0.0 ? numerator / denominator : ComplexDouble(0.0, 0.0);

                if (!is_finite_abs(value)) {
                    solve_error |= 1;
                    continue;
                }

                estimate_spectrum.values[index] = ComplexFloat(static_cast<float>(value.real()), static_cast<float>(value.imag()));
            }
            check_sb_error(solve_error);

            const auto spatial_estimate = idft(estimate_spectrum);
            int estimate_error = 0;

            #pragma omp parallel for schedule(static) reduction(|:estimate_error) if(loop_count >= 4096)
            for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
                const size_t index = static_cast<size_t>(offset);
                const float value = spatial_estimate.values[index].real();

                if (!is_finite(value)) 
                {
                    estimate_error |= 32;
                    continue;
                }

                estimate.values[index] = max(value, 0.0f);
            }
            check_sb_error(estimate_error);

            update_split_variables(
                estimate,
                split_x,
                split_y,
                dual_x,
                dual_y,
                args.split_bregman_lambda,
                args.split_bregman_mu);
        }

        return estimate.clamp(0.0f, 1.0f);
    }
}
