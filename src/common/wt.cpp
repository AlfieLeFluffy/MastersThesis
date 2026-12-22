/*
    * File:         wt.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include "common/wt.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <stdexcept>
#include <utility>

#include "common/dft.hpp"

namespace WaveletTransformInternal
{
    double periodic_offset(size_t coordinate, size_t extent)
    {
        const size_t positive_limit = (extent - 1) / 2;
        if (coordinate <= positive_limit)
            return static_cast<double>(coordinate);

        return static_cast<double>(static_cast<std::ptrdiff_t>(coordinate) - static_cast<std::ptrdiff_t>(extent));
    }

    Array2D<float> transform_at_scale(
        const Array2D<ComplexFloat>& input_spectrum,
        const WaveletTransform::MotherWavelet2D& mother_wavelet,
        double scale)
    {
        const size_t width = input_spectrum.width;
        const size_t height = input_spectrum.height;
        Array2D<float> sampled_wavelet = Array2D<float>::zeros(width, height);

        for (size_t y = 0; y < height; ++y) {
            const double offset_y = periodic_offset(y, height) / scale;
            for (size_t x = 0; x < width; ++x) {
                const double offset_x = periodic_offset(x, width) / scale;
                const double value =
                    mother_wavelet(offset_x, offset_y) / scale;
                if (!std::isfinite(value) ||
                    std::abs(value) > std::numeric_limits<float>::max()) {
                    throw std::invalid_argument(
                        "mother wavelet must produce finite, representable values");
                }
                sampled_wavelet.values[y * width + x] =
                    static_cast<float>(value);
            }
        }

        const auto wavelet_spectrum = dft(sampled_wavelet);
        Array2D<ComplexFloat> conjugated_wavelet_spectrum = Array2D<ComplexFloat>::zeros(width, height);
        const auto spectrum_size = static_cast<std::ptrdiff_t>(wavelet_spectrum.pixel_count);
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(spectrum_size >= 4096)
        #endif
        for (std::ptrdiff_t offset = 0; offset < spectrum_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            conjugated_wavelet_spectrum.values[index] =
                std::conj(wavelet_spectrum.values[index]);
        }

        const auto coefficient_spectrum = input_spectrum.emul(conjugated_wavelet_spectrum);
        const auto spatial_coefficients = idft(coefficient_spectrum);
        Array2D<float> output = Array2D<float>::zeros(width, height);
        const auto output_size = static_cast<std::ptrdiff_t>(output.pixel_count);
        int coefficient_error = 0;
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) reduction(|:coefficient_error) if(output_size >= 4096)
        #endif
        for (std::ptrdiff_t offset = 0; offset < output_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const float coefficient = spatial_coefficients.values[index].real();
            if (!std::isfinite(coefficient)) {
                coefficient_error |= 1;
                continue;
            }
            output.values[index] = coefficient;
        }
        if (coefficient_error)
            throw std::overflow_error(
                "wavelet transform produced a non-finite coefficient");
        return output;
    }

    bool is_valid_coefficient(double value)
    {
        return std::isfinite(value) &&
            std::abs(value) <= std::numeric_limits<float>::max();
    }

    size_t periodic_add(size_t base, size_t offset, size_t extent)
    {
        const size_t reduced_offset = offset % extent;
        return base >= extent - reduced_offset
            ? base - (extent - reduced_offset)
            : base + reduced_offset;
    }

    void accumulate_subband(
        const Array2D<float>& subband,
        const std::vector<double>& vertical_filter,
        const std::vector<double>& horizontal_filter,
        size_t padded_width,
        size_t padded_height,
        WaveletTransform::WaveletBoundaryMode boundary_mode,
        Array2D<double>& reconstructed)
    {
        const auto row_count = static_cast<std::ptrdiff_t>(subband.height);
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(subband.values.size() >= 4096)
        #endif
        for (std::ptrdiff_t row = 0; row < row_count; ++row) {
            const size_t y = static_cast<size_t>(row);
            const size_t base_y = 2 * y;
            for (size_t x = 0; x < subband.width; ++x) {
                const size_t base_x = 2 * x;
                const double coefficient = subband.values[y * subband.width + x];
                for (size_t tap_y = 0; tap_y < vertical_filter.size(); ++tap_y) {
                    size_t output_y = 0;
                    if (boundary_mode ==WaveletTransform::WaveletBoundaryMode::periodic) 
                    {
                        output_y = periodic_add(base_y, tap_y, padded_height);
                    } 
                    else {
                        if (tap_y >= padded_height - base_y)
                            continue;
                        output_y = base_y + tap_y;
                    }

                    for (size_t tap_x = 0;
                         tap_x < horizontal_filter.size();
                         ++tap_x) {
                        size_t output_x = 0;
                        if (boundary_mode ==WaveletTransform::WaveletBoundaryMode::periodic) 
                        {
                            output_x = periodic_add(base_x, tap_x, padded_width);
                        } 
                        else {
                            if (tap_x >= padded_width - base_x)
                                continue;
                            output_x = base_x + tap_x;
                        }
                        
                        #ifdef OPENMP
                        #pragma omp atomic update
                        #endif
                        reconstructed.values[output_y * padded_width + output_x] +=
                            coefficient * vertical_filter[tap_y] *
                            horizontal_filter[tap_x];
                    }
                }
            }
        }
    }
}

namespace WaveletTransform
{
    using namespace WaveletTransformInternal;

    std::vector<Array2D<float>> cwt(
        const Array2D<float>& input,
        const MotherWavelet2D& mother_wavelet,
        const std::vector<double>& scales)
    {
        if (!mother_wavelet)
            throw std::invalid_argument("mother wavelet function must not be empty");
        if (std::any_of(input.values.begin(), input.values.end(),
                        [](float value) { return !std::isfinite(value); })) {
            throw std::invalid_argument("wavelet input values must be finite");
        }
        for (const double scale : scales) {
            if (!std::isfinite(scale) || scale <= 0.0)
                throw std::invalid_argument(
                    "wavelet scales must be finite and positive");
        }

        const auto input_spectrum = dft(input);
        std::vector<Array2D<float>> coefficients;
        coefficients.reserve(scales.size());
        for (const double scale : scales) {
            coefficients.push_back(
                transform_at_scale(input_spectrum, mother_wavelet, scale));
        }
        return coefficients;
    }

    Array2D<float> cwt(
        const Array2D<float>& input,
        const MotherWavelet2D& mother_wavelet,
        double scale)
    {
        auto coefficients = cwt(
            input, mother_wavelet, std::vector<double>{scale});
        return std::move(coefficients.front());
    }

    void check_dwt_input(
        Array2D<float>& input,
        const std::vector<double>& low_pass,
        const std::vector<double>& high_pass)
    {
        if (input.width == 0 
            || input.height == 0 
            || input.height > std::numeric_limits<size_t>::max() / input.width 
            || input.values.size() != input.width * input.height) 
        {
            throw std::invalid_argument("DWT input must have non-zero dimensions and matching data");
        }
        
        if (low_pass.empty() || low_pass.size() != high_pass.size()) 
        {
            throw std::invalid_argument("DWT low-pass and high-pass filters must have equal, non-zero lengths");
        }

        if (std::any_of(input.values.begin(), input.values.end(),[](float value) { return !std::isfinite(value); })) 
        {
            throw std::invalid_argument("DWT input values must be finite");
        }

        const auto valid_filter = [](double value) {
            return std::isfinite(value);
        };

        if (!std::all_of(low_pass.begin(), low_pass.end(), valid_filter) 
            || !std::all_of(high_pass.begin(), high_pass.end(), valid_filter)) 
        {
            throw std::invalid_argument("DWT filter taps must be finite");
        }

        const size_t output_width = input.width / 2 + input.width % 2;
        const size_t output_height = input.height / 2 + input.height % 2;
        if (output_width > std::numeric_limits<size_t>::max() / 2 
            || output_height > std::numeric_limits<size_t>::max() / 2) 
        {
            throw std::invalid_argument("DWT dimensions are too large");
        }
    }

    DWCoefficients dwt(
        const Array2D<float>& input,
        const std::vector<double>& low_pass,
        const std::vector<double>& high_pass,
        WaveletBoundaryMode boundary_mode)
    {
        check_dwt_input(const_cast<Array2D<float>&>(input), low_pass, high_pass);
        
        const size_t output_width = input.width / 2 + input.width % 2;
        const size_t output_height = input.height / 2 + input.height % 2;
        const size_t padded_width = output_width * 2;
        const size_t padded_height = output_height * 2;

        Array2D<double> horizontal_low(output_width, padded_height, 0.0);
        Array2D<double> horizontal_high(output_width, padded_height, 0.0);
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(horizontal_low.values.size() >= 4096)
        #endif
        for (size_t y = 0; y < padded_height; ++y) {
            if (boundary_mode == WaveletBoundaryMode::zero && y >= input.height)
                continue;
            
            const size_t input_y = boundary_mode == WaveletBoundaryMode::periodic
                ? y % input.height
                : y;
            
            for (size_t x = 0; x < output_width; ++x) {
                double low_sum = 0.0;
                double high_sum = 0.0;
                for (size_t tap = 0; tap < low_pass.size(); ++tap) {
                    double value = 0.0;
                    if (boundary_mode == WaveletBoundaryMode::periodic) {
                        const size_t padded_x = periodic_add(2 * x, tap, padded_width);
                        value = input.values[input_y * input.width + padded_x % input.width];
                    } 
                    else {
                        const size_t base_x = 2 * x;
                        if (tap < padded_width - base_x) {
                            const size_t input_x = base_x + tap;
                            if (input_x < input.width)
                                value = input.values[input_y * input.width + input_x];
                        }
                    }
                    low_sum += value * low_pass[tap];
                    high_sum += value * high_pass[tap];
                }
                horizontal_low.values[y * output_width + x] = low_sum;
                horizontal_high.values[y * output_width + x] = high_sum;
            }
        }

        DWCoefficients coefficients{
            Array2D<float>::zeros(output_width, output_height),
            Array2D<float>::zeros(output_width, output_height),
            Array2D<float>::zeros(output_width, output_height),
            Array2D<float>::zeros(output_width, output_height)
        };
        int coefficient_error = 0;
        #ifdef OPENMP
        #pragma omp parallel for collapse(2) schedule(static) reduction(|:coefficient_error) if(coefficients.approximation.values.size() >= 4096)
        #endif
        for (size_t y = 0; y < output_height; ++y) {
            for (size_t x = 0; x < output_width; ++x) {
                double approximation = 0.0;
                double horizontal_detail = 0.0;
                double vertical_detail = 0.0;
                double diagonal_detail = 0.0;
                for (size_t tap = 0; tap < low_pass.size(); ++tap) {
                    size_t source_y = 0;
                    if (boundary_mode == WaveletBoundaryMode::periodic) {
                        source_y = periodic_add(2 * y, tap, padded_height);
                    } 
                    else {
                        const size_t base_y = 2 * y;
                        if (tap >= padded_height - base_y)
                            continue;
                        source_y = base_y + tap;
                    }
                    const size_t index = source_y * output_width + x;
                    approximation += horizontal_low.values[index] * low_pass[tap];
                    horizontal_detail += horizontal_high.values[index] * low_pass[tap];
                    vertical_detail += horizontal_low.values[index] * high_pass[tap];
                    diagonal_detail += horizontal_high.values[index] * high_pass[tap];
                }
                const size_t index = y * output_width + x;
                if (!is_valid_coefficient(approximation) ||
                    !is_valid_coefficient(horizontal_detail) ||
                    !is_valid_coefficient(vertical_detail) ||
                    !is_valid_coefficient(diagonal_detail)) {
                    coefficient_error |= 1;
                    continue;
                }
                coefficients.approximation.values[index] =
                    static_cast<float>(approximation);
                coefficients.horizontal_detail.values[index] =
                    static_cast<float>(horizontal_detail);
                coefficients.vertical_detail.values[index] =
                    static_cast<float>(vertical_detail);
                coefficients.diagonal_detail.values[index] =
                    static_cast<float>(diagonal_detail);
            }
        }
        if (coefficient_error)
            throw std::overflow_error(
                "discrete wavelet transform produced an invalid coefficient");
        return coefficients;
    }

    void check_idwt_input(
        const DWCoefficients& coefficients,
        size_t width,
        size_t height,
        const std::vector<double>& synthesis_low_pass,
        const std::vector<double>& synthesis_high_pass)
    {
        if (width == 0 
            || height == 0 
            || height > std::numeric_limits<size_t>::max() / width) 
        {
            throw std::invalid_argument("inverse DWT dimensions must be non-zero and representable");
        }

        if (synthesis_low_pass.empty() || synthesis_high_pass.empty()) 
        {
            throw std::invalid_argument("inverse DWT synthesis filters must not be empty");
        }

        const auto valid_filter = [](double value) {
            return std::isfinite(value);
        };

        if (!std::all_of(synthesis_low_pass.begin(), synthesis_low_pass.end(),valid_filter) 
            || !std::all_of(synthesis_high_pass.begin(), synthesis_high_pass.end(), valid_filter)) 
        {
            throw std::invalid_argument("inverse DWT synthesis filter taps must be finite");
        }

        const size_t coefficient_width = width / 2 + width % 2;
        const size_t coefficient_height = height / 2 + height % 2;
        const auto validate_subband = [coefficient_width, coefficient_height](const Array2D<float>& subband) 
        {
            return subband.width == coefficient_width &&
                subband.height == coefficient_height &&
                subband.values.size() == coefficient_width * coefficient_height;
        };

        if (!validate_subband(coefficients.approximation) 
            || !validate_subband(coefficients.horizontal_detail) 
            || !validate_subband(coefficients.vertical_detail) 
            || !validate_subband(coefficients.diagonal_detail)) 
        {
            throw std::invalid_argument(
                "inverse DWT subband dimensions do not match the output dimensions");
        }

        for (const Array2D<float>* subband : {
            &coefficients.approximation,
            &coefficients.horizontal_detail,
            &coefficients.vertical_detail,
            &coefficients.diagonal_detail}) 
        {
            if (std::any_of(subband->values.begin(), subband->values.end(),[](float value) { return !std::isfinite(value); })) 
            {
                throw std::invalid_argument("inverse DWT subband values must be finite");
            }
        }

        if (coefficient_width > std::numeric_limits<size_t>::max() / 2 ||
            coefficient_height > std::numeric_limits<size_t>::max() / 2) 
        {
            throw std::invalid_argument("inverse DWT dimensions are too large");
        }

        const size_t padded_width = coefficient_width * 2;
        const size_t padded_height = coefficient_height * 2;
        if (padded_height > std::numeric_limits<size_t>::max() / padded_width) 
        {
            throw std::invalid_argument("inverse DWT dimensions are too large");
        }
    }

    Array2D<float> idwt(
        const DWCoefficients& coefficients,
        size_t width,
        size_t height,
        const std::vector<double>& low_pass,
        const std::vector<double>& high_pass,
        WaveletBoundaryMode boundary_mode)
    {
        check_idwt_input(
            coefficients, 
            width, 
            height, 
            low_pass, 
            high_pass);
        
        const size_t coefficient_width = width / 2 + width % 2;
        const size_t coefficient_height = height / 2 + height % 2;
        const size_t padded_width = coefficient_width * 2;
        const size_t padded_height = coefficient_height * 2;

        Array2D<double> reconstructed(padded_width, padded_height, 0.0);
        accumulate_subband(
            coefficients.approximation,
            low_pass,
            low_pass,
            padded_width,
            padded_height,
            boundary_mode,
            reconstructed);
        accumulate_subband(
            coefficients.horizontal_detail,
            low_pass,
            high_pass,
            padded_width,
            padded_height,
            boundary_mode,
            reconstructed);
        accumulate_subband(
            coefficients.vertical_detail,
            high_pass,
            low_pass,
            padded_width,
            padded_height,
            boundary_mode,
            reconstructed);
        accumulate_subband(
            coefficients.diagonal_detail,
            high_pass,
            high_pass,
            padded_width,
            padded_height,
            boundary_mode,
            reconstructed);

        Array2D<float> output = Array2D<float>::zeros(width, height);
        const auto output_size = static_cast<std::ptrdiff_t>(output.values.size());
        int coefficient_error = 0;

        #ifdef OPENMP
        #pragma omp parallel for schedule(static) reduction(|:coefficient_error) if(output_size >= 4096)
        #endif
        for (std::ptrdiff_t offset = 0; offset < output_size; ++offset) {
            const size_t index = static_cast<size_t>(offset);
            const size_t y = index / width;
            const size_t x = index % width;
            const double value =
                reconstructed.values[y * padded_width + x];
            if (!is_valid_coefficient(value)) {
                coefficient_error |= 1;
                continue;
            }
            output.values[index] = static_cast<float>(value);
        }
        
        if (coefficient_error)
            throw std::overflow_error(
                "discrete wavelet transform produced an invalid coefficient");
        return output;
    }
}