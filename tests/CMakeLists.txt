# Copyright (C) 2016-2026 Dan Casarin (https://www.kfrlib.com)
# This file is part of KFR
#
# KFR is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# KFR is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with KFR.

cmake_minimum_required(VERSION 3.16)

add_definitions(-DKFR_TESTING=1)
add_definitions("-DKFR_SRC_DIR=\"${CMAKE_SOURCE_DIR}\"")

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-fdiagnostics-absolute-paths)
endif ()

option(KFR_ENABLE_COVERAGE "Enable coverage reporting" OFF)

if (KFR_ENABLE_COVERAGE)
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    endif ()
endif ()

if (KFR_ENABLE_DFT)
    add_definitions(-DHAVE_DFT)
endif ()

if (MSVC)
    add_link_options(/DEBUG /INCREMENTAL:NO /OPT:REF /OPT:ICF)
else ()
    add_compile_options(-g1)
endif ()

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wno-parentheses)
endif ()

# Binary output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${PROJECT_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO ${PROJECT_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${PROJECT_BINARY_DIR}/bin)

add_library(kfr_catch OBJECT
            "${CMAKE_SOURCE_DIR}/src/thirdparty/catch/catch_amalgamated.cpp")
target_include_directories(
    kfr_catch PUBLIC ${CMAKE_SOURCE_DIR}/include
                     ${CMAKE_SOURCE_DIR}/include/kfr/thirdparty/catch)
target_compile_definitions(kfr_catch PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN)

macro (add_test_executable NAME)
    add_executable(${NAME} ${ARGN})
    target_include_directories(
        ${NAME} PUBLIC ${CMAKE_SOURCE_DIR}/include
                       ${CMAKE_SOURCE_DIR}/include/kfr/thirdparty/catch)
    if (CMAKE_SYSTEM_NAME STREQUAL "Android")
        target_link_libraries(${NAME} PRIVATE kfr_catch log)
    else ()
        target_link_libraries(${NAME} PRIVATE kfr_catch)
    endif ()
endmacro ()

