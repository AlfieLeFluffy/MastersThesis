/*
    * File:         dft_openmp.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  OpenMP DFT implementation.
*/

#include "dft_internal.hpp"

namespace DFTInternal
{
    void transform_rows(Array2D<ComplexFloat>& values, bool inverse)
    {
        const auto height = static_cast<ptrdiff_t>(values.height);
        const size_t width = values.width;
        const LinePlan plan = make_line_plan(width, inverse);

        #pragma omp parallel
        {
            Workspace workspace;
            #pragma omp for schedule(static)
            for (ptrdiff_t row = 0; row < height; ++row) {
                ComplexFloat* row_ptr = values.values.data() + static_cast<size_t>(row) * width;
                transform_line(row_ptr, plan, workspace);
            }
        }
    }

    Array2D<ComplexFloat> transform_2d(const Array2D<ComplexFloat>& input,
                                       size_t width,
                                       size_t height,
                                       bool inverse)
    {
        return transform_2d_cpu(input, width, height, inverse);
    }
}
