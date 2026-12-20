cmake_minimum_required(VERSION 3.25)
project(gartic360 C CXX)

# IP do servidor (VPS). Troque aqui ou na tela de conexao do jogo.
set(GARTIC_HOST "192.168.0.10" CACHE STRING "IP padrao do servidor")
set(GARTIC_PORT 7777 CACHE STRING "Porta padrao do servidor")

add_executable(gartic360
    main.cpp
    client/gartic_client.cpp
    gartic_net.cpp
    gartic_render.cpp
    gartic_app.cpp
    gartic_assets.cpp)
target_include_directories(gartic360 PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/client)
target_compile_definitions(gartic360 PRIVATE
    GARTIC_DEFAULT_HOST="${GARTIC_HOST}" GARTIC_DEFAULT_PORT=${GARTIC_PORT})
set_target_properties(gartic360 PROPERTIES CXX_STANDARD 17 CXX_EXTENSIONS ON)
xsdk_add_xex(gartic360 NAME "Gartic 360")
