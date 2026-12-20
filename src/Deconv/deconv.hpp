/*
    * File:         deconv.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include "common/structs.hpp"

Array2D<float> deconvolve(
    const Array2D<float>& image,
    const Array2D<float>& kernel,
    const ProgramArgs& args
);
