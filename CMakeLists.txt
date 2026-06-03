cmake_minimum_required(VERSION 3.18)
project(DesktopCat)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

list(APPEND CMAKE_PREFIX_PATH "/usr/lib/x86_64-linux-gnu/cmake/Qt6")

find_package(Qt6 REQUIRED COMPONENTS Widgets)

option(USE_CUDA "Enable CUDA GPU frame effects" OFF)

set(SOURCES
    main.cpp
    src/scheduler_window.cpp
    src/cat_window.cpp
    src/tray_manager.cpp
    resources/app.qrc
)

if(USE_CUDA)
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
    list(APPEND SOURCES src/cuda_processor.cu)
    add_compile_definitions(USE_CUDA)
    message(STATUS "CUDA support: ON")
else()
    list(APPEND SOURCES src/cuda_processor_cpu.cpp)
    message(STATUS "CUDA support: OFF (CPU fallback)")
endif()

add_executable(DesktopCat ${SOURCES})
target_include_directories(DesktopCat PRIVATE src)
target_link_libraries(DesktopCat PRIVATE Qt6::Widgets)

if(USE_CUDA)
    target_link_libraries(DesktopCat PRIVATE CUDA::cudart)
    set_property(TARGET DesktopCat PROPERTY CUDA_STANDARD 17)
endif()
