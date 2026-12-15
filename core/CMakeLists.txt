project(flock_core CXX)

add_library(${PROJECT_NAME} SHARED)

target_sources(
        ${PROJECT_NAME} PRIVATE
        src/common.cpp
        src/memory/allocator.cpp
        src/collect/string.cpp
        src/app.cpp
        src/platform/sdl_window.cpp
        src/event/event.cpp
        src/file_system/path.cpp
        src/file_system/file.cpp
        src/file_system/directory.cpp
        src/debug/log.cpp
        src/time/time.cpp
        src/json/json.cpp
        src/serial/json/json_serial.cpp
        src/asset/loader.cpp
        src/random.cpp
        src/graphics/webgpu_renderer.cpp
        src/graphics/webgpu/webgpu.cpp
        src/graphics/graphics.cpp
        src/graphics/renderer.cpp
        src/ecs/ecs.cpp
        src/platform/sdl.cpp
        src/input/input.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(${PROJECT_NAME} PRIVATE FLK_SHARED_BUILD)

set(DAWN_FETCH_DEPENDENCIES ON CACHE BOOL "" FORCE)
set(DAWN_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_CMD_TOOLS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_IR_BINARY OFF CACHE BOOL "" FORCE)
set(DAWN_USE_GLFW OFF CACHE BOOL "" FORCE)

CPMAddPackage(
        NAME dawn
        GITHUB_REPOSITORY google/dawn
        GIT_TAG v20261120.121236
        GIT_SHALLOW TRUE
        GIT_SUBMODULES ""
)

CPMAddPackage("gh:libsdl-org/SDL#release-3.4.18")
CPMAddPackage("gh:tinyobjloader/tinyobjloader#release")
target_link_libraries(${PROJECT_NAME} PUBLIC SDL3::SDL3 stbi tinyobjloader_c dawn::webgpu_dawn)

set(SANITIZER OFF)
if (UNIX)
    target_compile_options(
            ${PROJECT_NAME} PRIVATE
            -Wall
            -Werror
    )

    if (SANITIZER)
        target_compile_options(${PROJECT_NAME} PUBLIC -fsanitize=address)
        target_link_options(${PROJECT_NAME} PUBLIC -fsanitize=address)
    endif ()
endif ()
