/*
    * File:         structs.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>


#define STATS_HEADER                    "--------- Program Stats ---------"
#define STATS_FOOTER                    "---------------------------------"
#define STATS_ARGUMENT_PARSING_ELAPSED  "Argument parsing time elapsed:"
#define STATS_IMAGE_PARSING_ELAPSED     "Image parsing time elapsed:"
#define STATS_IMAGE_CONVERSION_ELAPSED  "Image conversion time elapsed:"
#define STATS_ACTION_ELAPSED            "Action time elapsed:"
#define STATS_OUTPUT_ELAPSED            "Output time elapsed:"
#define STATS_PROGRAM_ELAPSED           "Program time elapsed:"
#define STATS_TIME_VALUE                "ms"
#define STATS_OFFSET_TXT                32
#define STATS_OFFSET_NUM                7
#define STATS_OFFSET_TXT_CMD            setw(STATS_OFFSET_TXT) << left
#define STATS_OFFSET_NUM_CMD            setw(STATS_OFFSET_NUM)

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
    richardson_lucy,
    bregman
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
    vector<T> values;

    T* data() noexcept { return values.data(); }
    const T* data() const noexcept { return values.data(); }
    void print(string name, bool verbose) noexcept
    {
        if (verbose)
            cout << name << height << "x" << width << endl;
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

    void printout() noexcept {
        cout << STATS_HEADER << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_ARGUMENT_PARSING_ELAPSED  << STATS_OFFSET_NUM_CMD << argument_parsing_elapse  << STATS_TIME_VALUE << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_IMAGE_PARSING_ELAPSED     << STATS_OFFSET_NUM_CMD << image_parsing_elapse     << STATS_TIME_VALUE << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_IMAGE_CONVERSION_ELAPSED  << STATS_OFFSET_NUM_CMD << image_conversion_elapse  << STATS_TIME_VALUE << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_ACTION_ELAPSED            << STATS_OFFSET_NUM_CMD << action_elapse            << STATS_TIME_VALUE << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_OUTPUT_ELAPSED            << STATS_OFFSET_NUM_CMD << output_elapse            << STATS_TIME_VALUE << endl;
        cout << STATS_OFFSET_TXT_CMD << STATS_PROGRAM_ELAPSED           << STATS_OFFSET_NUM_CMD << program_elapse           << STATS_TIME_VALUE << endl;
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
};