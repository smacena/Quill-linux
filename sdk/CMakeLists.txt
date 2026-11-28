cmake_minimum_required(VERSION 3.21)

project(QuillSDK VERSION 0.1.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

option(QUILL_SDK_TESTS "Compila o host de teste do SDK e os testes" ON)

add_subdirectory(examples/hello)

if(QUILL_SDK_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
