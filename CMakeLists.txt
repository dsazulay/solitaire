cmake_minimum_required(VERSION 3.23)
include(FetchContent)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(Solitaire VERSION 0.0.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 23)

if (NOT IS_DIRECTORY $ENV{VULKAN_SDK})
    message(WARNING "Vulkan SDK not detected, if installed please set VULKAN_SDK env var or manually provide libraries")
else()
    message(STATUS "Found Vulkan SDK in $ENV{VULKAN_SDK}")
endif()

# SDL3, Volk, VMA, glm and Slang are taken from the SDK
include_directories(SYSTEM $ENV{VULKAN_SDK}/include)
include_directories(external/imgui)
include_directories(SYSTEM external/ktx/include)
include_directories(SYSTEM external/ktx/other_include)

# glm
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.2
    GIT_SHALLOW TRUE
    FIND_PACKAGE_ARGS
)
FetchContent_MakeAvailable(glm)

# ktx
set(KTX_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/ktx)
set(KTX_SOURCES
    ${KTX_DIR}/lib/texture.c
    ${KTX_DIR}/lib/hashlist.c
    ${KTX_DIR}/lib/checkheader.c
    ${KTX_DIR}/lib/swap.c
    ${KTX_DIR}/lib/memstream.c
    ${KTX_DIR}/lib/filestream.c
    ${KTX_DIR}/lib/vkloader.c)
add_library(ktx STATIC ${KTX_SOURCES})

find_library(Slang_LIBRARY NAMES slang slang-compiler HINTS "$ENV{VULKAN_SDK}/lib" REQUIRED)

find_library(SDL_LIBRARY NAMES SDL3 HINTS "$ENV{VULKAN_SDK}/lib" REQUIRED)

# ImGui
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/imgui_impl_vulkan.cpp)
add_library(imgui STATIC ${IMGUI_SOURCES})

target_compile_definitions(imgui PRIVATE IMGUI_IMPL_VULKAN_NO_PROTOTYPES)
target_link_libraries(imgui PUBLIC ${SDL_LIBRARY})

# stb_image
add_subdirectory(external/stb_image)

# tiny_obj_loader
add_subdirectory(external/tiny_obj_loader)

# doctest
add_subdirectory(external/doctest)

# Sources
file(GLOB_RECURSE FILE_SOURCES RELATIVE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
)

add_executable(Solitaire "${FILE_SOURCES}")

target_link_libraries(Solitaire ${SDL_LIBRARY} glm imgui stb_image tiny_obj_loader
    doctest ktx ${Slang_LIBRARY})

target_compile_options(Solitaire PRIVATE -Wall -Wextra -Wshadow -pedantic -g)
target_compile_definitions(Solitaire PRIVATE VK_NO_PROTOTYPES)
target_compile_definitions(Solitaire PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)
target_compile_definitions(Solitaire PRIVATE $<$<CONFIG:Debug>:DEBUG>)

# Change output dir to bin
set_target_properties(Solitaire PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
