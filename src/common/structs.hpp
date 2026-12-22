/*
    * File:         structs.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#include <iomanip>
#include <cmath>
#include <cstdint>
#include <sstream>


#define STATS_HEADER                    "--------------------Program Stats---------------------"
#define STATS_FOOTER                    "------------------------------------------------------"
#define STATS_ARGUMENT_PARSING_ELAPSED  "Argument parsing time elapsed:"
#define STATS_IMAGE_PARSING_ELAPSED     "Image parsing time elapsed:"
#define STATS_IMAGE_CONVERSION_ELAPSED  "Image conversion time elapsed:"
#define STATS_ACTION_ELAPSED            "Action time elapsed:"
#define STATS_OUTPUT_ELAPSED            "Output time elapsed:"
#define STATS_PROGRAM_ELAPSED           "Program time elapsed:"
#define STATS_TIME_VALUE                "ms"
#define STATS_OFFSET_TXT                32
#define STATS_PRECISION                 3
#define STATS_OFFSET_TXT_CMD            setw(STATS_OFFSET_TXT) << left

#define TILE_SIZE 32

using namespace std;

/*
* Type of application action.
*/
enum class ActionType {
    pass,
    conv,
    deconv
};

/*
* Type of deconvolution method.
*/
enum class DeconvolutionType {
    wiener,
    tikhonov,
    richardson_lucy,
    wavelet_richardson_lucy,
    split_bregman,
    stochastic,
    bregman = split_bregman
};

enum class TikhonovRegularizationOrder {
    identity,
    first_derivative,
    laplacian
};

enum class StochasticRegularization {
    none,
    identity,
    first_derivative,
    laplacian
};

/*
* Type of convolution return size.
*/
enum class ConvolutionType {
    full,
    same,
    valid
};

/*
*   General two dimensional array.
*/
template <typename T>
struct Array2D {
    size_t width = 0;
    size_t height = 0;
    size_t pixel_count = 0;
    vector<T> values;

    T* data() noexcept { return values.data(); }
    const T* data() const noexcept { return values.data(); }

    Array2D(){
        width = 0;
        height = 0;
        pixel_count = 0;
    }

    Array2D(size_t side)
    : width(side), height(side){
        pixel_count = checked_element_count(width, height);
        values.resize(pixel_count);
    }

    Array2D(size_t width, size_t height)
    : width(width), height(height){
        pixel_count = checked_element_count(width, height);
        values.resize(pixel_count);
    }

    Array2D(size_t width, size_t height, T x)
    : width(width), height(height){
        pixel_count = checked_element_count(width, height);
        values.resize(pixel_count);
        values.assign(pixel_count, x);
    }

    static Array2D zeros(size_t width, size_t height)
    {
        return Array2D(width, height, 0.0);
    }

    static Array2D ones(size_t width, size_t height)
    {
        return Array2D(width, height, 1.0);
    }

    static Array2D id(size_t width, size_t height)
    {
        Array2D output = Array2D(width, height);

        #ifdef OPENMP
        #pragma omp parallel for schedule(static)
        #endif
        for (std::ptrdiff_t index = 0; index < min(width, height); ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel + pixel * width] = 1;
        }
        
