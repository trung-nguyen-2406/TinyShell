cmake_minimum_required(VERSION 3.16)

project(TinyShell)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

set(TINYSHELL_SOURCES
    src/main.cpp
    src/Shell.cpp
    src/Command.cpp
    src/ProcessManager.cpp
)

add_executable(TinyShell ${TINYSHELL_SOURCES})
