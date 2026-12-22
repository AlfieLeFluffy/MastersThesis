/*
    * File:         deconv.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "Deconv/deconv.hpp"
#include "Deconv/backends/deconv_internal.hpp"

#include <stdexcept>

Array2D<float> deconvolve(const Array2D<float>& image,
                          const Array2D<float>& kernel,
                          const ProgramArgs& args)
{
    switch (args.decon_type) {
        case DeconvolutionType::wiener:
            return wiener_deconvolve(image, kernel, args);
        case DeconvolutionType::tikhonov:
            return tikhonov_deconvolve(image, kernel, args);
        case DeconvolutionType::richardson_lucy:
            return richardson_lucy_deconvolve(image, kernel, args);
        case DeconvolutionType::wavelet_richardson_lucy:
            return wavelet_richardson_lucy_deconvolve(image, kernel, args);
        case DeconvolutionType::split_bregman:
            return split_bregman_deconvolve(image, kernel, args);
        case DeconvolutionType::stochastic:
            return stochastic_deconvolve(image, kernel, args);
    }

    throw std::invalid_argument("unsupported deconvolution method");
}