        return output;
    }

    Array2D operator+(const Array2D& other) const
    {
        validate_same_dimensions(other);
        Array2D output = Array2D::zeros(width, height);

        const auto loop_count = checked_loop_count(values.size());
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] = values[pixel] + other.values[pixel];
        }
        return output;
    }

    Array2D operator-(const Array2D& other) const
    {
        validate_same_dimensions(other);
        Array2D output = Array2D::zeros(width, height);

        const auto loop_count = checked_loop_count(values.size());
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] = values[pixel] - other.values[pixel];
        }
        return output;
    }

    Array2D operator*(const Array2D& other) const
    {
        validate_storage();
        other.validate_storage();
        if (width != other.height)
            throw std::invalid_argument("Array2D matrix multiplication dimensions do not match");

        Array2D output = Array2D::zeros(other.width, height);
        const size_t output_size = checked_element_count(output.width, output.height);

        const auto loop_count = checked_loop_count(output_size);
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t output_index = static_cast<size_t>(index);
            const size_t row = output_index / output.width;
            const size_t column = output_index % output.width;
            T sum{};
            for (size_t inner = 0; inner < width; ++inner) {
                sum += values[row * width + inner] *
                    other.values[inner * other.width + column];
            }
            output.values[output_index] = sum;
        }
        return output;
    }

    template <typename U>
    Array2D<std::common_type_t<T, U>> emul(
        const Array2D<U>& other) const
    {
        validate_storage();
        if (other.values.size() != checked_element_count(other.width, other.height))
            throw std::invalid_argument("Array2D dimensions do not match its data");
        if (width != other.width || height != other.height)
            throw std::invalid_argument("Array2D dimensions must match");

        using Result = std::common_type_t<T, U>;
        Array2D<Result> output = Array2D<Result>::zeros(width, height);
        const auto loop_count = checked_loop_count(values.size());
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] =
                static_cast<Result>(values[pixel]) *
                static_cast<Result>(other.values[pixel]);
        }
        return output;
    }

    void validate_array(const char* name) const
    {
        if (width == 0 || height == 0 || height > std::numeric_limits<size_t>::max() / width || values.size() != width * height) {
            throw std::invalid_argument(std::string(name) + " must have non-zero dimensions and matching data");
        }

        const size_t max_dimension = static_cast<size_t>(std::numeric_limits<ptrdiff_t>::max());
        if (width > max_dimension || height > max_dimension || values.size() > max_dimension) {
            throw std::invalid_argument(std::string(name) + " dimensions are too large");
        }

        /*for (const float value : array.values) {
            if (!std::isfinite(value) || value < 0.0f)
                throw std::invalid_argument(std::string(name) + " values must be finite and non-negative");
        }*/
    }

    template <typename U>
    Array2D operator+(const U& scalar) const
    {
        return scalar_operation(
            scalar,
            [](const auto& value, const auto& operand) {
                return value + operand;
            });
    }

    template <typename U>
    Array2D operator-(const U& scalar) const
    {
        return scalar_operation(
            scalar,
            [](const auto& value, const auto& operand) {
                return value - operand;
            });
    }

    template <typename U>
    Array2D operator*(const U& scalar) const
    {
        return scalar_operation(
            scalar,
            [](const auto& value, const auto& operand) {
                return value * operand;
            });
    }

    template <typename U>
    Array2D operator/(const U& scalar) const
    {
        if (scalar == U{})
            throw std::invalid_argument("Array2D scalar divisor cannot be zero");
        return scalar_operation(
            scalar,
            [](const auto& value, const auto& operand) {
                return value / operand;
            });
    }

    void print(string name, bool verbose) noexcept
    {
        if (verbose)
            cout << name << height << "x" << width << endl;
    }

    T sum() const
    {
        validate_storage();
        const auto loop_count = checked_loop_count(values.size());
        T total{};

        #ifdef OPENMP
        if constexpr (std::is_arithmetic_v<T>) {
            #pragma omp parallel for reduction(+:total) schedule(static) if(loop_count >= 4096)
            for (std::ptrdiff_t index = 0; index < loop_count; ++index)
                total += values[static_cast<size_t>(index)];
        } else {
            for (std::ptrdiff_t index = 0; index < loop_count; ++index)
                total += values[static_cast<size_t>(index)];
        }
        #else
        for (std::ptrdiff_t index = 0; index < loop_count; ++index)
            total += values[static_cast<size_t>(index)];
        #endif

        return total;
    }

    Array2D clamp(float min_value, float max_value) const
    {
        validate_storage();
        Array2D output = Array2D::zeros(width, height);
        const auto loop_count = checked_loop_count(values.size());

        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] = std::clamp(values[pixel], min_value, max_value);
        }
        return output;
    }

    Array2D abs() const
    {
        validate_storage();
        Array2D output = Array2D::zeros(width, height);
        const auto loop_count = checked_loop_count(values.size());

        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] = std::abs(values[pixel]);
        }
        return output;
    }

    Array2D<float> normalize() const
    {
        validate_storage();
        const float array_sum = sum();
        return copy() / (array_sum == 0.0f ? 1.0f : array_sum);
    }

    Array2D transpose() const
    {
        Array2D output = Array2D(height, width);

        const ptrdiff_t tile_size = TILE_SIZE;
        const auto img_rows = static_cast<ptrdiff_t>(height);
        const auto img_cols = static_cast<ptrdiff_t>(width);
        const ptrdiff_t tile_rows = img_rows == 0 ? 0 : (img_rows - 1) / tile_size + 1;
        const ptrdiff_t tile_cols = img_cols == 0 ? 0 : (img_cols - 1) / tile_size + 1;

        #ifdef OPENMP
        #pragma omp parallel for collapse(2) schedule(static)
        #endif
        for (ptrdiff_t tile_y = 0; tile_y < tile_rows; ++tile_y) {
            for (ptrdiff_t tile_x = 0; tile_x < tile_cols; ++tile_x) {
                const ptrdiff_t y_begin = tile_y * tile_size;
                const ptrdiff_t x_begin = tile_x * tile_size;
                const ptrdiff_t y_end =
                    y_begin + std::min(tile_size, img_rows - y_begin);
                const ptrdiff_t x_end =
                    x_begin + std::min(tile_size, img_cols - x_begin);
                for (ptrdiff_t y = y_begin; y < y_end; ++y) {
                    for (ptrdiff_t x = x_begin; x < x_end; ++x) {
                        const size_t output_index =
                            static_cast<size_t>(x) * height +
                            static_cast<size_t>(y);
                        const size_t input_index =
                            static_cast<size_t>(y) * width +
                            static_cast<size_t>(x);
                        output.values[output_index] = values[input_index];
                    }
                }
            }
        }
        return output;
    }

    Array2D copy() const
    {
        validate_storage();
        Array2D output = Array2D::zeros(width, height);
        output.values.assign(values.begin(), values.end());
        return output;
    }

