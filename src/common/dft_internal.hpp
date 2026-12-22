/*
    * File:         dft_internal.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  Shared implementation details for the DFT backends.
*/

#pragma once

#include "dft.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common.hpp"

using namespace std;

namespace DFTInternal
{
    struct Workspace
    {
        vector<ComplexFloat> first;
    };

    struct LinePlan
    {
        size_t size = 0;
        size_t padded_size = 0;
        bool inverse = false;
        vector<ComplexFloat> chirp;
        vector<ComplexFloat> spectrum;
    };

    template <typename T>
    inline void validate_input(const Array2D<T>& input,
                               size_t width,
                               size_t height)
    {
        if (width == 0 || height == 0 || input.width != width ||
            input.height != height) {
            throw invalid_argument("transform dimensions must be non-zero and match the input");
        }

        if (height > numeric_limits<size_t>::max() / width ||
            input.values.size() != width * height) {
            throw invalid_argument("input must have non-zero dimensions and matching data");
        }

        const auto max_dimension = SC_ST(numeric_limits<ptrdiff_t>::max());
        if (width > max_dimension || height > max_dimension) {
            throw invalid_argument("input dimensions are too large");
        }
    }

    inline void radix2_fft(ComplexFloat* values, size_t size, bool inverse)
    {
        if (size == 1)
            return;

        for (size_t index = 1, reversed = 0; index < size; ++index) 
        {
            size_t bit = size >> 1;
            for (; reversed & bit; bit >>= 1)
                reversed ^= bit;

            reversed ^= bit;
            if (index < reversed)
                swap(values[index], values[reversed]);
        }

        for (size_t length = 2;; length <<= 1) 
        {
            const double angle = (inverse ? 2.0 : -2.0) * pi / length;
            const ComplexFloat step(SC_FL(cos(angle)), SC_FL(sin(angle)));
            const size_t half = length / 2;

            for (size_t offset = 0; offset < size; offset += length) 
            {
                ComplexFloat factor(1.0f, 0.0f);
                for (size_t index = 0; index < half; ++index) {
                    const ComplexFloat even = values[offset + index];
                    const ComplexFloat odd = values[offset + index + half] * factor;
                    values[offset + index] = even + odd;
                    values[offset + index + half] = even - odd;
                    factor *= step;
                }
            }
            if (length == size)
                break;
        }

        if (inverse) {
            const float scale = 1.0f / SC_FL(size);
            for (size_t index = 0; index < size; ++index)
                values[index] *= scale;
        }
    }

    inline size_t convolution_size(size_t size)
    {
        if (size > numeric_limits<size_t>::max() / 2 + 1)
            throw length_error("transform dimension is too large");

        const size_t required = size + (size - 1);
        size_t result = 1;
        while (result < required) 
        {
            if (result > numeric_limits<size_t>::max() / 2)
                throw length_error("transform dimension is too large");
            result <<= 1;
        }
        return result;
    }

    inline LinePlan make_line_plan(size_t size, bool inverse)
    {
        LinePlan plan;
        plan.size = size;
        plan.inverse = inverse;
        if (check_power_two(size))
            return plan;

        plan.padded_size = convolution_size(size);
        plan.chirp.resize(size);
        plan.spectrum.assign(plan.padded_size, ComplexFloat{});
        const double sign = inverse ? 1.0 : -1.0;
        for (size_t index = 0; index < size; ++index) {
            const double angle = sign * pi * SC_DB(index) * SC_DB(index) / SC_DB(size);
            plan.chirp[index] = ComplexFloat(SC_FL(cos(angle)), SC_FL(sin(angle)));
            const ComplexFloat inverse_chirp(plan.chirp[index].real(), -plan.chirp[index].imag());
            
            plan.spectrum[index] = inverse_chirp;
            if (index != 0)
                plan.spectrum[plan.padded_size - index] = inverse_chirp;
        }
        radix2_fft(plan.spectrum.data(), plan.padded_size, false);
        return plan;
    }

    inline void transform_line(ComplexFloat* values,
                               const LinePlan& plan,
                               Workspace& workspace)
    {
        if (plan.padded_size == 0) {
            radix2_fft(values, plan.size, plan.inverse);
            return;
        }

        workspace.first.assign(plan.padded_size, ComplexFloat{});
        for (size_t index = 0; index < plan.size; ++index)
            workspace.first[index] = values[index] * plan.chirp[index];

        radix2_fft(workspace.first.data(), plan.padded_size, false);
        for (size_t index = 0; index < plan.padded_size; ++index)
            workspace.first[index] *= plan.spectrum[index];
        radix2_fft(workspace.first.data(), plan.padded_size, true);

        const float scale = plan.inverse ? 1.0f / SC_FL(plan.size) : 1.0f;
        for (size_t index = 0; index < plan.size; ++index) {
            values[index] = workspace.first[index] * plan.chirp[index] * scale;
        }
    }

    void transform_rows(Array2D<ComplexFloat>& values, bool inverse);

    inline Array2D<ComplexFloat> transform_2d_cpu(
        const Array2D<ComplexFloat>& input,
        size_t width,
        size_t height,
        bool inverse)
    {
        validate_input(input, width, height);

        Array2D<ComplexFloat> output = input;
        transform_rows(output, inverse);

        Array2D<ComplexFloat> transposed = output.transpose();
        transform_rows(transposed, inverse);
        output = transposed.transpose();
        return output;
    }

    Array2D<ComplexFloat> transform_2d(const Array2D<ComplexFloat>& input,
                                       size_t width,
                                       size_t height,
                                       bool inverse);
}