if (KFR_ENABLE_CAPI_BUILD)
    add_executable(capi_test capi_test.c)
    target_include_directories(capi_test PUBLIC ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(capi_test PRIVATE kfr_capi)
    if (UNIX AND NOT APPLE)
        target_link_libraries(capi_test PRIVATE m)
    endif ()
    target_compile_features(capi_test PRIVATE c_std_11)
endif ()

if (KFR_ENABLE_ASMTEST)
    add_test_executable(asm_test internal/asm_test.cpp)
    target_link_libraries(asm_test PRIVATE kfr)
    target_set_arch(asm_test PRIVATE avx2)
    target_compile_definitions(asm_test PRIVATE KFR_SHOW_NOT_OPTIMIZED)
    target_compile_definitions(asm_test PRIVATE KFR_FUNCTION_IS_INTRINSIC)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(asm_test PRIVATE -fno-stack-protector)
    endif ()
    if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(asm_test PRIVATE -GS-)
        target_compile_options(asm_test PRIVATE -Gs16384)
    endif ()

    add_custom_command(
        TARGET asm_test
        POST_BUILD
        COMMAND objconv -fyasm $<TARGET_FILE:asm_test>)
endif ()

set(ALL_TESTS_CPP ${KFR_UNITTEST_SRC})

if (KFR_ENABLE_DFT)
    list(APPEND ALL_TESTS_CPP dft_test.cpp)

    add_test_executable(dft_test dft_test.cpp)
    target_link_libraries(dft_test PRIVATE kfr_dft use_arch)
endif ()

add_test_executable(audio_test audio_test.cpp)
target_link_libraries(audio_test PRIVATE kfr_audio use_arch)

if (KFR_ENABLE_ACCURACY_TESTS)
    set(LIBBF_DIR "${PROJECT_SOURCE_DIR}/src/thirdparty/libbf")
    add_library(kfr_test_libbf STATIC ${LIBBF_DIR}/libbf.c ${LIBBF_DIR}/cutils.c)
    target_include_directories(kfr_test_libbf PUBLIC ${LIBBF_DIR})
    target_compile_features(kfr_test_libbf PRIVATE c_std_11)
    if (UNIX AND NOT APPLE)
        target_link_libraries(kfr_test_libbf PRIVATE m)
    endif ()

    add_executable(math_accuracy math_accuracy.cpp)
    target_link_libraries(math_accuracy PRIVATE kfr use_arch kfr_test_libbf)
endif ()

add_test_executable(all_tests all_tests.cpp ${ALL_TESTS_CPP})
target_compile_definitions(all_tests PRIVATE KFR_NO_MAIN)
target_link_libraries(all_tests PRIVATE kfr use_arch kfr_dsp kfr_io)

add_test_executable(ebu_official_test ebu_official_test.cpp all_tests.cpp)
target_link_libraries(ebu_official_test PRIVATE kfr kfr_audio use_arch)
if (KFR_ENABLE_DFT)
    target_link_libraries(all_tests PRIVATE kfr_dft)
endif ()

if (NOT TARGET kfr_dsp)
    message(FATAL_ERROR "KFR DSP module is not built, cannot build tests")
endif ()
if (NOT TARGET kfr_io)
    message(FATAL_ERROR "KFR IO module is not built, cannot build tests")
endif ()
if (NOT TARGET kfr_audio)
    message(FATAL_ERROR "KFR Audio module is not built, cannot build tests")
endif ()

# Snippets extracted from documentation (tests/snippets/**/*.md.cpp and
# tests/snippets/**/*.md.c). C++ snippets use Catch2; C API snippets use
# mini_catch and link to kfr_capi. Each snippet is a standalone executable.
file(GLOB_RECURSE KFR_SNIPPET_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/snippets/*.md.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/snippets/*.md.c)

set(KFR_SNIPPET_TESTS)
foreach (SNIPPET_FILE ${KFR_SNIPPET_FILES})
    file(RELATIVE_PATH SNIPPET_REL ${CMAKE_CURRENT_SOURCE_DIR}/snippets
         ${SNIPPET_FILE})
    string(REGEX REPLACE "\\.md\\.(cpp|c)$" "" SNIPPET_NAME ${SNIPPET_REL})
    string(REPLACE "/" "_" SNIPPET_NAME ${SNIPPET_NAME})
    set(SNIPPET_TARGET snippet_${SNIPPET_NAME})

    if (SNIPPET_FILE MATCHES "\\.md\\.c$")
        if (NOT TARGET kfr_capi)
            continue()
        endif ()
        add_executable(${SNIPPET_TARGET} ${SNIPPET_FILE}
                       "${CMAKE_SOURCE_DIR}/include/kfr/test/mini_catch.c")
        target_include_directories(${SNIPPET_TARGET} PUBLIC ${CMAKE_SOURCE_DIR}/include)
        target_link_libraries(${SNIPPET_TARGET} PRIVATE kfr_capi ${CMAKE_DL_LIBS})
        if (UNIX AND NOT APPLE)
            target_link_libraries(${SNIPPET_TARGET} PRIVATE m)
        endif ()
    else ()
        add_executable(${SNIPPET_TARGET} ${SNIPPET_FILE} snippet_main.cpp)
        target_include_directories(
            ${SNIPPET_TARGET} PUBLIC ${CMAKE_SOURCE_DIR}/include
                                     ${CMAKE_SOURCE_DIR}/include/kfr/thirdparty/catch)
        target_link_libraries(${SNIPPET_TARGET} PRIVATE kfr_catch kfr use_arch
                                                        kfr_dsp kfr_io kfr_audio)
        if (KFR_ENABLE_DFT)
            target_link_libraries(${SNIPPET_TARGET} PRIVATE kfr_dft)
        endif ()
    endif ()
    if (CMAKE_SYSTEM_NAME STREQUAL "Android")
        target_link_libraries(${SNIPPET_TARGET} PRIVATE log)
    endif ()

    list(APPEND KFR_SNIPPET_TESTS ${SNIPPET_TARGET})
endforeach ()

add_custom_target(doc_snippets DEPENDS ${KFR_SNIPPET_TESTS})

option(KFR_NO_PERF_TESTS "Disable performance tests" OFF)

if (KFR_NO_PERF_TESTS)
    add_compile_definitions(KFR_NO_PERF_TESTS=1)
endif ()

function (add_x86_test ARCH)
    set(NAME ${ARCH})

    add_test_executable(all_tests_${NAME} all_tests.cpp ${ALL_TESTS_CPP}
                        ${KFR_IO_SRC} ${KFR_DSP_SRC})
    if (KFR_ENABLE_DFT)
        target_sources(all_tests_${NAME} PRIVATE ${KFR_DFT_SRC})
    endif ()
    target_link_libraries(all_tests_${NAME} PRIVATE kfr)
    target_set_arch(all_tests_${NAME} PRIVATE ${ARCH})
    target_compile_definitions(all_tests_${NAME} PRIVATE KFR_NO_MAIN)
    target_compile_definitions(all_tests_${NAME} PUBLIC KFR_ENABLE_FLAC=1)
endfunction ()

if (KFR_ARCH_TESTS AND KFR_ARCH_TESTS STREQUAL "ON")
    set(ARCH_LIST
        generic
        sse2
        ssse3
        sse42
        avx
        avx2
        avx512)
else ()
    string(REPLACE "," ";" ARCH_LIST "${KFR_ARCH_TESTS}")
endif ()

if (MSVC AND NOT CLANG)
    list(REMOVE_ITEM ARCH_LIST generic)
endif ()

if (KFR_ARCH_TESTS)
    foreach (A IN LISTS ARCH_LIST)
        add_x86_test(${A})
    endforeach ()
endif ()

if (KFR_USE_SDE)
    if (BITNESS64)
        find_program(SDE NAMES "sde64" "sde")
    else ()
        find_program(SDE NAMES "sde")
    endif ()
    set(EMULATOR "${SDE}")
    list(APPEND EMULATOR "-skx")
    list(APPEND EMULATOR "--")
elseif (NOT EMULATOR)
    set(EMULATOR "")
    set(SDE "")
endif ()

set(SDE_ARCH_generic -p4p)
set(SDE_ARCH_sse2 -p4p)
set(SDE_ARCH_sse3 -p4p)
set(SDE_ARCH_ssse3 -mrm)
set(SDE_ARCH_sse41 -pnr)
set(SDE_ARCH_sse42 -nhm)
set(SDE_ARCH_avx -snb)
set(SDE_ARCH_avx2 -hsw)
set(SDE_ARCH_avx512 -skx)

set(CATCH_FLAGS -d yes)

if (NOT KFR_SKIP_TESTS)
    if (KFR_ENABLE_CAPI_BUILD)
        add_test(NAME capi_test COMMAND ${EMULATOR}
                                        ${PROJECT_BINARY_DIR}/bin/capi_test)
        if (UNIX)
            set_tests_properties(
                capi_test
                PROPERTIES
                    ENVIRONMENT
                    "LD_LIBRARY_PATH=${PROJECT_BINARY_DIR}/lib:$ENV{LD_LIBRARY_PATH}"
            )
        endif ()
    endif ()

    if (KFR_ARCH_TESTS)
        foreach (A IN LISTS ARCH_LIST)
            if (KFR_USE_SDE)
                add_test(NAME all_tests_${A}
                         COMMAND ${SDE} ${SDE_ARCH_${A}} -chip_check_exe_only
                                 -- ${PROJECT_BINARY_DIR}/bin/all_tests_${A} ${CATCH_FLAGS})
            else ()
                add_test(NAME all_tests_${A}
                         COMMAND ${EMULATOR}
                                 ${PROJECT_BINARY_DIR}/bin/all_tests_${A} ${CATCH_FLAGS})
            endif ()
        endforeach ()
    endif ()
    if (KFR_USE_SDE)
        add_test(NAME all_tests
                 COMMAND ${SDE} ${SDE_ARCH_${KFR_ARCH}} -chip_check_exe_only --
                         ${PROJECT_BINARY_DIR}/bin/all_tests ${CATCH_FLAGS})
        add_test(NAME all_tests_on_avx512
                 COMMAND ${SDE} ${SDE_ARCH_avx512} -chip_check_exe_only --
                         ${PROJECT_BINARY_DIR}/bin/all_tests ${CATCH_FLAGS})
    else ()
        add_test(NAME all_tests COMMAND ${EMULATOR}
                                        ${PROJECT_BINARY_DIR}/bin/all_tests ${CATCH_FLAGS})
    endif ()

    add_test(NAME ebu_official_signals COMMAND ${EMULATOR} $<TARGET_FILE:ebu_official_test>
             ${CATCH_FLAGS})
    set_tests_properties(ebu_official_signals PROPERTIES SKIP_REGULAR_EXPRESSION "SKIPPED")

    if (TARGET math_accuracy)
        add_test(NAME math_accuracy COMMAND ${EMULATOR} $<TARGET_FILE:math_accuracy>
                 "${CMAKE_CURRENT_BINARY_DIR}/math-accuracy.json")
    endif ()

    add_test(NAME audio_test COMMAND ${EMULATOR}
                                     ${PROJECT_BINARY_DIR}/bin/audio_test ${CATCH_FLAGS})

    foreach (example IN LISTS KFR_EXAMPLES)
        if (TARGET ${example})
            add_test(NAME example_${example} COMMAND ${EMULATOR} $<TARGET_FILE:${example}>)
        endif ()
    endforeach ()

    foreach (SNIPPET_TARGET ${KFR_SNIPPET_TESTS})
        add_test(NAME ${SNIPPET_TARGET}
                 COMMAND ${EMULATOR} $<TARGET_FILE:${SNIPPET_TARGET}> ${CATCH_FLAGS})
    endforeach ()
endif ()
