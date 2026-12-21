/*
    * File:         deconv_internal.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include "common/common.hpp"
#include "Deconv/deconv.hpp"

Array2D<float> wiener_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);

Array2D<float> tikhonov_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);

Array2D<float> richardson_lucy_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);

Array2D<float> wavelet_richardson_lucy_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);

Array2D<float> split_bregman_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);

Array2D<float> stochastic_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);
