/*
    * File:         deconv.cu

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "Deconv/backends/deconv_internal.hpp"

Array2D<float> wiener_deconvolve(const Array2D<float>& image,
                                 const Array2D<float>& kernel,
                                 const ProgramArgs& args)
{
    throw NotImplemented("CUDA Wiener deconvolution");
}

Array2D<float> tikhonov_deconvolve(const Array2D<float>& image,
                                   const Array2D<float>& kernel,
                                   const ProgramArgs& args)
{
    throw NotImplemented("CUDA Tikhonov deconvolution");
}

Array2D<float> richardson_lucy_deconvolve(const Array2D<float>&,
                                          const Array2D<float>&,
                                          const ProgramArgs&)
{
    throw NotImplemented("CUDA Richardson-Lucy deconvolution");
}

Array2D<float> wavelet_richardson_lucy_deconvolve(const Array2D<float>&,
                                          const Array2D<float>&,
                                          const ProgramArgs&)
{
    throw NotImplemented("CUDA Wavelet-Richardson-Lucy deconvolution");
}

Array2D<float> split_bregman_deconvolve(const Array2D<float>&,
                                        const Array2D<float>&,
                                        const ProgramArgs&)
{
    throw NotImplemented("CUDA Split-Bregman deconvolution");
}

Array2D<float> stochastic_deconvolve(const Array2D<float>&,
                                     const Array2D<float>&,
                                     const ProgramArgs&)
{
    throw NotImplemented("CUDA Stochastic deconvolution");
}