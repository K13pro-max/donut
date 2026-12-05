cmake_minimum_required(VERSION 3.20)
project(donut C)

set(CMAKE_C_STANDARD 11)

add_executable(donut donut.c)

# Dodaj tę linijkę, aby podpiąć DirectX 11:
target_link_libraries(donut d3d11 d3dcompiler user32)
