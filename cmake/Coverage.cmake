function(fiction_enable_coverage project_name)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
     OR CMAKE_CXX_COMPILER_ID MATCHES ".*Clang")
    target_compile_options(
      ${project_name}
      INTERFACE --coverage -fprofile-arcs -ftest-coverage -O0 -g)
    # Keep test callers instrumented for code GCC attributes to project headers.
    # An embedded checkout can itself live under _deps or vendors.
    set(dependency_paths "^/usr/(include|lib)/|/(_deps|vendors)/")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
       AND NOT "${PROJECT_SOURCE_DIR}/" MATCHES "${dependency_paths}")
      if(CMAKE_CXX_COMPILER_LAUNCHER MATCHES "(^|/)ccache(-[0-9.]+)?(\\.exe)?$")
        # ccache rejects unknown profiling options.
        target_compile_options(
          ${project_name} INTERFACE "$<BUILD_INTERFACE:--ccache-skip>")
      endif()
      target_compile_options(
        ${project_name}
        INTERFACE
          "$<BUILD_INTERFACE:-fprofile-exclude-files=${dependency_paths}>")
    endif()
    target_link_libraries(${project_name} INTERFACE --coverage)
  endif()
endfunction()
