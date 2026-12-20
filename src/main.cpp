/*
    * File:         main.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <iostream>

#include "common/common.hpp"
#include "ArgParser/arg_parser.hpp"
#include "HDFParser/hdf_parser.hpp"
#include "ImgParser/img_parser.hpp"
#include "Conv/conv.hpp"
#define FFTCONVOLVE_THRESHOLD   8192

using namespace std;

int main(int argc, char** argv )
{
    ProgramStats<double> stats;
    ChronoTimer program_timer;

    program_timer.start("program");
    program_timer.start("argument_parsing");

    /*
    Argument parsing
    */

    ProgramArgs args = parse_arguments(argc, argv);

    if (args.output_filename.size() == 0){
        args.output_filename = insert_filename_suffix(args.input_filename, "_out");
    }

    stats.argument_parsing_elapse = program_timer.stop("argument_parsing");
    program_timer.start("image_parsing");

    /*
    Image parsing
    */

    Array2D<int> img;
    const ImageParserError load_result = ImageParserIO::load_image(args.input_filename, &img);
    if (ImageParserUtil::check_image_parser_error(load_result, args.input_filename)) 
        return EXIT_FAILURE;
    img.print("Input image size:\t", args.verbose);
    
    Array2D<float> kernel;
    const HdfParserError kernel_result = HDFParserKernel::load_kernel(args.kernel_filename, &kernel);
    if (HDFParserUtil::checkHDFParserError(kernel_result, args.kernel_filename))
        return EXIT_FAILURE;
    kernel.print("Kernel size:\t\t", args.verbose);

    stats.image_parsing_elapse = program_timer.stop("image_parsing");
    program_timer.start("image_conversion");

    Array2D<float> imgGray = ImageParserUtil::convert_to_grayscale(img);

    stats.image_conversion_elapse = program_timer.stop("image_conversion");
    program_timer.start("action");

    /*
    Action
    */

    Array2D<float> imgOut;
    switch (args.action) {
        case ActionType::pass:
            imgOut = imgGray;
            break;
        case ActionType::conv:
            imgOut = convolve(imgGray, kernel);
            if (kernel.height * kernel.width < FFTCONVOLVE_THRESHOLD){
                imgOut = convolve(imgGray, kernel);
            } 
            else {
                imgOut = dftconvolve(imgGray, kernel);
            }
            break;
        case ActionType::deconv:
            throw NotImplemented("deconv");
            break;
    }

    stats.action_elapse = program_timer.stop("action");
    program_timer.start("output");

    /*
    Output
    */

    const ImageParserError save_result = ImageParserIO::save_image(args.output_filename, imgOut);
    if (ImageParserUtil::check_image_parser_error(save_result, args.output_filename)) 
        return EXIT_FAILURE;

    stats.output_elapse = program_timer.stop("output");
    stats.program_elapse = program_timer.stop("program");

    /*
    Stats
    */

    if (args.verbose) stats.printout();

    return EXIT_SUCCESS;
}