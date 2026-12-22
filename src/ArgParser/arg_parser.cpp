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
#include <cstdint>
#include <limits>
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
    } else if (type == "tikhonov") {
        value = DeconvolutionType::tikhonov;
    } else if (type == "richardson-lucy" || type == "richardson_lucy" || type == "rl") {
        value = DeconvolutionType::richardson_lucy;
    } else if (type == "wavelet-richardson-lucy" ||
               type == "wavelet_richardson_lucy" || type == "wavelet-rl" ||
               type == "wrl") {
        value = DeconvolutionType::wavelet_richardson_lucy;
    } else if (type == "split-bregman" || type == "split_bregman" || type == "bregman") {
        value = DeconvolutionType::split_bregman;
    } else if (type == "stochastic") {
        value = DeconvolutionType::stochastic;
    } else {
        throw po::invalid_option_value(type);
    }
}

void validate(boost::any& value,
              const std::vector<std::string>& values,
              TikhonovRegularizationOrder*,
              int)
{
    po::validators::check_first_occurrence(value);
    string order = po::validators::get_single_string(values);
    transform(order.begin(), order.end(), order.begin(),
              [](unsigned char character) {
                  return static_cast<char>(tolower(character));
              });

    if (order == "identity") {
        value = TikhonovRegularizationOrder::identity;
    } else if (order == "first-derivative" || order == "first_derivative") {
        value = TikhonovRegularizationOrder::first_derivative;
    } else if (order == "laplacian" || order == "second-derivative" ||
               order == "second-derivative-laplacian") {
        value = TikhonovRegularizationOrder::laplacian;
    } else {
        throw po::invalid_option_value(order);
    }
}

