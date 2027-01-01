# FetchALGLIB.cmake - Fetch ALGLIB library with GitHub mirror support
#
# Downloads ALGLIB from a reliable GitHub mirror (cda-tum/alglib-mirror) with
# fallback to the official ALGLIB site. The GitHub mirror provides fast,
# reliable downloads in CI environments where the official site frequently times
# out.
#
# Update the wrapper and both archive hashes together when changing versions.

include(FetchContent)

# Set policy to allow FetchContent_Populate with declared content
if(POLICY CMP0169)
  cmake_policy(SET CMP0169 OLD)
endif()

# ALGLIB version configuration
set(ALGLIB_VERSION "3.14.0")
set(ALGLIB_FILE "alglib-${ALGLIB_VERSION}.cpp.gpl.tgz")

# Mirror URLs - GitHub mirror is tried first for reliability
if(NOT DEFINED ALGLIB_URL)
  set(ALGLIB_URL
      "https://github.com/cda-tum/alglib-mirror/releases/download/v${ALGLIB_VERSION}/${ALGLIB_FILE}"
      "https://www.alglib.net/translator/re/${ALGLIB_FILE}")
endif()
if(NOT DEFINED ALGLIB_SHA256)
  set(ALGLIB_SHA256
      5949634505f0f59f6bc74c42aa40ce5fa10f2d361c8f40d30a85605c877e0e74)
endif()

# Fetch alglib-cmake wrapper library. Note: We use manual population and
# extraction instead of FetchContent_MakeAvailable because alglib-cmake has a
# problematic waiting loop that causes CI timeouts. By extracting and preparing
# the files ourselves, we bypass this issue entirely.
if(NOT DEFINED ALGLIB_CMAKE_URL)
  set(ALGLIB_CMAKE_URL
      https://github.com/wlambooy/alglib-cmake/archive/12a8b3b6d5ff7b50ead5684d3e6f891e03170175.tar.gz
  )
endif()
if(NOT DEFINED ALGLIB_CMAKE_SHA256)
  set(ALGLIB_CMAKE_SHA256
      f9f294be148ec60d76b5ee4be98616c4fd5cdab6442809780fa708755e1183f3)
endif()
FetchContent_Declare(
  alglib-cmake
  URL ${ALGLIB_CMAKE_URL}
  URL_HASH SHA256=${ALGLIB_CMAKE_SHA256})

# Download ALGLIB tarball (without extraction) using FetchContent. FetchContent
# handles retries and multiple URLs automatically.
FetchContent_Declare(
  alglib
  URL ${ALGLIB_URL}
  URL_HASH SHA256=${ALGLIB_SHA256}
  DOWNLOAD_NAME "${ALGLIB_FILE}"
  DOWNLOAD_NO_EXTRACT TRUE)

# Get the ALGLIB tarball
FetchContent_GetProperties(alglib)
if(NOT alglib_POPULATED)
  FetchContent_Populate(alglib)
endif()

# Locate the downloaded tarball
set(ALGLIB_TARBALL_PATH "${alglib_SOURCE_DIR}/${ALGLIB_FILE}")

if(NOT EXISTS "${ALGLIB_TARBALL_PATH}")
  message(FATAL_ERROR "ALGLIB tarball not found at: ${ALGLIB_TARBALL_PATH}")
endif()

