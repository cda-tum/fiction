# Compare the same consumer across two configurations with identical options.
function(check_alglib_linkage)
  get_target_property(linkage Catch2 TYPE)
  if(DEFINED previous_catch2_linkage
     AND NOT previous_catch2_linkage STREQUAL linkage)
    message(
      FATAL_ERROR
        "Reconfiguring changed Catch2 from ${previous_catch2_linkage} to ${linkage}"
    )
  endif()
  set(previous_catch2_linkage "${linkage}"
      CACHE INTERNAL "Catch2 linkage before reconfiguration")
endfunction()

cmake_language(DEFER CALL check_alglib_linkage)
