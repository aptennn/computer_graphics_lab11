cmake_minimum_required(VERSION 3.28)

# Егор: настройка сборки и подключение SFML, OpenGL и GLEW.

# Локальный vcpkg подключается до project(), в том числе при Reload CMake в CLion.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND
   EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/vcpkg/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE
        "${CMAKE_CURRENT_SOURCE_DIR}/.deps/vcpkg/scripts/buildsystems/vcpkg.cmake"
        CACHE FILEPATH "vcpkg toolchain")
endif()

if(WIN32 AND NOT DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET x64-mingw-dynamic CACHE STRING "vcpkg target")
    set(VCPKG_HOST_TRIPLET x64-mingw-dynamic CACHE STRING "vcpkg host")
endif()
set(VCPKG_INSTALLED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg_installed"
    CACHE PATH "Project-local vcpkg packages")

project(lab11_graphics LANGUAGES CXX)

# macOS предоставляет OpenGL 2.1 legacy либо 3.2+ core, без compatibility 3.3.
option(LAB11_LEGACY_GL "Use OpenGL 2.1 / GLSL 1.20 without VAO" ${APPLE})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# FbGod, created: 14.12.2026
# Если на Mac библиотеки собраны локально, CLion найдёт их и без Homebrew.
if(APPLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/local/lib/libsfml-window-s.a")
    list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.deps/local")
    set(SFML_STATIC_LIBRARIES ON)
endif()

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Window System)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_executable(lab11_graphics
    main.cpp
    quadrilateral.cpp
    # FbGod, created: 14.12.2026
    fan.cpp
    shader_program.cpp
    pentagon.cpp
)
target_link_libraries(lab11_graphics PRIVATE SFML::Window SFML::System OpenGL::GL GLEW::GLEW)
if(LAB11_LEGACY_GL)
    target_compile_definitions(lab11_graphics PRIVATE LAB11_LEGACY_GL)
endif()
if(MINGW)
    target_compile_options(lab11_graphics PRIVATE -Wall -Wextra -Wpedantic)
    # Чтобы exe запускался и из Проводника, а не только с PATH от CLion.
    get_filename_component(MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(runtime libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        if(EXISTS "${MINGW_BIN}/${runtime}")
            add_custom_command(TARGET lab11_graphics POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_BIN}/${runtime}" "$<TARGET_FILE_DIR:lab11_graphics>"
            )
        endif()
    endforeach()
endif()

# Шейдеры доступны рядом с exe, независимо от рабочей папки запуска в CLion.
add_custom_target(lab11_shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:lab11_graphics>/shaders"
)
add_dependencies(lab11_graphics lab11_shaders)
