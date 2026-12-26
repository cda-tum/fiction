# cmake -S test/package/subproject -B .ai/subproject
cmake_minimum_required(VERSION 3.26)
project(Outer VERSION 9.8.7 LANGUAGES CXX C)

add_subdirectory("../../.." fiction)

get_directory_property(
  child_version
  DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fiction"
  DEFINITION PROJECT_VERSION)
file(STRINGS
     "${CMAKE_CURRENT_BINARY_DIR}/fiction/generated/include/fiction/utils/version_info.hpp"
     version_line
     REGEX "FICTION_VERSION[ \t]*=")
string(FIND "${version_line}" "\"fiction v${child_version}\"" version_position)
if(version_position EQUAL -1)
  message(
    FATAL_ERROR
      "Expected fiction v${child_version} in the generated header, got ${version_line}"
  )
endif()