void validate(boost::any& value,
              const std::vector<std::string>& values,
              StochasticRegularization*,
              int)
{
    po::validators::check_first_occurrence(value);
    string order = po::validators::get_single_string(values);
    transform(order.begin(), order.end(), order.begin(),
              [](unsigned char character) {
                  return static_cast<char>(tolower(character));
              });

    if (order == "none") {
        value = StochasticRegularization::none;
    } else if (order == "identity") {
        value = StochasticRegularization::identity;
    } else if (order == "first-derivative" || order == "first_derivative") {
        value = StochasticRegularization::first_derivative;
    } else if (order == "laplacian") {
        value = StochasticRegularization::laplacian;
    } else {
        throw po::invalid_option_value(order);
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
    po::options_description general_options("General options");
    general_options.add_options()
        (ARG_HELP, "produce help message")
        (ARG_VERBOSE, "verbose state")
        (ARG_INPUT_FILENAME, po::value<string>(), "input file")
        (ARG_OUTPUT_FILENAME, po::value<string>(), "output file")
        (ARG_KERNEL_FILENAME, po::value<string>(), "HDF5 PSF/kernel file")
        (ARG_ACTION,
            po::value<ActionType>()->default_value( ActionType::deconv,"deconv"), 
            "action type (also possitional): "
            "pass, conv, deconv"
        )
    ;

    po::options_description deconvolution_method_options("Deconvolution method");
    deconvolution_method_options.add_options()
        (ARG_DECONVOLUTION_METHOD,
            po::value<DeconvolutionType>()->default_value(DeconvolutionType::wiener, "wiener"),
            "deconvolution method: "
            "wiener, tikhonov, richardson-lucy, wavelet-richardson-lucy, "
            "split-bregman, or stochastic"
        )
    ;

    po::options_description wiener_options("Wiener parameters");
    wiener_options.add_options()
        (ARG_WIENER_K,
            po::value<double>()->default_value(0.1),
            "noise-to-signal power ratio K (must be non-negative)"
        )
    ;

    po::options_description tikhonov_options("Tikhonov parameters");
    tikhonov_options.add_options()
        (ARG_TIKHONOV_LAMBDA,
            po::value<double>()->default_value(0.1),
            "regularization parameter lambda (must be non-negative)"
        )
        (ARG_TIKHONOV_ORDER,
            po::value<TikhonovRegularizationOrder>()->default_value(
                TikhonovRegularizationOrder::first_derivative, "first-derivative"),
            "regularization order: identity, first-derivative, or laplacian"
        )
    ;

    po::options_description richardson_lucy_options("Richardson-Lucy parameters");
    richardson_lucy_options.add_options()
        (ARG_RL_ITERATIONS,
            po::value<long long>()->default_value(5),
            "iteration count (must be positive)"
        )
    ;

    po::options_description wavelet_options("Wavelet Richardson-Lucy parameters");
    wavelet_options.add_options()
        (ARG_WAVELET_THRESHOLD,
            po::value<double>()->default_value(0.01),
            "base soft-threshold for horizontal/vertical coefficients; "
            "diagonal threshold is scaled by sqrt(2)"
        )
        (ARG_WAVELET_LEVEL,
            po::value<int>()->default_value(3),
            "number of wavelet levels (must be positive)"
        )
    ;

    po::options_description split_bregman_options(
        "Split-Bregman parameters");
    split_bregman_options.add_options()
        (ARG_SPLIT_BREGMAN_LAMBDA,
            po::value<double>()->default_value(0.01),
            "isotropic TV regularization weight (must be non-negative)"
        )
        (ARG_SPLIT_BREGMAN_MU,
            po::value<double>()->default_value(1.0),
            "Bregman penalty parameter (must be positive)"
        )
        (ARG_SPLIT_BREGMAN_ITERATIONS,
            po::value<long long>()->default_value(25),
            "Split-Bregman iteration count (must be positive)"
        )
    ;

    po::options_description stochastic_options("Stochastic parameters");
    stochastic_options.add_options()
        (ARG_STOCHASTIC_REGULARIZATION,
            po::value<StochasticRegularization>()->default_value(
                StochasticRegularization::first_derivative,
                "first-derivative"),
            "regularizer: none, identity, first-derivative, or laplacian"
        )
        (ARG_STOCHASTIC_LAMBDA,
            po::value<double>()->default_value(0.01),
            "regularization weight (must be non-negative)"
        )
        (ARG_STOCHASTIC_LEARNING_RATE,
            po::value<double>()->default_value(0.1),
            "SGD learning rate (must be positive)"
        )
        (ARG_STOCHASTIC_ITERATIONS,
            po::value<long long>()->default_value(100),
            "SGD iteration count (must be positive)"
        )
        (ARG_STOCHASTIC_BATCH_SIZE,
            po::value<long long>()->default_value(64),
            "number of randomly sampled pixels per iteration (must be positive)"
        )
    ;

    desc.add(general_options)
        .add(deconvolution_method_options)
        .add(wiener_options)
        .add(tikhonov_options)
        .add(richardson_lucy_options)
        .add(wavelet_options)
        .add(split_bregman_options)
        .add(stochastic_options);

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
        std::cout << desc << "\n";
        exit(1);
    }

    if (!(vm.count(VM_INPUT_FILENAME)))
        throw std::invalid_argument("--input is required.");

    if (!(vm.count(VM_KERNEL_FILENAME)))
        throw std::invalid_argument("--kernel is required.");

    args.input_filename = vm[VM_INPUT_FILENAME].as<string>();
    args.kernel_filename = vm[VM_KERNEL_FILENAME].as<string>();
    args.action = vm[VM_ACTION].as<ActionType>();
    args.decon_type = vm[VM_DECONVOLUTION_METHOD].as<DeconvolutionType>();
    args.wiener_k = vm[VM_WIENER_K].as<double>();
    args.tikhonov_lambda = vm[VM_TIKHONOV_LAMBDA].as<double>();
    args.tikhonov_order = vm[VM_TIKHONOV_ORDER].as<TikhonovRegularizationOrder>();
    const long long rl_iterations = vm[VM_RL_ITERATIONS].as<long long>();
    if (rl_iterations <= 0)
        throw std::invalid_argument("--rl-iterations must be positive");
    if (static_cast<uintmax_t>(rl_iterations) > numeric_limits<size_t>::max())
        throw std::invalid_argument("--rl-iterations is too large");
    args.richardson_lucy_iterations = static_cast<size_t>(rl_iterations);
    args.wavelet_threshold = vm[VM_WAVELET_THRESHOLD].as<double>();
    args.wavelet_levels = vm[VM_WAVELET_LEVEL].as<int>();
    args.split_bregman_lambda =
        vm[VM_SPLIT_BREGMAN_LAMBDA].as<double>();
    args.split_bregman_mu = vm[VM_SPLIT_BREGMAN_MU].as<double>();
    const long long split_bregman_iterations =
        vm[VM_SPLIT_BREGMAN_ITERATIONS].as<long long>();
    if (split_bregman_iterations <= 0)
        throw std::invalid_argument("--sb-iterations must be positive");
    if (static_cast<uintmax_t>(split_bregman_iterations) >
        numeric_limits<size_t>::max()) {
        throw std::invalid_argument("--sb-iterations is too large");
    }
    args.split_bregman_iterations =
        static_cast<size_t>(split_bregman_iterations);
    args.stochastic_regularization =
        vm[VM_STOCHASTIC_REGULARIZATION].as<StochasticRegularization>();
    args.stochastic_lambda = vm[VM_STOCHASTIC_LAMBDA].as<double>();
    args.stochastic_learning_rate =
        vm[VM_STOCHASTIC_LEARNING_RATE].as<double>();
    const long long stochastic_iterations =
        vm[VM_STOCHASTIC_ITERATIONS].as<long long>();
    if (stochastic_iterations <= 0)
        throw std::invalid_argument("--stoch-i must be positive");
    if (static_cast<uintmax_t>(stochastic_iterations) >
        numeric_limits<size_t>::max()) {
        throw std::invalid_argument("--stoch-i is too large");
    }
    args.stochastic_iterations =
        static_cast<size_t>(stochastic_iterations);
    const long long stochastic_batch_size =
        vm[VM_STOCHASTIC_BATCH_SIZE].as<long long>();
    if (stochastic_batch_size <= 0)
        throw std::invalid_argument("--stoch-batch must be positive");
    if (static_cast<uintmax_t>(stochastic_batch_size) >
        numeric_limits<size_t>::max()) {
        throw std::invalid_argument("--stoch-batch is too large");
    }
    args.stochastic_batch_size = static_cast<size_t>(stochastic_batch_size);

    if (vm.count(VM_OUTPUT_FILENAME))
        args.output_filename = vm[VM_OUTPUT_FILENAME].as<string>();

    args.validate();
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
    std::cout << "--------------------DeconKit--------------------------" << endl;
    std::cout << "Action:\t\t\t\t";
    switch (args.action) {
        case ActionType::pass:
            std::cout << "pass";
            break;
        case ActionType::conv:
            std::cout << "conv";
            break;
        case ActionType::deconv:
            std::cout << "deconv";
            break;
    }
    std::cout << '\n';
    
    if (args.action == ActionType::deconv){
        std::cout << "Deconvolution method:\t\t";
        switch (args.decon_type) {
            case DeconvolutionType::wiener:
                std::cout << "Wiener";
                break;
            case DeconvolutionType::tikhonov:
                std::cout << "Tikhonov";
                break;
            case DeconvolutionType::richardson_lucy:
                std::cout << "Richardson-Lucy";
                break;
            case DeconvolutionType::wavelet_richardson_lucy:
                std::cout << "Wavelet Richardson-Lucy";
                break;
            case DeconvolutionType::split_bregman:
                std::cout << "Split-Bregman";
                break;
            case DeconvolutionType::stochastic:
                std::cout << "Stochastic";
                break;
        }
        std::cout << '\n';
        if (args.decon_type == DeconvolutionType::wiener)
            std::cout << "Wiener K:\t\t\t" << args.wiener_k << '\n';
        else if (args.decon_type == DeconvolutionType::tikhonov) {
            std::cout << "Tikhonov lambda:\t\t" << args.tikhonov_lambda << '\n';
            std::cout << "Tikhonov order:\t\t";
            switch (args.tikhonov_order) {
                case TikhonovRegularizationOrder::identity:
                    std::cout << "identity";
                    break;
                case TikhonovRegularizationOrder::first_derivative:
                    std::cout << "first-derivative";
                    break;
                case TikhonovRegularizationOrder::laplacian:
                    std::cout << "laplacian";
                    break;
            }
            std::cout << '\n';
        } else if (args.decon_type == DeconvolutionType::richardson_lucy) {
            std::cout << "Richardson-Lucy iterations:\t"
                 << args.richardson_lucy_iterations << '\n';
        } else if (args.decon_type == DeconvolutionType::wavelet_richardson_lucy) {
            std::cout << "Richardson-Lucy iterations:\t"
                 << args.richardson_lucy_iterations << '\n';
            std::cout << "Wavelet threshold:\t\t" << args.wavelet_threshold << '\n';
            std::cout << "Wavelet levels:\t\t\t" << args.wavelet_levels << '\n';
        } else if (args.decon_type == DeconvolutionType::split_bregman) {
            std::cout << "Split-Bregman TV weight:\t"
                      << args.split_bregman_lambda << '\n';
            std::cout << "Split-Bregman penalty:\t\t"
                      << args.split_bregman_mu << '\n';
            std::cout << "Split-Bregman iterations:\t"
                      << args.split_bregman_iterations << '\n';
        } else if (args.decon_type == DeconvolutionType::stochastic) {
            std::cout << "Stochastic regularizer:\t\t";
            switch (args.stochastic_regularization) {
                case StochasticRegularization::none:
                    std::cout << "none";
                    break;
                case StochasticRegularization::identity:
                    std::cout << "identity";
                    break;
                case StochasticRegularization::first_derivative:
                    std::cout << "first-derivative";
                    break;
                case StochasticRegularization::laplacian:
                    std::cout << "laplacian";
                    break;
            }
            std::cout << '\n'
                      << "Stochastic lambda:\t\t"
                      << args.stochastic_lambda << '\n'
                      << "Stochastic learning rate:\t"
                      << args.stochastic_learning_rate << '\n'
                      << "Stochastic iterations:\t\t"
                      << args.stochastic_iterations << '\n'
                      << "Stochastic batch size:\t\t"
                      << args.stochastic_batch_size << '\n';
        }
    }

    std::cout << "------------------------------------------------------" << endl;
    std::cout << "Input file:\t\t\t" << args.input_filename << "\n";
    std::cout << "Kernel file:\t\t\t" << args.kernel_filename << "\n";
    if (!args.output_filename.empty())
        std::cout << "Output file:\t\t\t" << args.output_filename << "\n";

    std::cout << "------------------------------------------------------" << endl;
}