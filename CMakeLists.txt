cmake_minimum_required(VERSION 3.22)

project(snake)

set(source_files hello.c test.c test.h)

add_executable(snake ${source_files})

target_compile_options(snake PRIVATE -Wall -Wextra)