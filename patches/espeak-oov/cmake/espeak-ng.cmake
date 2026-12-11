# SPDX-License-Identifier: GPL-3.0-or-later AND Apache-2.0
# Adapted from sherpa-onnx cmake/espeak-ng-for-piper.cmake (commit 1a9d234ab,
# Apache License 2.0, see LICENSES/Apache-2.0.txt); modified by
# matcha-icefall-tts. Changes: Copyright (c) 2026 sherman-yang (matcha-icefall-tts).
#
# espeak-ng for the espeak-oov patch: upstream espeak-ng/espeak-ng, pinned to
# a master commit. The source is fetched by commit with git and the checked-out
# commit is verified, because the zip GitHub generates for a commit is not
# byte-identical everywhere (a SHA-256 of the zip failed on CI).
# scripts/build-espeak-ng-data.sh reads the two values below to build the
# matching espeak-ng-data, so keep both in this exact form.
function(download_espeak_ng)
  set(espeak_ng_GIT_REPOSITORY "https://github.com/espeak-ng/espeak-ng.git")
  set(espeak_ng_GIT_COMMIT "5790a03d44774e3dcc7f6c4bff81ed2e663cece4")

  set(BUILD_ESPEAK_NG_TESTS OFF CACHE BOOL "" FORCE)
  set(USE_ASYNC OFF CACHE BOOL "" FORCE)
  set(USE_MBROLA OFF CACHE BOOL "" FORCE)
  set(USE_LIBSONIC OFF CACHE BOOL "" FORCE)
  set(USE_LIBPCAUDIO OFF CACHE BOOL "" FORCE)
  set(USE_KLATT OFF CACHE BOOL "" FORCE)
  set(USE_SPEECHPLAYER OFF CACHE BOOL "" FORCE)
  set(EXTRA_cmn ON CACHE BOOL "" FORCE)
  set(EXTRA_ru ON CACHE BOOL "" FORCE)
  if (NOT SHERPA_ONNX_ENABLE_EPSEAK_NG_EXE)
    set(BUILD_ESPEAK_NG_EXE OFF CACHE BOOL "" FORCE)
  endif()

  find_package(Git REQUIRED)
  set(espeak_ng_SOURCE_DIR ${CMAKE_BINARY_DIR}/_deps/espeak_ng-src)
  set(espeak_ng_BINARY_DIR ${CMAKE_BINARY_DIR}/_deps/espeak_ng-build)

  if(NOT EXISTS ${espeak_ng_SOURCE_DIR}/.git)
    message(STATUS "Fetching espeak-ng ${espeak_ng_GIT_COMMIT} from ${espeak_ng_GIT_REPOSITORY}")
    file(MAKE_DIRECTORY ${espeak_ng_SOURCE_DIR})
    foreach(args
        "init;-q"
        "fetch;-q;--depth;1;${espeak_ng_GIT_REPOSITORY};${espeak_ng_GIT_COMMIT}"
        "checkout;-q;FETCH_HEAD")
      execute_process(
        COMMAND ${GIT_EXECUTABLE} ${args}
        WORKING_DIRECTORY ${espeak_ng_SOURCE_DIR}
        RESULT_VARIABLE rc)
      if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${args} failed for espeak-ng")
      endif()
    endforeach()
  endif()

  execute_process(
    COMMAND ${GIT_EXECUTABLE} rev-parse HEAD
    WORKING_DIRECTORY ${espeak_ng_SOURCE_DIR}
    OUTPUT_VARIABLE espeak_ng_head
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT espeak_ng_head STREQUAL espeak_ng_GIT_COMMIT)
    message(FATAL_ERROR "espeak-ng checkout is ${espeak_ng_head}, expected ${espeak_ng_GIT_COMMIT}")
  endif()
  message(STATUS "espeak-ng is downloaded to ${espeak_ng_SOURCE_DIR}")
  message(STATUS "espeak-ng binary dir is ${espeak_ng_BINARY_DIR}")

  if(BUILD_SHARED_LIBS)
    set(_build_shared_libs_bak ${BUILD_SHARED_LIBS})
    set(BUILD_SHARED_LIBS OFF)
  endif()

  add_subdirectory(${espeak_ng_SOURCE_DIR} ${espeak_ng_BINARY_DIR})

  if(_build_shared_libs_bak)
    set_target_properties(espeak-ng
      PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
    )
    set(BUILD_SHARED_LIBS ON)
  endif()

  set(espeak_ng_SOURCE_DIR ${espeak_ng_SOURCE_DIR} PARENT_SCOPE)

  if(WIN32 AND MSVC)
    target_compile_options(ucd PUBLIC
      /wd4309
    )

    target_compile_options(espeak-ng PUBLIC
      /wd4005
      /wd4018
      /wd4067
      /wd4068
      /wd4090
      /wd4101
      /wd4244
      /wd4267
      /wd4996
    )

    if(TARGET espeak-ng-bin)
      target_compile_options(espeak-ng-bin PRIVATE
        /wd4244
        /wd4024
        /wd4047
        /wd4067
        /wd4267
        /wd4996
      )
    endif()
  endif()

  if(UNIX AND NOT APPLE)
    target_compile_options(espeak-ng PRIVATE
      -Wno-unused-result
      -Wno-format-overflow
      -Wno-format-truncation
      -Wno-uninitialized
      -Wno-format
    )

    if(TARGET espeak-ng-bin)
      target_compile_options(espeak-ng-bin PRIVATE
        -Wno-unused-result
      )
    endif()
  endif()

  target_include_directories(espeak-ng
    INTERFACE
      ${espeak_ng_SOURCE_DIR}/src/include
      ${espeak_ng_SOURCE_DIR}/src/ucd-tools/src/include
  )

  if(NOT BUILD_SHARED_LIBS)
    install(TARGETS
      espeak-ng
      ucd
    DESTINATION lib)
  endif()
endfunction()

download_espeak_ng()
