
cmake_minimum_required(VERSION 3.26)

project(CornishRoom
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SDL3
find_package(SDL3 CONFIG REQUIRED)

# SDL3_image
find_package(SDL3_image CONFIG REQUIRED)

# Dear ImGui
set(IMGUI_DIR "${PROJECT_SOURCE_DIR}/external/imgui")

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp

    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(imgui PUBLIC
    SDL3::SDL3
)

# Все исходники движка и приложения
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

add_executable(CornishRoom
    ${ENGINE_SOURCES}
)

# Заголовочные файлы
target_include_directories(CornishRoom PRIVATE
    "${PROJECT_SOURCE_DIR}/include"
)

# Библиотеки
target_link_libraries(CornishRoom PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    imgui
)

# OpenGL для Windows
if(WIN32)
    target_link_libraries(CornishRoom PRIVATE
        opengl32
    )
endif()

# Предупреждения компилятора
if(MSVC)
    target_compile_options(CornishRoom PRIVATE
        /W4
    )
else()
    target_compile_options(CornishRoom PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Папка исполняемого файла
set_target_properties(CornishRoom PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin"
)
