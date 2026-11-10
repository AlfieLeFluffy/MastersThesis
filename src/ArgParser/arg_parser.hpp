/*
    * File:         arg_parser.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <boost/program_options.hpp>

#include <string>
#include <vector>

#include "common/structs.hpp"

#define ARG_ACTION "action,a"
#define ARG_VERBOSE "verbose,v"
#define ARG_HELP "help,h"
#define ARG_INPUT_FILENAME "input,i"
#define ARG_OUTPUT_FILENAME "output,o"
#define ARG_KERNEL_FILENAME "kernel,k"
#define ARG_DECONVOLUTION_METHOD "deconvolution,d"

#define VM_ACTION "action"
#define VM_VERBOSE "verbose"
#define VM_HELP "help"
#define VM_INPUT_FILENAME "input"
#define VM_OUTPUT_FILENAME "output"
#define VM_KERNEL_FILENAME "kernel"
#define VM_DECONVOLUTION_METHOD "deconvolution"

void validate(boost::any& value,
              const std::vector<std::string>& values,
              ActionType*,
              int);

void validate(boost::any& value,
              const std::vector<std::string>& values,
              DeconvolutionType*,
              int);

ProgramArgs parse_arguments(int argc, char** argv);

void print_arguments(ProgramArgs args);