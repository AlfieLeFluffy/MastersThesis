add_library(ArgParser arg_parser.cpp)
target_include_directories(ArgParser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ArgParser PUBLIC libs)