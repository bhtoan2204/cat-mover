cmake_minimum_required(VERSION 3.18)
project(DesktopCat VERSION 1.2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 QUIET COMPONENTS Widgets Network)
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

# Windows uses the built-in winmm PlaySound, which keeps the installer small
# (QtMultimedia drags in FFmpeg, ~25 MB). Elsewhere QtMultimedia is optional.
if(NOT WIN32)
    find_package(Qt6 QUIET COMPONENTS Multimedia)
endif()

option(USE_CUDA "Enable CUDA GPU frame effects" OFF)

set(SOURCES
    main.cpp
    src/scheduler_window.cpp
    src/cat_window.cpp
    src/cat_art.cpp
    src/app_settings.cpp
    src/settings_dialog.cpp
    src/tray_manager.cpp
    src/meow_player.cpp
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

if(WIN32)
    enable_language(RC)
    list(APPEND SOURCES resources/cat-mover.rc)
endif()

add_executable(DesktopCat WIN32 ${SOURCES})
set_target_properties(DesktopCat PROPERTIES OUTPUT_NAME "Cam")   # Cam.exe / Cam
target_include_directories(DesktopCat PRIVATE src)
target_link_libraries(DesktopCat PRIVATE Qt6::Widgets Qt6::Network)
if(WIN32)
    target_link_libraries(DesktopCat PRIVATE winmm)
endif()
if(Qt6Multimedia_FOUND)
    target_compile_definitions(DesktopCat PRIVATE HAVE_QT_MULTIMEDIA)
    target_link_libraries(DesktopCat PRIVATE Qt6::Multimedia)
    message(STATUS "Meow sound: QtMultimedia")
else()
    message(STATUS "Meow sound: external player fallback (install qt6-multimedia-dev for built-in audio)")
endif()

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

if(WIN32)
    # App-local VC++ runtime DLLs (~1 MB) instead of the 25 MB vc_redist.x64.exe installer.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    set(CMAKE_INSTALL_UCRT_LIBRARIES TRUE)
    include(InstallRequiredSystemLibraries)

    # Bundle Qt DLLs/plugins next to the exe (windeployqt) so the installer is self-contained.
    qt_generate_deploy_app_script(TARGET DesktopCat OUTPUT_SCRIPT DEPLOY_SCRIPT
        NO_UNSUPPORTED_PLATFORM_ERROR NO_TRANSLATIONS
        DEPLOY_TOOL_OPTIONS --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler --no-compiler-runtime
            --skip-plugin-types generic,networkinformation,iconengines
            --exclude-plugins qsvg,qico)
    install(SCRIPT ${DEPLOY_SCRIPT})
elseif(NOT APPLE)
    install(FILES packaging/cat-mover.desktop DESTINATION share/applications)
    install(FILES resources/cat-mover.png
            DESTINATION share/icons/hicolor/256x256/apps)
endif()

# Package with: cmake --build build --target package
#   Linux   -> .deb
#   Windows -> Setup.exe (NSIS; requires NSIS installed)
set(CPACK_PACKAGE_NAME "cat-mover")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "Cam")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Alarm app where a giant cat tells you to stop working")
if(WIN32)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Cam")
    set(CPACK_PACKAGE_FILE_NAME "Cam-Setup-${PROJECT_VERSION}")
    set(CPACK_PACKAGE_EXECUTABLES "Cam" "Cam")
    set(CPACK_NSIS_DISPLAY_NAME "Cam")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\Cam.exe")
    set(CPACK_NSIS_COMPRESSOR "/SOLID lzma")
    set(CPACK_NSIS_MODIFY_PATH OFF)
    # Updating: a newer Setup.exe installs over the old one in the same folder.
    # One constant registry key => every version shares a single "Cam" entry in
    # Apps & features (the default key contains the version number).
    set(CPACK_PACKAGE_VENDOR "Cam")
    set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "Cam")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL OFF)
    # Close a running Cam so its files can be replaced, and drop the version-named
    # entries that earlier installers (1.1.0 / 1.1.1) registered.
    set(CPACK_NSIS_EXTRA_PREINSTALL_COMMANDS "nsExec::Exec 'taskkill /F /IM Cam.exe'\n  DeleteRegKey SHCTX 'Software\\\\Microsoft\\\\Windows\\\\CurrentVersion\\\\Uninstall\\\\Cam 1.1.0'\n  DeleteRegKey SHCTX 'Software\\\\Microsoft\\\\Windows\\\\CurrentVersion\\\\Uninstall\\\\Cam 1.1.1'\n  DeleteRegKey SHCTX 'Software\\\\Humanity\\\\Cam 1.1.1'\n  DeleteRegKey SHCTX 'Software\\\\Humanity\\\\Cam 1.1.0'")
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "nsExec::Exec 'taskkill /F /IM Cam.exe'")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/resources/cat-mover.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/resources/cat-mover.ico")
    set(CPACK_NSIS_MENU_LINKS "bin/Cam.exe" "Cam")
else()
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
endif()
include(CPack)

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
        src/cat_art.cpp
        src/app_settings.cpp
        src/settings_dialog.cpp
        src/meow_player.cpp
        src/cuda_processor_cpu.cpp
        resources/app.qrc
    )
    target_include_directories(DesktopCatTests PRIVATE src)
    target_link_libraries(DesktopCatTests PRIVATE Qt6::Widgets Qt6::Network Qt6::Test)
    if(WIN32)
        target_link_libraries(DesktopCatTests PRIVATE winmm)
    endif()
    if(Qt6Multimedia_FOUND)
        target_compile_definitions(DesktopCatTests PRIVATE HAVE_QT_MULTIMEDIA)
        target_link_libraries(DesktopCatTests PRIVATE Qt6::Multimedia)
    endif()

    if(MSVC)
        target_compile_options(DesktopCatTests PRIVATE /W4)
    else()
        target_compile_options(DesktopCatTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME scheduler_tests COMMAND DesktopCatTests)
    set_tests_properties(scheduler_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;CAT_MOVER_MUTE=1")
endif()