private:
    template <typename U, typename Operation>
    Array2D scalar_operation(const U& scalar, Operation operation) const
    {
        validate_storage();
        using Result = std::common_type_t<T, U>;
        Array2D output = Array2D::zeros(width, height);
        const auto loop_count = checked_loop_count(values.size());
        #ifdef OPENMP
        #pragma omp parallel for schedule(static) if(loop_count >= 4096)
        #endif
        for (std::ptrdiff_t index = 0; index < loop_count; ++index) {
            const size_t pixel = static_cast<size_t>(index);
            output.values[pixel] = static_cast<T>(operation(
                static_cast<Result>(values[pixel]),
                static_cast<Result>(scalar)));
        }
        return output;
    }

    static size_t checked_element_count(size_t width, size_t height)
    {
        if (width != 0 && height > std::numeric_limits<size_t>::max() / width)
            throw std::invalid_argument("Array2D dimensions are too large");
        return width * height;
    }

    static std::ptrdiff_t checked_loop_count(size_t count)
    {
        if (count > static_cast<size_t>(
                std::numeric_limits<std::ptrdiff_t>::max()))
            throw std::invalid_argument("Array2D is too large for parallel operations");
        return static_cast<std::ptrdiff_t>(count);
    }

    void validate_storage() const
    {
        if (values.size() != checked_element_count(width, height))
            throw std::invalid_argument("Array2D dimensions do not match its data");
    }

    void validate_same_dimensions(const Array2D& other) const
    {
        validate_storage();
        other.validate_storage();
        if (width != other.width || height != other.height)
            throw std::invalid_argument("Array2D dimensions must match");
    }
};

/*
*   Structure for storing and exporting program statistics.
*/
template <typename T>
struct ProgramStats{
    T program_elapse = 0.0f;
    T argument_parsing_elapse = 0.0f;
    T image_parsing_elapse = 0.0f;
    T image_conversion_elapse = 0.0f;
    T action_elapse = 0.0f;
    T output_elapse = 0.0f;

