cmake_minimum_required(VERSION 3.18)
project(RaytracingCUDA LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_ARCHITECTURES 75)

add_executable(raytracer_gpu
    main.cpp
    kernel.cu
)