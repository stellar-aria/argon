# The argon module (ARGON_BUILD_MODULE): its API from an importer, and Argon's lane moves instantiated through a second
# module.
target_link_libraries(argon_module PUBLIC simde)

add_library(argon_module_lanes STATIC)
target_sources(argon_module_lanes PUBLIC FILE_SET CXX_MODULES FILES lanes.cppm)
target_link_libraries(argon_module_lanes PUBLIC argon_module)

# Argon's minimum CMake predates scanning by default (CMP0155), so the importer's sources are scanned explicitly.
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
# An importer links every module it imports directly: CMake does not pass a module on through a library's link.
link_libraries(argon_module argon_module_lanes)
discover_specs(${CMAKE_CURRENT_SOURCE_DIR} TRUE)
