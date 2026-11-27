project(flock_core CXX)

add_library(
        ${PROJECT_NAME} SHARED
        include/common.hpp
        src/common.cpp
        include/memory/allocator.hpp
        src/memory/allocator.cpp
        include/maybe.hpp
        include/collect/vec.hpp
        include/collect/string.hpp
        src/collect/string.cpp
        include/hash.hpp
        include/collect/hash_map.hpp
        include/ecs/storage.hpp
        include/ecs/registry.hpp
        src/ecs/registry.cpp
        include/ecs/schedule.hpp
        src/ecs/schedule.cpp
        include/ecs/world.hpp
        src/ecs/world.cpp
        include/app.hpp
        src/app.cpp
        include/platform/window.hpp
        include/platform/sdl_window.hpp
        src/platform/sdl_window.cpp
        include/event/event.hpp
        include/memory/ref.hpp
        src/event/event.cpp
        include/math/vector.hpp
        include/math/matrix.hpp
        include/math/math.hpp
        include/math/quaternion.hpp
        include/graphics/renderer.hpp
        include/math/color.hpp
        include/asset/asset.hpp
        include/file_system/path.hpp
        src/file_system/path.cpp
        include/collect/pair.hpp
        include/file_system/file.hpp
        src/file_system/file.cpp
        include/file_system/directory.hpp
        src/file_system/directory.cpp
        include/debug/print.hpp
        include/debug/log.hpp
        src/debug/log.cpp
        include/time/time.hpp
        src/time/time.cpp
        include/graphics/graphics.hpp
        include/json/json.hpp
        src/json/json.cpp
        include/serial/serial.hpp
        include/serial/json/json_serial.hpp
        src/serial/json/json_serial.cpp
        include/collect/array.hpp
        include/ecs/ecs_common.hpp
        include/ecs/ecs_graphics.hpp
        include/asset/loader.hpp
        src/asset/loader.cpp
        include/random.hpp
        src/random.cpp
        include/graphics/webgpu_renderer.hpp
        src/graphics/webgpu_renderer.cpp
        include/graphics/webgpu/webgpu.hpp
        src/graphics/webgpu/webgpu.cpp
        src/graphics/graphics.cpp
        src/graphics/renderer.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(${PROJECT_NAME} PUBLIC FLK_SHARED_BUILD)

set(DAWN_FETCH_DEPENDENCIES ON CACHE BOOL "" FORCE)
set(DAWN_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_CMD_TOOLS OFF CACHE BOOL "" FORCE)
set(TINT_BUILD_IR_BINARY OFF CACHE BOOL "" FORCE)
set(DAWN_USE_GLFW OFF CACHE BOOL "" FORCE)

CPMAddPackage("gh:libsdl-org/SDL#release-3.4.18")
CPMAddPackage("gh:tinyobjloader/tinyobjloader#release")
CPMAddPackage("gh:google/dawn#v20261120.121236")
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