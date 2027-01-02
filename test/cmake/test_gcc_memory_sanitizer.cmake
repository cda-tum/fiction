cmake_minimum_required(VERSION 3.26)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/Sanitizers.cmake")

# With only MSan requested, GCC must warn without applying any target options.
set(CMAKE_CXX_COMPILER_ID GNU)
fiction_enable_sanitizers(probe OFF OFF OFF OFF ON)
