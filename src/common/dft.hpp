/*
    * File:         dft.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <cstddef>
#include <complex>

#include "common/structs.hpp"
#include "common/common.hpp"

using namespace std;

// DFT float
Array2D<ComplexFloat> dft(const Array2D<float>& input);

Array2D<ComplexFloat> dft(
    const Array2D<float>& input,
    size_t width,
    size_t height
);

// DFT complex
Array2D<ComplexFloat> dft(const Array2D<complex<float>>& input);

Array2D<ComplexFloat> dft(
    const Array2D<complex<float>>& input,
    size_t width,
    size_t height
);

// IDFT complex
Array2D<complex<float>> idft(const Array2D<complex<float>>& input);

Array2D<complex<float>> idft(
    const Array2D<complex<float>>& input,
    size_t width,
    size_t height
);
