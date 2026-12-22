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
    if (error & 2)
        throw std::domain_error("Richardson-Lucy kernel cannot explain a positive image pixel");
    if (error & 4)
        throw std::overflow_error("Richardson-Lucy ratio exceeds the supported range");
    if (error & 8)
        throw std::overflow_error("Richardson-Lucy sensitivity is not finite");
    if (error & 16)
        throw std::overflow_error("Richardson-Lucy back-projection is not finite");
}

