cmake_minimum_required(VERSION 3.16)
project(mssh LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
add_executable(mssh
    mssh.c
    alias/alias.c
    history/history.c
    linkedlist/linkedList.c
    linkedlist/listUtils.c
    pipes/pipes.c
    process/process.c
    tokenize/makeArgs.c
    utils/myUtils.c)
