/*
    * File:         deconv_errors.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <stdexcept>

using namespace std;

inline void check_linear_error(int& error){
    if (error & 1)
        throw overflow_error("Deconvolution frequency response is not finite");
    if (error & 2)
        throw overflow_error("Deconvolution estimate exceeds the supported range");
    if (error & 4)
        throw overflow_error("Deconvolution output contains a non-finite value");
}

inline void check_rl_error(int& error){
    if (error & 1)
        throw overflow_error("Richardson-Lucy forward projection is not finite");
    if (error & 2)
        throw domain_error("Richardson-Lucy kernel cannot explain a positive image pixel");
    if (error & 4)
        throw overflow_error("Richardson-Lucy ratio exceeds the supported range");
    if (error & 8)
        throw overflow_error("Richardson-Lucy sensitivity is not finite");
    if (error & 16)
        throw overflow_error("Richardson-Lucy back-projection is not finite");
}

inline void check_wrl_error(int& error){
    if (error & 1)
        throw overflow_error("Wavelet Richardson-Lucy sensitivity is not finite");
    if (error & 2)
        throw overflow_error("Wavelet Richardson-Lucy forward projection is not finite");
    if (error & 4)
        throw domain_error("Wavelet Richardson-Lucy kernel cannot explain a positive image pixel");
    if (error & 8)
        throw overflow_error("Wavelet Richardson-Lucy ratio exceeds the supported range");
    if (error & 16)
        throw overflow_error("Wavelet Richardson-Lucy estimate exceeds the supported range");
    if (error & 32)
        throw overflow_error("Wavelet Richardson-Lucy estimate is not finite");
    if (error & 64)
        throw overflow_error("wavelet detail threshold is too large");
    if (error & 128)
        throw overflow_error("Wavelet Richardson-Lucy initial estimate exceeds the supported range");
}

inline void check_sb_error(int& error){
    if (error & 1)
        throw overflow_error("Split-Bregman frequency response is not finite");
    if (error & 2)
        throw overflow_error("Split-Bregman gradient is not representable");
    if (error & 4)
        throw overflow_error("Split-Bregman auxiliary variable is not representable");
    if (error & 8)
        throw overflow_error("Split-Bregman right-hand side is not representable");
    if (error & 16)
        throw overflow_error("Split-Bregman right-hand side is not representable");
    if (error & 32)
        throw overflow_error("Split-Bregman spatial estimate is not finite");
    if (error & 64)
        throw invalid_argument("Split-Bregman kernel must have positive finite mass");
}

inline void check_stoch_error(int& error){
    if (error & 1)
        throw invalid_argument("Stochastic deconvolution kernel must have positive finite mass");
    if (error & 2)
        throw overflow_error("Stochastic deconvolution estimate is not representable");
    if (error & 4)
        throw overflow_error("Stochastic deconvolution prediction is not finite");
}