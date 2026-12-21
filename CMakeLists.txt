cmake_minimum_required(VERSION 3.25)
project(gartic360 C CXX)

# Brokers MQTT publicos, separados por virgula. O jogo tenta na ordem; IP em texto nao precisa de DNS.
# O jogador NUNCA digita isso: vai fixo dentro do jogo. Confira o IP atual com: ping test.mosquitto.org
set(GARTIC_HOST "5.196.78.28,test.mosquitto.org,broker.hivemq.com" CACHE STRING "Brokers MQTT (ip ou nome, separados por virgula)")
set(GARTIC_PORT 1883 CACHE STRING "Porta MQTT (1883 e a padrao sem criptografia)")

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
    ${CL}/gartic_mqtt.cpp
    ${CL}/gartic_hub.cpp
    ${CL}/gartic_words.cpp
    ${CL}/gartic_client.cpp
    ${CL}/gartic_render.cpp
    ${CL}/gartic_app.cpp
    ${CL}/gartic_assets.cpp)
target_include_directories(gartic360 PRIVATE ${CL})
target_compile_definitions(gartic360 PRIVATE
    GARTIC_DEFAULT_HOST="${GARTIC_HOST}" GARTIC_DEFAULT_PORT=${GARTIC_PORT})
set_target_properties(gartic360 PROPERTIES CXX_STANDARD 17 CXX_EXTENSIONS ON)
xsdk_add_xex(gartic360 NAME "Gartic 360")
