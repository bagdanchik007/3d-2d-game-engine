find_package(Threads REQUIRED)

add_subdirectory(vendor/glad)
add_subdirectory(vendor/stb_image)
add_subdirectory(vendor/tinyobjloader)
add_subdirectory(vendor/imgui)

add_library(Engine STATIC
    src/Core/Log.cpp
    src/Core/Time.cpp
    src/Core/LayerStack.cpp
    src/Core/Application.cpp
    src/Core/Profiler.cpp
    src/Core/JobSystem.cpp
    src/Platform/GLFW/GlfwWindow.cpp
    src/Platform/GLFW/GlfwInput.cpp
    src/ECS/Registry.cpp
    src/Renderer/RenderCommand.cpp
    src/Scene/Terrain.cpp
    src/Renderer/Mesh.cpp
    src/Renderer/PerspectiveCameraController.cpp
    src/Assets/AssetManager.cpp
    src/Physics/PhysicsWorld.cpp
    src/Project/ProjectStore.cpp
    src/Scene/Scene.cpp
    src/Scene/BehaviorScript.cpp
    src/Scene/SceneSerializer.cpp
    src/UI/ImGuiLayer.cpp
    src/Editor/SceneHierarchyPanel.cpp
    src/Editor/InspectorPanel.cpp
    src/Editor/ViewportPanel.cpp
    src/Editor/ConsolePanel.cpp
    src/Editor/ProfilerPanel.cpp
    src/Editor/AssetBrowserPanel.cpp
    src/Platform/OpenGL/OpenGLContext.cpp
    src/Platform/OpenGL/OpenGLBuffer.cpp
    src/Platform/OpenGL/OpenGLVertexArray.cpp
    src/Platform/OpenGL/OpenGLShader.cpp
    src/Platform/OpenGL/OpenGLRendererAPI.cpp
    src/Platform/OpenGL/OpenGLTexture.cpp
    src/Platform/OpenGL/OpenGLFramebuffer.cpp
)

# PUBLIC: anything linking Engine (Sandbox, Tests) can #include "Engine/..."
# PRIVATE: Engine's own .cpp files use the same include root for symmetry.
target_include_directories(Engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# PUBLIC, not PRIVATE: Log.h's macros expand to spdlog::logger method calls
# at the *consumer's* call site (see the note in Log.h), so anything linking
# Engine needs spdlog's headers and link target transitively.
target_link_libraries(Engine
    PUBLIC
        spdlog::spdlog
    PRIVATE
        glfw
        glad
        stb_image
        tiny_obj_loader
        yaml-cpp::yaml-cpp
        imgui
        Threads::Threads
)

target_compile_definitions(Engine
    PUBLIC
        $<$<BOOL:${ENGINE_ENABLE_ASSERTS}>:ENGINE_ENABLE_ASSERTS>
    PRIVATE
        GLFW_INCLUDE_NONE
)

engine_set_warnings(Engine)
engine_enable_coverage(Engine)

set_target_properties(Engine PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
