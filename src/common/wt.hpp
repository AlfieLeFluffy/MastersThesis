/*
    * File:         wt.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <functional>
#include <vector>

#include "common/structs.hpp"

using namespace std;

namespace WaveletTransform
{
    enum class WaveletBoundaryMode
    {
        periodic,
        zero
    };

    using MotherWavelet2D = function<double(double, double)>;

    vector<Array2D<float>> cwt(
        const Array2D<float>& input,
        const MotherWavelet2D& mother_wavelet,
        const vector<double>& scales);

    Array2D<float> cwt(
        const Array2D<float>& input,
        const MotherWavelet2D& mother_wavelet,
        double scale);

    struct DWCoefficients
    {
        Array2D<float> approximation;
        Array2D<float> horizontal_detail;
        Array2D<float> vertical_detail;
        Array2D<float> diagonal_detail;
    };

    DWCoefficients dwt(
        const Array2D<float>& input,
        const vector<double>& low_pass,
        const vector<double>& high_pass,
        WaveletBoundaryMode boundary_mode = WaveletBoundaryMode::periodic);

    Array2D<float> idwt(
        const DWCoefficients& coefficients,
        size_t width,
        size_t height,
        const vector<double>& low_pass,
        const vector<double>& high_pass,
        WaveletBoundaryMode boundary_mode = WaveletBoundaryMode::periodic);
}