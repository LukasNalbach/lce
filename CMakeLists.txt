cmake_minimum_required(VERSION 3.21)
project(lce LANGUAGES C CXX)

option(LCE_BUILD_TESTS "Build tests" ${PROJECT_IS_TOP_LEVEL})

# add external/string-utils, if the parent project has not added it
if(NOT TARGET string_utils)
  file(GLOB lce_string_utils_contents "${CMAKE_CURRENT_SOURCE_DIR}/external/string-utils/*")

  if(lce_string_utils_contents STREQUAL "")
    find_package(Git REQUIRED)
    message(STATUS "Downloading the git submodule external/string-utils")
    execute_process(COMMAND "${GIT_EXECUTABLE}" submodule update --init -- external/string-utils
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
  endif()

  # the prefix of the options and environment variables (LCE_MARCH_NATIVE, LCE_TEST_ITERATIONS, ...)
  if(PROJECT_IS_TOP_LEVEL)
    set(STRING_UTILS_PREFIX LCE)
    option(LCE_ENABLE_LTO "Enable link-time optimization (LTO/IPO) for the executables" ON)
    include("${CMAKE_CURRENT_SOURCE_DIR}/external/string-utils/cmake/settings.cmake")
  endif()

  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/string-utils" EXCLUDE_FROM_ALL)
endif()

# the text classes
if(NOT TARGET compact_texts)
  string_utils_fetch_submodules("${CMAKE_CURRENT_SOURCE_DIR}" PATHS external/compact-texts)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/compact-texts" EXCLUDE_FROM_ALL)
endif()

# the libraries of string-utils beyond its core that are used here
string_utils_add_components(libsais)

# the files in patched-files/external/modular_arithmetic replace those of the submodule
string_utils_fetch_submodules("${CMAKE_CURRENT_SOURCE_DIR}" PATHS external/modular_arithmetic)
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${CMAKE_CURRENT_SOURCE_DIR}/patched-files/external/modular_arithmetic"
                    "${CMAKE_CURRENT_SOURCE_DIR}/external/modular_arithmetic"
                WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

set(LCE_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_subdirectory(external/modular_arithmetic EXCLUDE_FROM_ALL)

add_library(lce_util INTERFACE)
target_include_directories(lce_util INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_util INTERFACE string_utils compact_texts)

add_library(lce_mersenne_modular_arithmetic INTERFACE)
target_include_directories(lce_mersenne_modular_arithmetic INTERFACE ${LCE_INCLUDE_DIR})

add_library(lce_modular_arithmetic INTERFACE)
target_include_directories(lce_modular_arithmetic INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_modular_arithmetic INTERFACE hurchalla_modular_arithmetic)

if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_definitions(lce_modular_arithmetic INTERFACE HURCHALLA_DISALLOW_INLINE_ASM_MODMUL)
endif()

add_library(lce_rolling_hash INTERFACE)
target_include_directories(lce_rolling_hash INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_rolling_hash INTERFACE lce_util lce_modular_arithmetic lce_mersenne_modular_arithmetic)

add_library(lce_string_synchronizing_set INTERFACE)
target_include_directories(lce_string_synchronizing_set INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_string_synchronizing_set INTERFACE lce_util lce_rolling_hash OpenMP::OpenMP_CXX)

add_library(lce_rank_3tau_substrings INTERFACE)
target_include_directories(lce_rank_3tau_substrings INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_rank_3tau_substrings INTERFACE lce_string_synchronizing_set libsais40 ips4o)

add_library(lce_pred INTERFACE)

add_library(lce_pred_index INTERFACE)
target_include_directories(lce_pred_index INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_pred_index INTERFACE lce_util OpenMP::OpenMP_CXX)
target_link_libraries(lce_pred INTERFACE lce_pred_index)

add_library(lce_rmq INTERFACE)

add_library(lce_rmq_nlgn INTERFACE)
target_include_directories(lce_rmq_nlgn INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_rmq_nlgn INTERFACE OpenMP::OpenMP_CXX)
target_link_libraries(lce_rmq INTERFACE lce_rmq_nlgn)

add_library(lce_rmq_naive INTERFACE)
target_include_directories(lce_rmq_naive INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_rmq_naive INTERFACE OpenMP::OpenMP_CXX)
target_link_libraries(lce_rmq INTERFACE lce_rmq_naive)

add_library(lce_rmq_n INTERFACE)
target_include_directories(lce_rmq_n INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_rmq_n INTERFACE lce_util OpenMP::OpenMP_CXX)
target_link_libraries(lce_rmq INTERFACE lce_rmq_n)

add_library(lce_ds INTERFACE)

add_library(lce_naive_wordwise_xor INTERFACE)
target_include_directories(lce_naive_wordwise_xor INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_naive_wordwise_xor INTERFACE lce_util)
target_link_libraries(lce_ds INTERFACE lce_naive_wordwise_xor)

add_library(lce_sss_noss INTERFACE)
target_include_directories(lce_sss_noss INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_sss_noss INTERFACE lce_string_synchronizing_set lce_pred_index lce_classic lce_naive_wordwise_xor)
target_link_libraries(lce_ds INTERFACE lce_sss_noss)

add_library(lce_sss INTERFACE)
target_include_directories(lce_sss INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_sss INTERFACE lce_string_synchronizing_set lce_rank_3tau_substrings lce_pred_index lce_classic_for_sss ips4o)
target_link_libraries(lce_ds INTERFACE lce_sss)

add_library(lce_classic INTERFACE)
target_include_directories(lce_classic INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_classic INTERFACE lce_naive_wordwise_xor lce_util libsais libsais40 libsais48 ips4o lce_rmq)
target_link_libraries(lce_ds INTERFACE lce_classic)

add_library(lce_classic_for_sss INTERFACE)
target_include_directories(lce_classic_for_sss INTERFACE ${LCE_INCLUDE_DIR})
target_link_libraries(lce_classic_for_sss INTERFACE lce_util libsais40 libsais48 libsais lce_rmq)
target_link_libraries(lce_ds INTERFACE lce_classic_for_sss)

add_library(lce INTERFACE)
target_link_libraries(lce INTERFACE lce_ds lce_rolling_hash lce_pred lce_util lce_rmq)

if(LCE_BUILD_TESTS)
  enable_testing()
  include(GoogleTest)
  string_utils_add_components(tests)

  foreach(s lce pred rmq rolling-hash string-synchronizing-set text)
    string_utils_add_executable("test-${s}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-${s}.cpp" "${CMAKE_BINARY_DIR}/tests"
      lce string_utils_test)
    target_include_directories("test-${s}" PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    gtest_discover_tests("test-${s}")
  endforeach()
endif()
