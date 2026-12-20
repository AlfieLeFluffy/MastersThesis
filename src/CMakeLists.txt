add_library(subs INTERFACE)

add_subdirectory(ArgParser)
add_subdirectory(ImgParser)
add_subdirectory(HDFParser)
add_subdirectory(Conv)
add_subdirectory(Deconv)

target_link_libraries(subs INTERFACE ArgParser ImgParser HDF5Parser Conv Deconv)