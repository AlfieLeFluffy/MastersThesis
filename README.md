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

## Scripts

The following scripts are for compilation and evaluation purposes.

### Python virtual environment

The evaluation scripts share their virtual environment functions from
`eval/venv.sh`. To use them interactively, source the helper file from the
repository root:

```bash
source eval/venv.sh
create_venv            # Creates .venv; optionally pass a directory.
activate_venv          # Activates .venv; optionally pass the directory.
deactivate_venv        # Deactivates the currently active environment.
```

`create_venv` also installs `eval/requirements.txt`. For example,
`create_venv eval-env` and `activate_venv eval-env` use a virtual environment in
`eval-env`. Both evaluation scripts source this shared helper and create and
activate the repository `.venv` if it does not exist.

### Creating a kernel

Create a normalized 3x3 float32 Gaussian kernel at `data/kernel/test.h5` (the
script sets up the shared environment and dependencies automatically):

```bash
bash eval/create_kernel.sh
```

Choose any positive square size and optionally set the Gaussian standard
deviation. By default, sigma is `size / 6`:

```bash
bash eval/create_kernel.sh --size 7 --sigma 1.2 data/kernel/custom.h5
```

The same script can create normalized motion-blur and circular out-of-focus
kernels:

```bash
bash eval/create_kernel.sh --type motion --size 15 --angle 30 data/kernel/motion.h5
bash eval/create_kernel.sh --type out-of-focus --size 9 data/kernel/defocus.h5
```

Motion angle is in degrees, with zero horizontal. Out-of-focus kernel size is
the square support; its circular disk radius is `size / 2` rounded down.

### Evaluating a directory of kernels

For every `.h5` or `.hdf5` file directly inside the kernel directory, blur the
input with that kernel, restore it using Wiener deconvolution, then compare the
restored result with the grayscale reference:

```bash
bash eval/run_evaluations.sh data/img/cat.png data/kernel build/DeconKit run_out.tmp
# Optionally set the Wiener noise-to-signal power ratio K:
bash eval/run_evaluations.sh data/img/cat.png data/kernel build/DeconKit run_out.tmp 0.01
```

The script reports MSE, MAE, RMSE, PSNR, histogram MSE, and SSIM for each
restored image. Temporary images are removed when it finishes.

### Deconvolving a blurred and noisy image with every method

This script creates a Gaussian-blurred image, adds reproducible Gaussian noise,
then runs all six deconvolution methods and evaluates each result against the
DeconKit grayscale conversion of the original. It currently uses separately tuned
parameters for noisy and no-noise runs on `data/fits/w1754v01t_d0f.png`:

```bash
bash eval/deconvolve_image.sh data/fits/w1754v01t_d0f.png build-openmp/DeconKit output
```

The output directory contains `w1754v01t_d0f_blurred.png`,
`w1754v01t_d0f_blurred_noisy.png`, a restored PNG for each method (with its
parameter values in the filename), and matching text files containing each
command's output and evaluation metrics.

The blur uses a 31x31 Gaussian kernel with sigma 1.5; added noise uses sigma 15
and seed 0.

To test deconvolution without adding noise, pass `--no-noise`. The blurred image
is used directly, no `_blurred_noisy.png` is created, and result filenames end
in `_no-noise` to distinguish them from noisy runs:

```bash
bash eval/deconvolve_image.sh --no-noise \
  data/fits/w1754v01t_d0f.png build-openmp/DeconKit output-no-noise
```

### Cropping the same region from a series of images

Use the same top-left pixel coordinate and crop dimensions for every supported
image directly inside an input directory:

```bash
python3 eval/crop_images.py images crops --box 150 100 128 128
```

The box arguments are `X Y WIDTH HEIGHT`. Each crop is saved as
`<original_name>_crop.<extension>` in the output directory. Supported formats
are PNG, JPEG, BMP, TIFF, and WebP; images that are too small for the selected
box are reported and skipped.

### Quick build and evaluation

A script to run a quick build and evaluation is `run.sh`.

```bash
bash run.sh
```

This will build the DeconKit executable and run the `run_evaluation.sh` 
script with a default output file `run_out.tmp`.

