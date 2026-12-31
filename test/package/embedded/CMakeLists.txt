cmake_minimum_required(VERSION 3.26)
project(fiction_embedded_consumer LANGUAGES CXX C)

add_custom_target(uninstall)
add_subdirectory("${FICTION_SOURCE_DIR}" fiction)
if(CMAKE_BUILD_TYPE OR NOT "$CACHE{CMAKE_BUILD_TYPE}" STREQUAL "")
  message(FATAL_ERROR "Embedding fiction changed the parent build type")
endif()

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
