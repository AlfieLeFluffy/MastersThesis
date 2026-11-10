add_library(HDF5Parser hdf_parser.cpp)
target_include_directories(HDF5Parser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(HDF5Parser PUBLIC libs)