    void print() noexcept {
        const array<const char*, 6> labels{
            STATS_ARGUMENT_PARSING_ELAPSED,
            STATS_IMAGE_PARSING_ELAPSED,
            STATS_IMAGE_CONVERSION_ELAPSED,
            STATS_ACTION_ELAPSED,
            STATS_OUTPUT_ELAPSED,
            STATS_PROGRAM_ELAPSED
        };

        const array<T, 6> values{
            argument_parsing_elapse,
            image_parsing_elapse,
            image_conversion_elapse,
            action_elapse,
            output_elapse,
            program_elapse
        };

        array<string, 6> formatted_values;
        size_t integer_width = 0;
        for (size_t index = 0; index < values.size(); ++index) {
            ostringstream formatted;
            formatted << fixed << setprecision(STATS_PRECISION) << values[index];
            formatted_values[index] = formatted.str();
            const size_t decimal = formatted_values[index].find('.');
            const size_t integer_part_width =
                decimal == string::npos ? formatted_values[index].size() : decimal;
            integer_width = max(integer_width, integer_part_width);
        }

        cout << STATS_HEADER << endl;
        for (size_t index = 0; index < values.size(); ++index) {
            const size_t decimal = formatted_values[index].find('.');
            const size_t integer_part_width =
                decimal == string::npos ? formatted_values[index].size() : decimal;
            cout << STATS_OFFSET_TXT_CMD << labels[index]
                 << string(integer_width - integer_part_width, ' ')
                 << formatted_values[index] << " " << STATS_TIME_VALUE << endl;
        }
    }
};

/*
*   Structure for unifying program input arguments. The argument 
*   parsing can be exchanged without influencing the rest of the 
*   program.
*/
struct ProgramArgs{
    bool verbose = false;

    string input_filename;
    string kernel_filename;
    string output_filename;

    ActionType action = ActionType::pass;
    DeconvolutionType decon_type = DeconvolutionType::wiener;

    double wiener_k = 0.01;
    double tikhonov_lambda = 0.01;
    TikhonovRegularizationOrder tikhonov_order =
        TikhonovRegularizationOrder::first_derivative;
    size_t richardson_lucy_iterations = 50;
    double wavelet_threshold = 0.01;
    int wavelet_levels = 3;
    double split_bregman_lambda = 0.01;
    double split_bregman_mu = 1.0;
    size_t split_bregman_iterations = 25;
    StochasticRegularization stochastic_regularization =
        StochasticRegularization::first_derivative;
    double stochastic_lambda = 0.01;
    double stochastic_learning_rate = 0.1;
    size_t stochastic_iterations = 100;
    size_t stochastic_batch_size = 64;

    void validate() const
    {

        if (!isfinite(wiener_k) || wiener_k < 0.0)
            throw std::invalid_argument("--wiener-k must be finite and non-negative");

        if (!isfinite(tikhonov_lambda) || tikhonov_lambda < 0.0)
            throw std::invalid_argument("--tikhonov-lambda must be finite and non-negative");

        const double regularization =
            tikhonov_lambda * tikhonov_lambda;

        if (!std::isfinite(regularization))
            throw std::invalid_argument("--tikhonov-lambda is too large");

        if (richardson_lucy_iterations <= 0)
            throw std::invalid_argument("--rl-iterations must be positive");

        if (static_cast<uint>(richardson_lucy_iterations) > numeric_limits<size_t>::max())
            throw std::invalid_argument("--rl-iterations is too large");

        if (!isfinite(wavelet_threshold) || wavelet_threshold < 0.0)
            throw std::invalid_argument("--wrl-t must be finite and non-negative");

        if (wavelet_levels <= 0)
            throw std::invalid_argument("--wrl-l must be positive");

        if (!isfinite(split_bregman_lambda) || split_bregman_lambda < 0.0)
            throw std::invalid_argument(
                "--sb-lambda must be finite and non-negative");

        if (!isfinite(split_bregman_mu) || split_bregman_mu <= 0.0)
            throw std::invalid_argument(
                "--sb-mu must be finite and positive");

        if (!isfinite(split_bregman_lambda / split_bregman_mu))
            throw std::invalid_argument(
                "--sb-lambda divided by --sb-mu must be finite");

        if (split_bregman_iterations == 0)
            throw std::invalid_argument(
                "--sb-iterations must be positive");

        if (!isfinite(stochastic_lambda) || stochastic_lambda < 0.0)
            throw std::invalid_argument(
                "--stoch-lambda must be finite and non-negative");

        if (!isfinite(stochastic_learning_rate) ||
            stochastic_learning_rate <= 0.0)
            throw std::invalid_argument(
                "--stoch-step must be finite and positive");

        if (stochastic_iterations == 0)
            throw std::invalid_argument("--stoch-i must be positive");

        if (stochastic_batch_size == 0)
            throw std::invalid_argument("--stoch-batch must be positive");

    }
};