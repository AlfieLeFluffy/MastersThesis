include(FetchContent)

if(ACCEL_BACKEND STREQUAL "openacc")
  FIND_PACKAGE(OpenACC REQUIRED)
endif()

set(Boost_NO_BOOST_CMAKE ON)
FIND_PACKAGE( Boost 1.40 COMPONENTS program_options REQUIRED )
FIND_PACKAGE( PNG REQUIRED )
FIND_PACKAGE( JPEG REQUIRED )
FIND_PACKAGE( HDF5 REQUIRED )

INCLUDE_DIRECTORIES( ${Boost_INCLUDE_DIR} )

add_library(libs INTERFACE)
target_link_libraries(libs INTERFACE ${Boost_LIBRARIES} PNG::PNG JPEG::JPEG HDF5::HDF5)

add_subdirectory(${PROJECT_SOURCE_DIR}/src/common ${PROJECT_BINARY_DIR}/src/common)
target_link_libraries(libs INTERFACE Common)

if(ACCEL_BACKEND STREQUAL "openacc")
  target_link_libraries(libs INTERFACE OpenACC::OpenACC_CXX)
endif()

if(BUILD_TEST)
  target_link_libraries(libs INTERFACE GTest::gtest_main)
endif()