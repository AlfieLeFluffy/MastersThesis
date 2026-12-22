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
#define ARG_WIENER_K "wiener-k"
#define ARG_TIKHONOV_LAMBDA "tik-lambda"
#define ARG_TIKHONOV_ORDER "tik-order"
#define ARG_RL_ITERATIONS "rl-i"
#define ARG_WAVELET_THRESHOLD "wrl-t"
#define ARG_WAVELET_LEVEL "wrl-l"
#define ARG_SPLIT_BREGMAN_LAMBDA "sb-lambda"
#define ARG_SPLIT_BREGMAN_MU "sb-mu"
#define ARG_SPLIT_BREGMAN_ITERATIONS "sb-i"
#define ARG_STOCHASTIC_REGULARIZATION "stoch-regularization"
#define ARG_STOCHASTIC_LAMBDA "stoch-lambda"
#define ARG_STOCHASTIC_LEARNING_RATE "stoch-step"
#define ARG_STOCHASTIC_ITERATIONS "stoch-i"
#define ARG_STOCHASTIC_BATCH_SIZE "stoch-batch"

#define VM_ACTION "action"
#define VM_VERBOSE "verbose"
#define VM_HELP "help"
#define VM_INPUT_FILENAME "input"
#define VM_OUTPUT_FILENAME "output"
#define VM_KERNEL_FILENAME "kernel"
#define VM_DECONVOLUTION_METHOD "deconvolution"
#define VM_WIENER_K "wiener-k"
#define VM_TIKHONOV_LAMBDA "tik-lambda"
#define VM_TIKHONOV_ORDER "tik-order"
#define VM_RL_ITERATIONS "rl-i"
#define VM_WAVELET_THRESHOLD "wrl-t"
#define VM_WAVELET_LEVEL "wrl-l"
#define VM_SPLIT_BREGMAN_LAMBDA "sb-lambda"
#define VM_SPLIT_BREGMAN_MU "sb-mu"
#define VM_SPLIT_BREGMAN_ITERATIONS "sb-i"
#define VM_STOCHASTIC_REGULARIZATION "stoch-regularization"
#define VM_STOCHASTIC_LAMBDA "stoch-lambda"
#define VM_STOCHASTIC_LEARNING_RATE "stoch-step"
#define VM_STOCHASTIC_ITERATIONS "stoch-i"
#define VM_STOCHASTIC_BATCH_SIZE "stoch-batch"

void validate(boost::any& value,
              const std::vector<std::string>& values,
              ActionType*,
              int);

void validate(boost::any& value,
              const std::vector<std::string>& values,
              DeconvolutionType*,
              int);

void validate(boost::any& value,
              const std::vector<std::string>& values,
              TikhonovRegularizationOrder*,
              int);

void validate(boost::any& value,
              const std::vector<std::string>& values,
              StochasticRegularization*,
              int);

ProgramArgs parse_arguments(int argc, char** argv);

void print_arguments(ProgramArgs args);