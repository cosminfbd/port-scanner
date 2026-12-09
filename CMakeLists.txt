cmake_minimum_required(VERSION 4.3)
project(Port_Scanner)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/boost")

find_package(Boost CONFIG REQUIRED COMPONENTS program_options)

add_executable(Port_Scanner main.cpp
        src/PortScanner.cpp
        src/PortScanner.h)

target_link_libraries(Port_Scanner PRIVATE Boost::program_options)