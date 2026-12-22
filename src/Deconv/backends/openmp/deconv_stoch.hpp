/*
    * File:         deconv_stoch.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

#include "Deconv/backends/deconv_errors.hpp"
#include "Conv/conv_internal.hpp"
#include "common/structs.hpp"

using namespace std;

namespace DeconvStochastic
{
    inline Array2D<double> apply_periodic_laplacian(
        const Array2D<double>& input)
    {
        Array2D<double> output =
            Array2D<double>::zeros(input.width, input.height);
        const auto loop_count = SC_PD(input.pixel_count);

        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = SC_ST(offset);
            const size_t x = index % input.width;
            const size_t y = index / input.width;
            const size_t left = y * input.width + (x == 0 ? input.width - 1 : x - 1);
            const size_t right = y * input.width + (x + 1 == input.width ? 0 : x + 1);
            const size_t up = (y == 0 ? input.height - 1 : y - 1) * input.width + x;
            const size_t down = (y + 1 == input.height ? 0 : y + 1) * input.width + x;
            output.values[index] = 4.0 * input.values[index] - input.values[left] - input.values[right] - input.values[up] - input.values[down];
        }
        return output;
    }

    inline Array2D<double> generate_regularization_gradient(
        const Array2D<float>& estimate,
        StochasticRegularization regularization)
    {
        Array2D<double> gradient = Array2D<double>::zeros(estimate.width, estimate.height);
        if (regularization == StochasticRegularization::none)
            return gradient;

        if (regularization == StochasticRegularization::identity) {
            const auto loop_count = SC_PD(estimate.pixel_count);

            #pragma omp parallel for schedule(static) if(loop_count >= 4096)
            for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
                const size_t index = SC_ST(offset);
                gradient.values[index] = estimate.values[index];
            }
            return gradient;
        }

        Array2D<double> working = Array2D<double>::zeros(estimate.width, estimate.height);
        const auto loop_count = SC_PD(estimate.pixel_count);

        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
            const size_t index = SC_ST(offset);
            working.values[index] = estimate.values[index];
        }

        gradient = apply_periodic_laplacian(working);

        if (regularization == StochasticRegularization::laplacian)
            gradient = apply_periodic_laplacian(gradient);
        
        return gradient;
    }

    inline void generate_sample_gradient(
        const Array2D<float>& estimate,
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        size_t output_index,
        double inverse_batch_size,
        vector<double>& gradient)
    {
        const ptrdiff_t x = SC_PD(output_index % image.width);
        const ptrdiff_t y = SC_PD(output_index / image.width);
        const double prediction = ConvInternal::convolve_pixel<double>(estimate, kernel, x, y, false);
        const double residual = prediction - SC_DB(image.values[output_index]);
        if (!is_finite(prediction, residual)){
            int error = 4;
            check_stoch_error(error);
        }

        const ptrdiff_t center_x = SC_PD(kernel.width / 2);
        const ptrdiff_t center_y = SC_PD(kernel.height / 2);
        const ptrdiff_t image_width = SC_PD(image.width);
        const ptrdiff_t image_height = SC_PD(image.height);

        for (ptrdiff_t kernel_y = 0;
             kernel_y < SC_PD(kernel.height);
             ++kernel_y) 
        {
            const ptrdiff_t image_y = y + kernel_y - center_y;

            if (image_y < 0 || image_y >= image_height)
                continue;
            
            for (ptrdiff_t kernel_x = 0;
                 kernel_x < SC_PD(kernel.width);
                 ++kernel_x) 
            {
                const ptrdiff_t image_x = x + kernel_x - center_x;
                if (image_x < 0 || image_x >= image_width)
                    continue;

                const size_t image_index = SC_ST(image_y) * image.width + SC_ST(image_x);
                const size_t kernel_index = (kernel.height - 1 - SC_ST(kernel_y)) * kernel.width + kernel.width - 1 - SC_ST(kernel_x);
                gradient[image_index] += residual * inverse_batch_size * SC_DB(kernel.values[kernel_index]);
            }
        }
    }

    inline Array2D<float> stochastic_deconvolve(
        const Array2D<float>& image,
        const Array2D<float>& kernel,
        const ProgramArgs& args)
    {

        double kernel_sum = kernel.sum();
        if (!is_finite_positive(kernel_sum)){
            int error = 1;
            check_stoch_error(error);
        }

        Array2D<float> normalized_kernel = kernel.normalize();

        Array2D<float> estimate = image.copy();
        const size_t pixel_count = image.pixel_count;
        const double inverse_batch_size = 1.0 / SC_DB(args.stochastic_batch_size);
        mt19937 random_engine(0);
        uniform_int_distribution<size_t> sample_pixel(0, pixel_count - 1);
        const auto loop_count = SC_PD(pixel_count);

        for (size_t iteration = 0;
             iteration < args.stochastic_iterations;
             ++iteration) 
        {
            vector<double> data_gradient(pixel_count, 0.0);

            for (size_t sample = 0;
                 sample < args.stochastic_batch_size;
                 ++sample) 
            {
                generate_sample_gradient(
                    estimate,
                    image,
                    normalized_kernel,
                    sample_pixel(random_engine),
                    inverse_batch_size,
                    data_gradient);
            }

            const Array2D<double> regularization_gradient = generate_regularization_gradient(estimate, args.stochastic_regularization);
            int update_error = 0;

            #pragma omp parallel for schedule(static) reduction(|:update_error) if(loop_count >= 4096)
            for (ptrdiff_t offset = 0; offset < loop_count; ++offset) {
                const size_t index = SC_ST(offset);
                const double gradient = data_gradient[index] + args.stochastic_lambda * regularization_gradient.values[index];
                const double value = SC_DB(estimate.values[index]) - args.stochastic_learning_rate * gradient;
                if (!is_finite(gradient) 
                    || !is_finite_abs(value)) 
                {
                    update_error |= 2;
                    continue;
                }
                estimate.values[index] = value;
            }
            check_stoch_error(update_error);
            
            estimate.clamp(0.0f, 1.0f);
        }

        return estimate;
    }
}
