# Run after building the planarization target with the experiments preset.
execute_process(
  COMMAND
    "${CMAKE_CURRENT_LIST_DIR}/../../build-experiments/experiments/planarization"
    no-such-benchmark/
  OUTPUT_VARIABLE summary
  COMMAND_ERROR_IS_FATAL ANY)
if(NOT summary MATCHES "0 of 0 benchmarks failed")
  message(FATAL_ERROR "Unexpected planarization failure summary: ${summary}")
endif()
