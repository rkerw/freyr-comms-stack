cmake_minimum_required(VERSION 3.20.0)

#TODO - uncomment in master branch
#include("../../settings.cmake")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(COMMS)

target_sources(app
        PRIVATE FILE_SET HEADERS BASE_DIRS include FILES
        include/freyr_libcsp.h

        PRIVATE
        src/api/freyr_libcsp.c
        src/csp/runtime.c
        src/link/uart_kiss.c
        src/main.c
        src/server/server.c
)

target_include_directories(app PRIVATE src)
