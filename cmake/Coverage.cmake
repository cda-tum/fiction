function(fiction_enable_coverage project_name)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
     OR CMAKE_CXX_COMPILER_ID MATCHES ".*Clang")
    target_compile_options(
      ${project_name}
      INTERFACE --coverage -fprofile-arcs -ftest-coverage -O0 -g)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
      # Skip dependency counters outside the LCOV report. Keep test callers
      # instrumented for code that GCC attributes to project headers.
      if(CMAKE_CXX_COMPILER_LAUNCHER MATCHES "(^|/)ccache(-[0-9.]+)?(\\.exe)?$")
        # Pass the filter through ccache's profiling option parser.
        target_compile_options(${project_name} INTERFACE --ccache-skip)
      endif()
      target_compile_options(
        ${project_name}
        INTERFACE
          "-fprofile-exclude-files=^/usr/(include|lib)/|/(_deps|vendors)/")
    endif()
    target_link_libraries(${project_name} INTERFACE --coverage)
  endif()
endfunction()
