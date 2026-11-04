# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(blinky)

target_sources(app PRIVATE
        #src/main.c
        #src/sat_server.c
        #src/test_client.c
        #src/server_and_client.c
        #src/csp_posix_helper.c
        src/split_files/client.c
        src/split_files/server.c
        src/split_files/main.c
)