cmake_minimum_required(VERSION 3.18)
project(DesktopCat VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 QUIET COMPONENTS Widgets)
if(NOT Qt6_FOUND)
    message(FATAL_ERROR
        "Qt 6 development files were not found.\n"
        "\n"
        "Install Qt 6, then re-run CMake. On Ubuntu/Debian:\n"
        "  sudo apt update\n"
        "  sudo apt install build-essential cmake qt6-base-dev qt6-qpa-plugins\n"
        "\n"
        "If you installed Qt with the Qt Online Installer, pass its CMake prefix, for example:\n"
        "  cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64\n"
        "\n"
        "If you use vcpkg, pass the vcpkg toolchain or run:\n"
        "  make build VCPKG_ROOT=/path/to/vcpkg\n"
    )
endif()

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
    message(STATUS "CUDA support: ON")
else()
    list(APPEND SOURCES src/cuda_processor_cpu.cpp)
    message(STATUS "CUDA support: OFF (CPU fallback)")
endif()

add_executable(DesktopCat ${SOURCES})
target_include_directories(DesktopCat PRIVATE src)
target_link_libraries(DesktopCat PRIVATE Qt6::Widgets)

if(USE_CUDA)
    target_compile_definitions(DesktopCat PRIVATE USE_CUDA)
    target_link_libraries(DesktopCat PRIVATE CUDA::cudart)
    set_property(TARGET DesktopCat PROPERTY CUDA_STANDARD 17)
    set_property(TARGET DesktopCat PROPERTY CUDA_STANDARD_REQUIRED ON)
endif()

if(MSVC)
    target_compile_options(DesktopCat PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4>")
else()
    target_compile_options(DesktopCat PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>")
endif()

install(TARGETS DesktopCat RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(NOT Qt6Test_FOUND)
        message(FATAL_ERROR
            "Qt6::Test was not found. Install the Qt 6 development package "
            "or configure with -DBUILD_TESTING=OFF to build the app without tests."
        )
    endif()

    add_executable(DesktopCatTests
        tests/scheduler_tests.cpp
        src/scheduler_window.cpp
        src/cat_window.cpp
        src/cuda_processor_cpu.cpp
        resources/app.qrc
    )
    target_include_directories(DesktopCatTests PRIVATE src)
    target_link_libraries(DesktopCatTests PRIVATE Qt6::Widgets Qt6::Test)

    if(MSVC)
        target_compile_options(DesktopCatTests PRIVATE /W4)
    else()
        target_compile_options(DesktopCatTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME scheduler_tests COMMAND DesktopCatTests)
    set_tests_properties(scheduler_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
