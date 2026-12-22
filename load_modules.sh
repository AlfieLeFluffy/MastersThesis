#!/bin/sh

if hostname | grep -qiE "sc-gpu"; then
    echo "Module setup for sc-gpu"
    requested_backend=${1:-default}
    module purge 
    module load Boost/1.74.0-GCC-10.3.0
    module load libpng/1.6.39-GCCcore-12.3.0
    module load libjpeg-turbo/2.1.5.1-GCCcore-12.3.0
    module load CMake/3.29.3-GCCcore-13.3.0
    module load HDF5/1.14.5-GCC-13.3.0

    if [ "$requested_backend" = "openacc" ]; then
        module load NVHPC/25.9-CUDA-12.9.1
        export CC=nvc
        export CXX=nvc++
    else
        module load GCC/14.3.0
        export CC=gcc
        export CXX=g++
    fi

    gcc_libstdcpp=$(gcc -print-file-name=libstdc++.so.6)
    if [ -f "$gcc_libstdcpp" ]; then
        gcc_libstdcpp_dir=$(dirname "$gcc_libstdcpp")
        export LD_LIBRARY_PATH="$gcc_libstdcpp_dir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    else
        echo "Could not locate libstdc++.so.6 for the loaded GCC module." >&2
    fi
elif hostname | grep -qiE "custom"; then
    echo "Module setup for custom machine"
else
    export CC=gcc
    export CXX=g++
fi
