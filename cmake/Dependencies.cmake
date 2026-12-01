include(FetchContent)

# Dependencies are fetched as release tarballs rather than as git clones
# wherever that is possible. A clone carries the upstream history into every
# build directory -- for nlohmann_json that is 273 MB of `.git` against 2 MB of
# sources -- and a developer with several build directories or worktrees pays
# that cost once per directory. mockturtle is the exception; see the note below
# it.
#
# Every `URL` carries a `URL_HASH`. A `GIT_TAG` commit SHA verifies its own
# content; a URL does not, and a tag can be repointed at different bytes, so the
# hash is what keeps the switch from weakening the supply chain.
#
# A version and its hash have to move together. Renovate bumps the `*_VERSION`
# variables but cannot compute a hash, so a bump arrives with a stale `*_SHA256`
# and fails the configure step with `Hash mismatch`. Run `python3
# scripts/update_dependency_hashes.py` to bring the hashes back in line, and
# `--check` to verify them without writing.
#
# Each `*_URL` and `*_SHA256` default is guarded by `if(NOT DEFINED ...)` so a
# caller can point the build at an internal mirror with `-D<DEP>_URL=...`.
# If the archive differs, pass its hash with `-D<DEP>_SHA256=...`.
# A plain `set()` would shadow the `-D` value; a `CACHE` entry would go stale
# when the version changes.
#
# None of these declarations uses `FIND_PACKAGE_ARGS`. vendors/CMakeLists.txt
# reads `<dep>_SOURCE_DIR` and the target names that FetchContent creates, so a
# dependency satisfied by an installed package instead would break the configure
# step. Supporting both paths means reworking vendors/CMakeLists.txt first.

# nlohmann_json
set(JSON_VERSION 3.12.0 CACHE STRING "nlohmann_json version")
if(NOT DEFINED JSON_URL)
  # Source archives avoid the expiring redirects used by release assets.
  set(JSON_URL
      https://github.com/nlohmann/json/archive/refs/tags/v${JSON_VERSION}.tar.gz
  )
endif()
if(NOT DEFINED JSON_SHA256)
  set(JSON_SHA256
      4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187)
endif()
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
  nlohmann_json
  URL ${JSON_URL}
  URL_HASH SHA256=${JSON_SHA256})
FetchContent_MakeAvailable(nlohmann_json)

# Catch2
if(FICTION_TEST)
  set(CATCH2_VERSION 3.16.1 CACHE STRING "Catch2 version")
  if(NOT DEFINED CATCH2_URL)
    set(CATCH2_URL
        https://github.com/catchorg/Catch2/archive/refs/tags/v${CATCH2_VERSION}.tar.gz
    )
  endif()
  if(NOT DEFINED CATCH2_SHA256)
    set(CATCH2_SHA256
        d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d)
  endif()
  FetchContent_Declare(
    Catch2
    URL ${CATCH2_URL}
    URL_HASH SHA256=${CATCH2_SHA256})
  FetchContent_MakeAvailable(Catch2)
  # Batch Catch2's sources in standalone test builds. The lint and coverage
  # presets select individual translation units explicitly.
  if(PROJECT_IS_TOP_LEVEL AND TARGET Catch2 AND NOT DEFINED CMAKE_UNITY_BUILD)
    set_property(TARGET Catch2 PROPERTY UNITY_BUILD ON)
  endif()
endif()

# Note: nanobind (used for the Python bindings) is *not* declared here. Unlike
# the other dependencies in this file, it is resolved as an installed Python
# build dependency rather than via FetchContent, and is only needed when
# FICTION_PYTHON_BINDINGS is enabled -- see bindings/CMakeLists.txt, which is
# the first place in the configure run where that option is guaranteed to be
# known.

