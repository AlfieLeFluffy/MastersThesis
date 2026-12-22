/*
    * File:         deconv.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "Deconv/backends/openacc/deconv_linear.hpp"
#include "Deconv/backends/openacc/deconv_rl.hpp"
#include "Deconv/backends/openacc/deconv_wrl.hpp"
#include "Deconv/backends/openacc/deconv_sb.hpp"
#include "Deconv/backends/openacc/deconv_stoch.hpp"

Array2D<float> wiener_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvLinear::wiener_deconvolve(image, kernel, args);
}

Array2D<float> tikhonov_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvLinear::tikhonov_deconvolve(image, kernel, args);
}

Array2D<float> richardson_lucy_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvRL::richardson_lucy_deconvolve(image, kernel, args);
}

Array2D<float> wavelet_richardson_lucy_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvWRL::wavelet_richardson_lucy_deconvolve(image, kernel, args);
}

Array2D<float> split_bregman_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvSplitBregman::split_bregman_deconvolve(
        image, kernel, args);
}

Array2D<float> stochastic_deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args)
{
    return DeconvStochastic::stochastic_deconvolve(image, kernel, args);
}
