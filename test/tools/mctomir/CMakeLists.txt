find_program(lit NAMES llvm-lit llvm-lit.py lit)

option(MCTOMIR_ENABLE_TI_TESTS "Compile C674x ELF fixtures with TI CGT" OFF)
if(MCTOMIR_ENABLE_TI_TESTS)
  if(NOT MCTOMIR_ENABLE_TMS320 OR NOT "TMS320" IN_LIST LLVM_TARGETS_TO_BUILD)
    message(FATAL_ERROR "TI compiler tests require TMS320 lifting and an LLVM TMS320 backend")
  endif()
  find_program(MCTOMIR_TI_CL6X NAMES cl6x REQUIRED)
endif()

if(lit-NOTFOUND)
  message("lit tool not found. Skipping testing")
  return()
endif()

configure_file(lit.site.cfg.py.in lit.site.cfg.py)
add_test(NAME mctomir-tool-test COMMAND ${lit} --verbose
                                            ${CMAKE_CURRENT_BINARY_DIR})
set_property(
  TEST mctomir-tool-test
  PROPERTY ENVIRONMENT PATH="${CMAKE_BINARY_DIR}/bin:$ENV{PATH}"
  PROPERTY ENVIRONMENT RUN_PATH=${CMAKE_CURRENT_BINARY_DIR})