# parallel-hashmap
set(PARALLEL_HASHMAP_VERSION 2.1.0 CACHE STRING "parallel-hashmap version")
if(NOT DEFINED PARALLEL_HASHMAP_URL)
  set(PARALLEL_HASHMAP_URL
      https://github.com/greg7mdp/parallel-hashmap/archive/refs/tags/v${PARALLEL_HASHMAP_VERSION}.tar.gz
  )
endif()
if(NOT DEFINED PARALLEL_HASHMAP_SHA256)
  set(PARALLEL_HASHMAP_SHA256
      d2c94659a5301c94cd5bbd6cf4b01c1dd635bba15c76cc188cdd82b928136838)
endif()
FetchContent_Declare(
  parallel-hashmap
  URL ${PARALLEL_HASHMAP_URL}
  URL_HASH SHA256=${PARALLEL_HASHMAP_SHA256})
FetchContent_MakeAvailable(parallel-hashmap)

# tinyxml2
set(TINYXML2_VERSION 11.0.0 CACHE STRING "tinyxml2 version")
if(NOT DEFINED TINYXML2_URL)
  set(TINYXML2_URL
      https://github.com/leethomason/tinyxml2/archive/refs/tags/${TINYXML2_VERSION}.tar.gz
  )
endif()
if(NOT DEFINED TINYXML2_SHA256)
  set(TINYXML2_SHA256
      5556deb5081fb246ee92afae73efd943c889cef0cafea92b0b82422d6a18f289)
endif()
set(tinyxml2_BUILD_TESTING OFF)
set(tinyxml2_SHARED_LIBS OFF)
FetchContent_Declare(
  tinyxml2
  URL ${TINYXML2_URL}
  URL_HASH SHA256=${TINYXML2_SHA256})
FetchContent_MakeAvailable(tinyxml2)

# fmt
#
# fiction supplies fmt explicitly so its headers are available in both the build
# tree and the installed package.
set(FMT_VERSION 12.2.1 CACHE STRING "fmt version")
if(NOT DEFINED FMT_URL)
  set(FMT_URL
      https://github.com/fmtlib/fmt/archive/refs/tags/${FMT_VERSION}.tar.gz)
endif()
if(NOT DEFINED FMT_SHA256)
  set(FMT_SHA256
      449374d74f31b67796dece454d59b93e6f1538efcce0e9ac78000c98142c139e)
endif()
# `SOURCE_SUBDIR` names a directory without a CMakeLists.txt, so the archive is
# only populated; fmt's own CMake would build a library and install rules
FetchContent_Declare(
  fmt
  URL ${FMT_URL}
  URL_HASH SHA256=${FMT_SHA256}
  SOURCE_SUBDIR headers-only)
FetchContent_MakeAvailable(fmt)
add_library(fmt INTERFACE)
target_include_directories(fmt SYSTEM INTERFACE ${fmt_SOURCE_DIR}/include)
target_compile_definitions(fmt INTERFACE FMT_HEADER_ONLY)

# mockturtle
#
# The one dependency still fetched as a clone. mockturtle carries
# `lib/parallel-hashmap` as a git submodule, and a GitHub source archive leaves
# submodule directories empty, so a tarball build fails on `#include
# <parallel_hashmap/phmap.h>`. Do not convert this to a `URL` without first
# arranging for that header to resolve.
#
# mockturtle builds neither its examples, tests nor experiments when it is not
# the top-level project. It does not install itself either, and _fiction_ needs
# it to: an installed `libfiction` re-exports mockturtle's headers.
set(MOCKTURTLE_INSTALL ON)
FetchContent_Declare(
  mockturtle
  GIT_REPOSITORY https://github.com/marcelwa/mockturtle.git
  GIT_TAG 7b7c0aed68424468b27400aa2619869757e5bf96 # mnt
)
FetchContent_MakeAvailable(mockturtle)

# ALGLIB
if(FICTION_ALGLIB)
  include(${PROJECT_SOURCE_DIR}/cmake/FetchALGLIB.cmake)
endif()
