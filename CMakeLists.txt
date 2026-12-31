cmake_minimum_required(VERSION 3.20)
project(message-broker-demo CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# AMQP-CPP is fetched and built as part of our build (no system install)
include(FetchContent)
set(AMQPCPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(AMQPCPP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(AMQP-CPP_LINUX_TCP ON CACHE BOOL "" FORCE)
FetchContent_Declare(amqpcpp
  GIT_REPOSITORY https://github.com/CopernicaMarketingSoftware/AMQP-CPP.git
  GIT_TAG master
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(amqpcpp)

find_library(LIBEVENT_STATIC NAMES libevent.a REQUIRED)

add_executable(publisher src/publisher.cpp)
target_link_libraries(publisher PRIVATE amqpcpp ${LIBEVENT_STATIC})
target_compile_options(publisher PRIVATE -Wall -Wextra)

add_executable(consumer src/consumer.cpp)
target_link_libraries(consumer PRIVATE amqpcpp ${LIBEVENT_STATIC})
target_compile_options(consumer PRIVATE -Wall -Wextra)