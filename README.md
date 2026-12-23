# DeconKit

Created by: xvlach24 (xvlach24@stud.fit.vut.cz)

An all-in-one image deconvolution kit with several types of deconvolution methods, selectable computation acceleration and more.

## Deconvolution Methods

The main deconvolution methods implemented are:

- Wiener (inverse linear, simple regularization)
- Tikhonov (inverse linear, more complex regularization options)
- Richardson-Lucy (iterative, simple regularization)
- Wavelet Richardson-Lucy (iterative, wavelet transform regulazation)
- Split Bregman (iterative, ...)
- Stochastic (iterative, more complex regularization options)

All methods have customisable variables that can be adjusted as program arguments through the command line. To list all available variables you can use:

```bash
./DeconKit -h
./DeconKit --help
```

## Usage

DeconKit has three main use cases, which are:

- **pass**: a dry pass of an image through the program that converts the image into a grayscale and saves it.
- **conv**: convolves an input image with a selected kernel and saves the output (automatically switches between classical and dft convolution).
- **deconv**: deconvolution with selected method, arguments, kernel and input image.

### Pass

As mentioned before, this action only does a dry pass of the program with a selected image, converts it into grayscale and saves it.

```bash
./DeconKit -a pass -i input_image.png -o output_image.png
```

### Convolution

Basic convolution of an image with a selected kernel. The program automatically switches between classic convolution and spectral convolution based on the size of the kernel. 

```bash
./DeconKit -a conv -i input_image.png -o output_image.png -k kernel.h5
```

### Deconvolution

The `--deconvolution` (`-d`) option selects the deconvolution method. Additional argument for each method can be found using the `--help` option.

```bash
./DeconKit -a deconv -i input_image.png -o output_image.png -k kernel.h5 -d tikhonov [additional-arguments]
```

### Additional options

Some additional options are:

- **--verbose (-v)**: shows program option details, working files and program runtime statistics.

## Compilation

The compilation requires a C++ 17 compiler (GCC or NVIDIA HPC SDK), CMake 3.24+, and the system prerequisites listed below. Example build commands are:

```bash 
cmake -S . -B build
cmake --build build -j8
```

There are several computation acceleration backends to choose from, which are:

- **none**
- **openmp**
- **openacc**
- **cuda** (partially implemented)

The cmake option `-DACCEL_BACKEND=default|openmp|openacc|cuda` swithes between backends and the defualt computation acceleration backend is OPENMP (for compatibility purpose so the program can run on non-gpu or limited gpu systems out of the box). Each acceleration backend build can also be seperated into its own subfolder allowing for multiple builds to be available at once.

```bash
cmake -S . -B build-openmp -DACCEL_BACKEND=openmp \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build-openmp -j8
```

```bash
cmake -S . -B build-openacc -DACCEL_BACKEND=openacc \
  -DCMAKE_C_COMPILER=nvc -DCMAKE_CXX_COMPILER=nvc++
cmake --build build-openacc -j8
```

For compilation on computing clusters with module handling, the proper modules need to be loaded before compilation. This can be done by:

```bash
source ./load_modules.sh openmp
source ./load_modules.sh openacc
source ./load_modules.sh
```

The modules for a new unknown cluster need to be setup within the `./load_modules.sh`. Currently due to compatibility issues on `sc-gpu` the OPENACC version is compiled using `nvc` and `nvc++`, while other versions are using `gcc`.

Keep in mind that if you compile the program for OPENACC or CUDA on a system without access to a GPU or in the case of CUDA without the CUDA Toolkit then the build won't function and will crash upon startup.

Additionally, when selecting OPENMP backend, the compiler will print out optimalization and vectorization information.

### Prerequisites

DeconKit has been developed to require minimal external and system libraries. The only existing prerequisites are:

- **Boost libraries** (program options, gil)
- **libpng**
- **libjpeg**
- **libhdf5-dev**
- **OPENACC library** (if selected)
- **CUDA library** (if selected)

The program also requires a compiler with the ability to use computation offloading libraries. The OpenACC backend on `sc-gpu` uses the NVIDIA HPC SDK.

