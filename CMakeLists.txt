cmake_minimum_required(VERSION 3.21)
project(piercer_richpresence_gtavi CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(VICEHOOK_SDK "${CMAKE_SOURCE_DIR}/SDK" CACHE PATH "ViceHook SDK folder")
set(COMMON_DEFS NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)

add_library(piercer_richpresence_gtavi SHARED src/plugin.cpp)
set_target_properties(piercer_richpresence_gtavi PROPERTIES PREFIX "" SUFFIX ".asi")
target_include_directories(piercer_richpresence_gtavi PRIVATE "${VICEHOOK_SDK}/inc" src)
target_link_libraries(piercer_richpresence_gtavi PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib")
target_compile_definitions(piercer_richpresence_gtavi PRIVATE ${COMMON_DEFS})

add_executable(presence_test tests/presence_test.cpp)
target_include_directories(presence_test PRIVATE src)
target_compile_definitions(presence_test PRIVATE ${COMMON_DEFS})

add_executable(rpc_test tools/rpc_test.cpp)
target_include_directories(rpc_test PRIVATE src)
target_compile_definitions(rpc_test PRIVATE ${COMMON_DEFS})

add_executable(simulator tools/simulator.cpp)
target_include_directories(simulator PRIVATE src)
target_compile_definitions(simulator PRIVATE ${COMMON_DEFS})
