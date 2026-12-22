/*
    * File:         dft_openacc.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  OpenACC DFT implementation.
*/

#include "dft_internal.hpp"
#include "common.hpp"

namespace DFTInternal
{
    namespace
    {
        vector<ComplexFloat> make_radix2_twiddles(size_t size, bool inverse)
        {
            vector<ComplexFloat> twiddles(max(size / 2, size_t{1}));
            const double sign = inverse ? 2.0 : -2.0;
            for (size_t index = 0; index < size / 2; ++index) {
                const double angle = sign * pi * SC_DB(index) / SC_DB(size);
                twiddles[index] = ComplexFloat(SC_FL(cos(angle)), SC_FL(sin(angle)));
            }
            return twiddles;
        }

        void transform_rows_openacc(ComplexFloat* values,
                                    size_t width,
                                    size_t height,
                                    const ComplexFloat* twiddles,
                                    size_t value_count,
                                    size_t twiddle_count,
                                    bool inverse)
        {
            const auto row_count = static_cast<ptrdiff_t>(height);
            const auto fft_size = static_cast<ptrdiff_t>(width);

            #pragma acc parallel loop collapse(2) present(values[0:value_count]) if(value_count >= 4096)
            for (ptrdiff_t row = 0; row < row_count; ++row) {
                for (ptrdiff_t index = 1; index < fft_size; ++index) {
                    ptrdiff_t remaining = index;
                    ptrdiff_t reversed = 0;
                    for (ptrdiff_t bit = fft_size / 2; bit != 0; bit /= 2) {
                        if (remaining & 1)
                            reversed |= bit;
                        remaining >>= 1;
                    }

                    if (index < reversed) {
                        const size_t base = SC_ST(row) * width;
                        const ComplexFloat value = values[base + index];
                        values[base + index] = values[base + reversed];
                        values[base + reversed] = value;
                    }
                }
            }

            for (size_t length = 2; length <= width; length <<= 1) 
            {
                const size_t half = length / 2;
                const auto butterflies_per_row = static_cast<ptrdiff_t>(width / 2);
                const size_t twiddle_stride = width / length;

                #pragma acc parallel loop collapse(2) present(values[0:value_count], twiddles[0:twiddle_count]) if(value_count >= 4096)
                for (ptrdiff_t row = 0; row < row_count; ++row) {
                    for (ptrdiff_t butterfly = 0;
                         butterfly < butterflies_per_row;
                         ++butterfly) {
                        const size_t group = SC_ST(butterfly) / half;
                        const size_t offset = SC_ST(butterfly) % half;

                        const size_t even_index = SC_ST(row) * width + group * length + offset;
                        const size_t odd_index = even_index + half;
                        const size_t twiddle_index = offset * twiddle_stride;

                        const ComplexFloat even = values[even_index];
                        const ComplexFloat odd = values[odd_index];
                        const ComplexFloat twiddle = twiddles[twiddle_index];

                        const float product_real = odd.real() * twiddle.real() - odd.imag() * twiddle.imag();
                        const float product_imag = odd.real() * twiddle.imag() + odd.imag() * twiddle.real();

                        values[even_index] = ComplexFloat(even.real() + product_real, even.imag() + product_imag);
                        values[odd_index] = ComplexFloat(even.real() - product_real, even.imag() - product_imag);
                    }
                }

                if (length == width)
                    break;
            }

            if (inverse) {
                const float scale = 1.0f / SC_FL(width);
                #pragma acc parallel loop collapse(2) present(values[0:value_count]) if(value_count >= 4096)
                for (ptrdiff_t row = 0; row < row_count; ++row) {
                    for (ptrdiff_t index = 0; index < fft_size; ++index) {
                        const size_t value_index = SC_ST(row) * width + SC_ST(index);
                        values[value_index] = ComplexFloat(values[value_index].real() * scale, values[value_index].imag() * scale);
                    }
                }
            }
        }

        void transpose_openacc(const ComplexFloat* source,
                               ComplexFloat* destination,
                               size_t width,
                               size_t height,
                               size_t value_count)
        {
            const auto row_count = static_cast<ptrdiff_t>(height);
            const auto column_count = static_cast<ptrdiff_t>(width);

            #pragma acc parallel loop collapse(2) present(source[0:value_count], destination[0:value_count]) if(value_count >= 4096)
            for (ptrdiff_t y = 0; y < row_count; ++y) {
                for (ptrdiff_t x = 0; x < column_count; ++x) {
                    destination[SC_ST(x) * height + SC_ST(y)] = 
                        source[SC_ST(y) * width + SC_ST(x)];
                }
            }
        }

        void transform_2d_openacc(Array2D<ComplexFloat>& output,
                                  size_t width,
                                  size_t height,
                                  bool inverse)
        {
            const size_t value_count = output.pixel_count;
            Array2D<ComplexFloat> transposed = Array2D<ComplexFloat>::zeros(height, width);
            vector<ComplexFloat> width_twiddles = make_radix2_twiddles(width, inverse);
            vector<ComplexFloat> height_twiddles = make_radix2_twiddles(height, inverse);
            ComplexFloat* output_values = output.values.data();
            ComplexFloat* transposed_values = transposed.values.data();
            const ComplexFloat* width_twiddle_values = width_twiddles.data();
            const ComplexFloat* height_twiddle_values = height_twiddles.data();
            const size_t width_twiddle_count = width_twiddles.size();
            const size_t height_twiddle_count = height_twiddles.size();

            #pragma acc data copy(output_values[0:value_count]) create(transposed_values[0:value_count]) copyin(width_twiddle_values[0:width_twiddle_count], height_twiddle_values[0:height_twiddle_count]) if(value_count >= 4096)
            {
                transform_rows_openacc(
                    output_values,
                    width,
                    height,
                    width_twiddle_values,
                    value_count,
                    width_twiddle_count,
                    inverse);
                transpose_openacc(
                    output_values,
                    transposed_values,
                    width,
                    height,
                    value_count);
                transform_rows_openacc(
                    transposed_values,
                    height,
                    width,
                    height_twiddle_values,
                    value_count,
                    height_twiddle_count,
                    inverse);
                transpose_openacc(
                    transposed_values,
                    output_values,
                    height,
                    width,
                    value_count);
            }
        }
    }

    void transform_rows(Array2D<ComplexFloat>& values, bool inverse)
    {
        const auto height = static_cast<ptrdiff_t>(values.height);
        const size_t width = values.width;
        const LinePlan plan = make_line_plan(width, inverse);
        Workspace workspace;

        for (ptrdiff_t row = 0; row < height; ++row) {
            ComplexFloat* row_ptr = values.values.data() + SC_ST(row) * width;
            transform_line(row_ptr, plan, workspace);
        }
    }

    Array2D<ComplexFloat> transform_2d(const Array2D<ComplexFloat>& input,
                                       size_t width,
                                       size_t height,
                                       bool inverse)
    {
        validate_input(input, width, height);

        Array2D<ComplexFloat> output = input;
        if (output.pixel_count >= 4096 
            && check_power_two(width)
            && check_power_two(height)) 
        {
            transform_2d_openacc(output, width, height, inverse);
            return output;
        }

        return transform_2d_cpu(input, width, height, inverse);
    }
}