# Manually populate and prepare alglib-cmake
FetchContent_GetProperties(alglib-cmake)
if(NOT alglib-cmake_POPULATED)
  FetchContent_Populate(alglib-cmake)

  # Copy the downloaded ALGLIB tarball to alglib-cmake's expected location
  file(COPY "${ALGLIB_TARBALL_PATH}" DESTINATION "${alglib-cmake_SOURCE_DIR}")

  # Extract and reorganize the ALGLIB source files This must be done before
  # alglib-cmake processes its CMakeLists.txt
  set(ALGLIB_UNZIP_DIR "${alglib-cmake_SOURCE_DIR}/src")
  set(ALGLIB_EXTRACTED_SRC_DIR "${ALGLIB_UNZIP_DIR}/cpp/src")

  if(NOT EXISTS "${ALGLIB_EXTRACTED_SRC_DIR}")
    message(STATUS "Extracting and preparing ALGLIB ${ALGLIB_VERSION}...")

    file(REMOVE_RECURSE "${ALGLIB_UNZIP_DIR}")
    file(MAKE_DIRECTORY "${ALGLIB_UNZIP_DIR}")

    # Extract tarball
    execute_process(
      COMMAND ${CMAKE_COMMAND} -E tar xfz
              "${alglib-cmake_SOURCE_DIR}/${ALGLIB_FILE}"
      WORKING_DIRECTORY "${ALGLIB_UNZIP_DIR}"
      RESULT_VARIABLE extract_result)

    if(NOT extract_result EQUAL 0)
      message(FATAL_ERROR "Failed to extract ALGLIB tarball")
    endif()

    # Reorganize headers into separate directory (alglib-cmake expectation)
    file(GLOB ALGLIB_HEADERS "${ALGLIB_EXTRACTED_SRC_DIR}/*.h")
    file(GLOB ALGLIB_SOURCES "${ALGLIB_EXTRACTED_SRC_DIR}/*.cpp")

    set(HEADER_OUTPUT_DIR "${ALGLIB_EXTRACTED_SRC_DIR}/headers")
    file(MAKE_DIRECTORY "${HEADER_OUTPUT_DIR}")

    foreach(header ${ALGLIB_HEADERS})
      get_filename_component(header_filename ${header} NAME)
      file(RENAME ${header} "${HEADER_OUTPUT_DIR}/${header_filename}")
    endforeach()

    # Update include paths in source files
    foreach(source_file ${ALGLIB_SOURCES})
      file(READ "${source_file}" file_content)
      string(REGEX REPLACE "#include \"([^\"]+)\\.h\""
             "#include \"headers/\\1.h\"" modified_content "${file_content}"
      )
      file(WRITE "${source_file}" "${modified_content}")
    endforeach()

    message(STATUS "ALGLIB extraction and preparation complete")
  endif()

  # Create success marker file to prevent alglib-cmake's waiting loop
  file(TOUCH "${alglib-cmake_SOURCE_DIR}/success")

  # Keep the wrapper's BUILD_SHARED_LIBS option out of the parent cache.
  # The wrapper uses ALGLIB_HEADERS for its own install rule. We install
  # the relocated headers from vendors/CMakeLists.txt instead.
  block()
    set(BUILD_SHARED_LIBS "${BUILD_SHARED_LIBS}")
    # The wrapper writes Release to the parent cache if the build type is empty.
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
      set(CMAKE_BUILD_TYPE Release)
    endif()
    # Leave the global uninstall target to the embedding project.
    if(NOT PROJECT_IS_TOP_LEVEL)
      set(__ADD_UNINSTALL_TARGET_INCLUDED TRUE)
    endif()
    set(ALGLIB_HEADERS "")
    add_subdirectory(${alglib-cmake_SOURCE_DIR} ${alglib-cmake_BINARY_DIR})

    # Keep the wrapper's optimization flags private to the archive. Consumers
    # still need its platform definitions and threading options.
    get_target_property(alglib_options ALGLIB INTERFACE_COMPILE_OPTIONS)
    if(alglib_options)
      list(REMOVE_ITEM alglib_options -O3 /Ox)
      set_property(
        TARGET ALGLIB PROPERTY INTERFACE_COMPILE_OPTIONS "${alglib_options}")
    endif()
  endblock()

  # The wrapper's install rule reads the version file from the top-level build
  # directory.
  configure_file(
    ${alglib-cmake_BINARY_DIR}/alglib-configVersion.cmake
    ${CMAKE_BINARY_DIR}/alglib-configVersion.cmake COPYONLY)

  set(alglib_licenses "${ALGLIB_UNZIP_DIR}/cpp/gpl2.txt"
      "${ALGLIB_UNZIP_DIR}/cpp/gpl3.txt")
  install(FILES ${alglib_licenses} DESTINATION share/licenses/fiction/alglib)
  install(
    FILES ${alglib_licenses}
    DESTINATION licenses/alglib
    COMPONENT fiction_Python
    EXCLUDE_FROM_ALL)
endif()
