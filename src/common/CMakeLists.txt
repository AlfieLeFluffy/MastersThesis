add_library(Common STATIC common.cpp dft.cpp wt.cpp)
target_include_directories(Common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

if(ACCEL_BACKEND STREQUAL "openmp")
    find_package(OpenMP REQUIRED COMPONENTS CXX)
    target_link_libraries(Common PRIVATE OpenMP::OpenMP_CXX)
endif()
