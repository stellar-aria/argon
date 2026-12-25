include(FetchContent)
FetchContent_Declare(c++spec
  GIT_REPOSITORY https://github.com/toroidal-code/cppspec
  GIT_TAG e469c35c9c3398eff5b6de390ae0998f25198fe1  # v1.0.2
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(c++spec)

link_libraries(argon)
link_libraries(simde)

discover_specs(${CMAKE_CURRENT_SOURCE_DIR} TRUE)

# Argon's float arithmetic must keep IEEE semantics whatever the includer's float flags, on Clang (ARGON_STRICT_FLOAT).
# GCC has no such pragma, so there the spec holds the same results without the flags.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(ARGON_STRICT_FLOAT_OPTIONS "-O2;-ffp-contract=off")
else()
  set(ARGON_STRICT_FLOAT_OPTIONS "-O2;-funsafe-math-optimizations")
endif()
set_source_files_properties(strict_float_spec.cpp PROPERTIES COMPILE_OPTIONS "${ARGON_STRICT_FLOAT_OPTIONS}")
