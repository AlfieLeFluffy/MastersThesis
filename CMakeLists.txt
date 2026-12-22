cmake_minimum_required(VERSION 3.18)

# Basic project setup
project(DeconKit LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD               17)
set(CMAKE_CXX_STANDARD_REQUIRED      ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

message("CMAKE_C_COMPILER_ID: ${CMAKE_C_COMPILER_ID}")
message("CMAKE_CXX_COMPILER_ID: ${CMAKE_CXX_COMPILER_ID}")

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|NVHPC")
  message(FATAL_ERROR "Unsupported compiler. Use gcc or NVHPC compiler.")
endif()

# Acceleartion setup
set(ACCEL_BACKEND "default" CACHE STRING "Acceleration implementation (default, openmp, openacc, cuda)")
set_property(CACHE ACCEL_BACKEND PROPERTY STRINGS default none openmp openacc cuda)

if(NOT ACCEL_BACKEND MATCHES "^(default|none|openmp|openacc|cuda)$")
  message(FATAL_ERROR
    "Invalid ACCEL_BACKEND '${ACCEL_BACKEND}'. "
    "Choose default, none, openmp, openacc, or cuda."
    )
endif()

if(ACCEL_BACKEND STREQUAL "openmp")
    message("Setting OpenMP as the acceleration.")
    add_compile_definitions(OPENMP)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        add_compile_options(-fopenmp)
        add_link_options(-fopenmp)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
        add_compile_options(-mp)
        add_link_options(-mp)
    endif()
    if(ACCEL_DEBUG MATCHES "^(simple|full)")
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            add_compile_options(-fopt-info-omp-vec-loop-optimized)
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
            add_compile_options(-Minfo=mp)
        endif()
    endif()
elseif(ACCEL_BACKEND STREQUAL "openacc")
    message("Setting OpenACC as the acceleration.")
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "NVHPC"
       OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "NVHPC")
        message(FATAL_ERROR
            "ACCEL_BACKEND=openacc requires NVHPC (nvc/nvc++). "
            "Source load_modules.sh openacc and configure in a new build directory."
        )
    endif()
    find_package(OpenACC REQUIRED COMPONENTS CXX)
elseif(ACCEL_BACKEND STREQUAL "cuda")
  include(CheckLanguage)
  check_language(CUDA)
  if(NOT CMAKE_CUDA_COMPILER)
    message(FATAL_ERROR "ACCEL_BACKEND=cuda requires a CUDA compiler.")
  endif()
  enable_language(CUDA)
  set(CMAKE_CUDA_STANDARD 17)
  set(CMAKE_CUDA_STANDARD_REQUIRED ON)
else()
    message("No acceleration target set.")
endif()

# Project structure includes
add_subdirectory(libs)
add_subdirectory(src)

# Project executable setup
add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE libs subs)