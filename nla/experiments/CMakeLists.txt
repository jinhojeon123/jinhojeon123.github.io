add_executable(l01_matvec l01_matvec.cpp)
set_target_properties(l01_matvec PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(l01_matvec PRIVATE nla::nla nla_warnings)

string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type_upper)
string(STRIP "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${build_type_upper}}" build_flags)
target_compile_definitions(l01_matvec PRIVATE
  NLA_COMPILER="${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
  NLA_BUILD_FLAGS="${build_flags}")

# Heap use is measured by having the linker redirect malloc and calloc, a
# GNU/LLVM ld feature.
# On other platforms the program prints n/a in that column.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_link_options(l01_matvec PRIVATE -Wl,--wrap=malloc,--wrap=calloc)
  target_compile_definitions(l01_matvec PRIVATE NLA_COUNT_MALLOC)
endif()
