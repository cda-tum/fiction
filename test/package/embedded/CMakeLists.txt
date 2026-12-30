cmake_minimum_required(VERSION 3.26)
project(fiction_embedded_consumer LANGUAGES CXX C)

add_custom_target(uninstall)
add_subdirectory("${FICTION_SOURCE_DIR}" fiction)
if(CMAKE_BUILD_TYPE OR NOT "$CACHE{CMAKE_BUILD_TYPE}" STREQUAL "")
  message(FATAL_ERROR "Embedding fiction changed the parent build type")
endif()
