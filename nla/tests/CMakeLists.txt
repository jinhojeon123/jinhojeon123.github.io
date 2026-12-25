FetchContent_Declare(catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
  URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
  SYSTEM)
FetchContent_MakeAvailable(catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(nla_tests fundamentals_test.cpp)
set_target_properties(nla_tests PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(nla_tests PRIVATE nla::nla nla_warnings Catch2::Catch2WithMain)
catch_discover_tests(nla_tests)
