/*
    * File:         dft.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  Public DFT interface.
*/

#include "dft.hpp"

#include "dft_internal.hpp"

using namespace std;

Array2D<complex<float>> dft(const Array2D<float>& input)
{
    return dft(input, input.width, input.height);
}

Array2D<complex<float>> dft(const Array2D<float>& input,
                            size_t width,
                            size_t height)
{
    DFTInternal::validate_input(input, width, height);

    Array2D<ComplexFloat> complex_input;
    complex_input.width = width;
    complex_input.height = height;
    complex_input.values.reserve(input.values.size());
    for (const float value : input.values)
        complex_input.values.emplace_back(value, 0.0f);
    return dft(complex_input, width, height);
}

Array2D<complex<float>> dft(const Array2D<complex<float>>& input)
{
    return dft(input, input.width, input.height);
}

Array2D<complex<float>> dft(const Array2D<complex<float>>& input,
                            size_t width,
                            size_t height)
{
    return DFTInternal::transform_2d(input, width, height, false);
}

Array2D<complex<float>> idft(const Array2D<complex<float>>& input)
{
    return idft(input, input.width, input.height);
}

Array2D<complex<float>> idft(const Array2D<complex<float>>& input,
                             size_t width,
                             size_t height)
{
    return DFTInternal::transform_2d(input, width, height, true);
}
