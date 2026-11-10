add_library(ImgParser img_parser.cpp)
target_include_directories(ImgParser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(ImgParser PUBLIC libs)