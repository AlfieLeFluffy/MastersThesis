/*
    * File:         conv_openacc.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "conv_internal.hpp"
#include "common/common.hpp"

using namespace std;

Array2D<float> convolve(const Array2D<float>& image,
                        const Array2D<float>& kernel)
{
    ConvInternal::validate_array(image, "image");
    ConvInternal::validate_array(kernel, "kernel");

    Array2D<float> output = ConvInternal::make_output(image);
    const auto image_width = SC_PD(image.width);
    const auto image_height = SC_PD(image.height);
    const auto kernel_width = SC_PD(kernel.width);
    const auto kernel_height = SC_PD(kernel.height);
    const auto center_x = kernel_width / 2;
    const auto center_y = kernel_height / 2;
    const float* image_data = image.values.data();
    const float* kernel_data = kernel.values.data();
    float* output_data = output.values.data();

    #pragma acc parallel loop collapse(2) copyin(image_data[0:image_count], kernel_data[0:kernel_count]) copyout(output_data[0:image_count])
    for (ptrdiff_t y = 0; y < image_height; ++y) {
        for (ptrdiff_t x = 0; x < image_width; ++x) {
            float sum = 0.0f;
            for (ptrdiff_t kernel_y = 0; kernel_y < kernel_height; ++kernel_y) {
                const auto offset_y = kernel_y - center_y;
                ptrdiff_t image_y = y;
                const bool y_in_bounds = offset_y < 0 ? -offset_y <= y : offset_y < image_height - y;
                if (!y_in_bounds)
                    continue;
                image_y += offset_y;

                for (ptrdiff_t kernel_x = 0; kernel_x < kernel_width; ++kernel_x) {
                    const auto offset_x = kernel_x - center_x;
                    ptrdiff_t image_x = x;
                    const bool x_in_bounds = offset_x < 0 ? -offset_x <= x : offset_x < image_width - x;
                    if (!x_in_bounds)
                        continue;
                    image_x += offset_x;

                    const size_t image_index =
                        SC_ST(image_y) * image.width +
                        SC_ST(image_x);
                    const size_t kernel_index =
                        SC_ST(kernel_height - 1 - kernel_y) *
                            kernel.width +
                        SC_ST(kernel_width - 1 - kernel_x);
                    sum += image_data[image_index] * kernel_data[kernel_index];
                }
            }


            sum = sum < 0.0f ? 0.0f : sum;
            sum = sum > 1.0f ? 1.0f : sum;
            output_data[SC_ST(y) * image.width +
                        SC_ST(x)] = sum;
        }
    }

    return output;
}

Array2D<float> dftconvolve(const Array2D<float>& image,
                           const Array2D<float>& kernel)
{
    return ConvInternal::dft_convolve(image, kernel);
}
