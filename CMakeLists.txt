cmake_minimum_required(VERSION 3.25)
project(gartic360 C CXX)

# IP do servidor (VPS). Troque aqui ou na tela de conexao do jogo.
set(GARTIC_HOST "192.168.0.10" CACHE STRING "IP padrao do servidor")
set(GARTIC_PORT 7777 CACHE STRING "Porta padrao do servidor")

# Acha a pasta client/ com ou sem a pasta gartic360/ em volta
if(EXISTS "${CMAKE_SOURCE_DIR}/client/gartic_app.cpp")
    set(CL "${CMAKE_SOURCE_DIR}/client")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/gartic360/client/gartic_app.cpp")
    set(CL "${CMAKE_SOURCE_DIR}/gartic360/client")
else()
    message(FATAL_ERROR "Nao achei client/gartic_app.cpp nem gartic360/client/gartic_app.cpp")
endif()

add_executable(gartic360
    main.cpp
    ${CL}/gartic_net.cpp
    ${CL}/gartic_client.cpp
    ${CL}/gartic_render.cpp
    ${CL}/gartic_app.cpp
    ${CL}/gartic_assets.cpp)
target_include_directories(gartic360 PRIVATE ${CL})
target_compile_definitions(gartic360 PRIVATE
    GARTIC_DEFAULT_HOST="${GARTIC_HOST}" GARTIC_DEFAULT_PORT=${GARTIC_PORT})
set_target_properties(gartic360 PROPERTIES CXX_STANDARD 17 CXX_EXTENSIONS ON)
xsdk_add_xex(gartic360 NAME "Gartic 360")
