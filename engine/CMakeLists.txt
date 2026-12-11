cmake_minimum_required(VERSION 3.24)

project(WillowVox LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WillowVox STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Logger.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/app/App.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/ecs/Position.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ecs/Rotation.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/events/EventListener.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/files/Files.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/files/JSON.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/input/Input.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/jobs/PriorityJobPool.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/AABB.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/PhysicsSystem.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Camera.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Material.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/MaterialLoader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Mesh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/ModelLoader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Renderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/RenderingHooks.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Shader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Texture.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/UniformBuffer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/VmaUsage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Window.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/scenes/SceneManager.cpp
)

target_include_directories(WillowVox PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(WillowVox PUBLIC
    $<$<CONFIG:Debug>:DEBUG_MODE>
    $<$<CONFIG:Release>:RELEASE_MODE>
)

target_precompile_headers(WillowVox PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/wv/pch.h)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules.cmake OPTIONAL)