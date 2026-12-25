cmake_minimum_required(VERSION 3.25)
project(nla VERSION 0.1.0 DESCRIPTION "Trefethen & Bau lectures in C++20" LANGUAGES CXX)

include(CTest) # defines BUILD_TESTING (ON by default) and enables ctest

# --- Dependencies -----------------------------------------------------------
# Pinned by hash so that every build uses the versions recorded in the notes.
# SYSTEM keeps our strict warnings from firing inside third-party headers.
include(FetchContent)
FetchContent_Declare(eigen
  URL https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.tar.gz
  URL_HASH SHA256=e9c326dc8c05cd1e044c71f30f1b2e34a6161a3b6ecf445d56b53ff1669e3dec
  SYSTEM)
FetchContent_MakeAvailable(eigen)

# --- Options shared by our own targets --------------------------------------
# Usage requirements live on targets, not in global CMAKE_CXX_FLAGS.
add_library(nla_warnings INTERFACE)
if(MSVC)
  target_compile_options(nla_warnings INTERFACE /W4 /permissive-)
else()
  target_compile_options(nla_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wdouble-promotion -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual)
endif()

# --- Library ----------------------------------------------------------------
add_library(nla src/fundamentals.cpp)
add_library(nla::nla ALIAS nla)
target_include_directories(nla PUBLIC include)
target_compile_features(nla PUBLIC cxx_std_20)
set_target_properties(nla PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(nla PUBLIC Eigen3::Eigen PRIVATE nla_warnings)

# --- Tests and experiments --------------------------------------------------
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
add_subdirectory(experiments)
