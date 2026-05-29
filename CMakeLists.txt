cmake_minimum_required(VERSION 3.15)
project(cuda-kernel-performance-analyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT DEFINED LLVM_DIR AND DEFINED ENV{LLVM_DIR})
  set(LLVM_DIR $ENV{LLVM_DIR})
endif()
if(NOT DEFINED Clang_DIR AND DEFINED ENV{Clang_DIR})
  set(Clang_DIR $ENV{Clang_DIR})
endif()

set(_CKPA_LLVM_PREFIXES
  /opt/homebrew/opt/llvm
  /usr/local/opt/llvm
)
foreach(prefix IN LISTS _CKPA_LLVM_PREFIXES)
  if(NOT DEFINED LLVM_DIR AND EXISTS "${prefix}/lib/cmake/llvm/LLVMConfig.cmake")
    set(LLVM_DIR "${prefix}/lib/cmake/llvm")
  endif()
  if(NOT DEFINED Clang_DIR AND EXISTS "${prefix}/lib/cmake/clang/ClangConfig.cmake")
    set(Clang_DIR "${prefix}/lib/cmake/clang")
  endif()
  list(APPEND CMAKE_PREFIX_PATH "${prefix}")
endforeach()

find_package(LLVM REQUIRED CONFIG HINTS /usr/local/opt/llvm/lib/cmake/llvm /opt/homebrew/opt/llvm/lib/cmake/llvm)
find_package(Clang REQUIRED CONFIG HINTS /usr/local/opt/llvm/lib/cmake/clang /opt/homebrew/opt/llvm/lib/cmake/clang)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Found Clang ${Clang_PACKAGE_VERSION}")

if (NOT LLVM_FOUND)
  message(FATAL_ERROR "LLVM not found. Install LLVM/Clang and set LLVM_DIR to the LLVM CMake directory, or use Homebrew 'brew install llvm'.")
endif()
if (NOT Clang_FOUND)
  message(FATAL_ERROR "Clang not found. Install Clang and set Clang_DIR to the Clang CMake directory.")
endif()

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${CLANG_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/include)
add_definitions(${LLVM_DEFINITIONS})

set(CKPA_HEADERS
  include/ckpa/Analyzer.h
  include/ckpa/Diagnostic.h
  include/ckpa/KernelInfo.h
  include/ckpa/LaunchInfo.h
  include/ckpa/JsonReporter.h
  include/ckpa/TextReporter.h
  include/ckpa/Matchers.h
  include/ckpa/SourceUtils.h
)

set(CKPA_SOURCES
  src/Analyzer.cpp
  src/Diagnostic.cpp
  src/JsonReporter.cpp
  src/TextReporter.cpp
  src/Matchers.cpp
  src/SourceUtils.cpp
)

add_library(ckpa_lib STATIC ${CKPA_HEADERS} ${CKPA_SOURCES})

llvm_map_components_to_libnames(LLVM_LIBS
  support
  option
  frontendopenmp
)

set(CLANG_LIBS
  clangTooling
  clangToolingCore
  clangFrontend
  clangFrontendTool
  clangASTMatchers
  clangAST
  clangBasic
  clangLex
  clangSerialization
)

target_link_libraries(ckpa_lib PRIVATE ${LLVM_LIBS} ${CLANG_LIBS})

add_executable(ckpa src/main.cpp)
target_link_libraries(ckpa PRIVATE ckpa_lib)

enable_testing()
add_subdirectory(tests)
