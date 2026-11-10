/*
    * File:         arg_parser.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <iostream>
#include <algorithm>
#include <cctype>
#include <string>
#include <boost/program_options.hpp>

#include "arg_parser.hpp"
#include "common/structs.hpp"

using namespace std;
namespace po = boost::program_options;

/*
*   Validation function automatically picked up by Boost Program Options.
*/
void validate(boost::any& value,
              const std::vector<std::string>& values,
              ActionType*,
              int)
{
    po::validators::check_first_occurrence(value);
    string type = po::validators::get_single_string(values);
    transform(type.begin(), type.end(), type.begin(),
              [](unsigned char character) {
                  return static_cast<char>(tolower(character));
              });

    if (type == "pass") {
        value = ActionType::pass;
    } else if (type == "conv" || type == "convolution") {
        value = ActionType::conv;
    } else if (type == "deconv" || type == "deconvolution") {
        value = ActionType::deconv;
    } else {
        throw po::invalid_option_value(type);
    }
}

/*
*   Validation function automatically picked up by Boost Program Options.
*/
void validate(boost::any& value,
              const std::vector<std::string>& values,
              DeconvolutionType*,
              int)
{
    po::validators::check_first_occurrence(value);
    string type = po::validators::get_single_string(values);
    transform(type.begin(), type.end(), type.begin(),
              [](unsigned char character) {
                  return static_cast<char>(tolower(character));
              });

    if (type == "wiener") {
        value = DeconvolutionType::wiener;
    } else if (type == "richardson-lucy" || type == "richardson_lucy" || type == "rl") {
        value = DeconvolutionType::richardson_lucy;
    } else if (type == "bregman") {
        value = DeconvolutionType::bregman;
    } else {
        throw po::invalid_option_value(type);
    }
}

/*
*   Parses program arguments through the Boost library Program Options.
*
*   @param argc The number of arguments.
*   @param argc Point to the arguments.
*
*   @return A ProgramArgs structure containg parsed arguments.
*
*/
ProgramArgs parse_arguments(int argc, char** argv)
{
    // Declare the supported options.
    po::options_description desc("Allowed options");
    desc.add_options()
        (ARG_HELP, "produce help message")
        (ARG_VERBOSE, "verbose state")
        (ARG_INPUT_FILENAME, po::value<string>(), "input file")
        (ARG_OUTPUT_FILENAME, po::value<string>(), "output file")
        (ARG_KERNEL_FILENAME, po::value<string>(), "HDF5 PSF/kernel file")
        (ARG_DECONVOLUTION_METHOD,
            po::value<DeconvolutionType>()->default_value(DeconvolutionType::wiener, "wiener"),
            "deconvolution method: "
            "wiener, richardson-lucy, or bregman"
        )
        (ARG_ACTION,
            po::value<ActionType>()->default_value( ActionType::deconv,"deconv"), 
            "action type (also possitional): "
            "pass, conv, deconv"
        )
    ;

    po::positional_options_description positional;
    positional.add(VM_ACTION, 1);

    po::variables_map vm;
    try {
        po::store(po::command_line_parser(argc, argv)
                      .options(desc)
                      .positional(positional)
                      .run(),
                  vm);
        po::notify(vm);
    } catch (const po::error& error) {
        cerr << "ERROR: " << error.what() << '\n';
        exit(EXIT_FAILURE);
    }

    ProgramArgs args;

    args.verbose = vm.count(VM_VERBOSE) ? true : false;


    if (vm.count(VM_HELP)) {
        cout << desc << "\n";
        exit(1);
    }

    if (!(vm.count(VM_INPUT_FILENAME))){
        cerr << "ERROR: An input file '--input' is required." << endl;
        exit(1);
    }

    if (!(vm.count(VM_KERNEL_FILENAME))){
        cerr << "ERROR: An input file '--kernel' is required." << endl;
        exit(1);
    }

    args.input_filename = vm[VM_INPUT_FILENAME].as<string>();
    args.kernel_filename = vm[VM_KERNEL_FILENAME].as<string>();
    args.action = vm[VM_ACTION].as<ActionType>();
    args.decon_type = vm[VM_DECONVOLUTION_METHOD].as<DeconvolutionType>();
    if (vm.count(VM_OUTPUT_FILENAME))
        args.output_filename = vm[VM_OUTPUT_FILENAME].as<string>();

    if (args.verbose) {
        print_arguments(args);
    }

    return args;
}

/*
*   Prints out program arguments during verbose run.
*
*   @param ProgramArgs A structure containing program arguments.
*
*/
void print_arguments(ProgramArgs args){
    cout << "--------------DeconKit-Start--------------" << endl;
    cout << "Action:\t\t\t";
    switch (args.action) {
        case ActionType::pass:
            cout << "pass";
            break;
        case ActionType::conv:
            cout << "conv";
            break;
        case ActionType::deconv:
            cout << "deconv";
            break;
    }
    cout << '\n';
    
    if (args.action == ActionType::deconv){
        cout << "Deconvolution method:\t";
        switch (args.decon_type) {
            case DeconvolutionType::wiener:
                cout << "Wiener";
                break;
            case DeconvolutionType::richardson_lucy:
                cout << "Richardson-Lucy";
                break;
            case DeconvolutionType::bregman:
                cout << "Bregman";
                break;
        }
        cout << '\n';
    }

    cout << "--------------------" << endl;
    cout << "Input file:\t\t" << args.input_filename << "\n";
    cout << "Kernel file:\t" << args.kernel_filename << "\n";
    if (!args.output_filename.empty())
        cout << "Output file:\t" << args.output_filename << "\n";

    cout << "--------------------" << endl;
}