#include "Engine/Core/Application.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/RenderCommand.h"
#include "Engine/UI/ImGuiLayer.h"
#include "AssetManagerLayer.h"
#include "EditorLayer.h"
#include "ExampleLayer.h"
#include "Mesh3DLayer.h"
#include "PhysicsDemoLayer.h"
#include "SceneHierarchyLayer.h"

#include <exception>
#include <stdexcept>
#include <glad/gl.h>
#include <imgui.h>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
int RunSoftwareShowcase();
#endif

namespace Sandbox
{
    class StartupProbe final : public Engine::Layer
    {
    public:
        explicit StartupProbe(Engine::Application& app) : m_App(app) {}
        void OnUpdate(Engine::Timestep) override
        {
            if (++m_Frames < 6) return;
            const auto* data = ImGui::GetDrawData();
            if (!data || !data->Valid || data->TotalVtxCount == 0 || glGetError() != GL_NO_ERROR)
                throw std::runtime_error("Editor produced no UI geometry or reported an OpenGL error");
            std::cout << "Editor smoke test passed: " << data->TotalVtxCount << " UI vertices\n";
            m_App.Close();
        }
    private:
        Engine::Application& m_App;
        int m_Frames = 0;
    };

    class SandboxApp final : public Engine::Application
    {
    public:
        explicit SandboxApp(const char* demo)
            : Application("Sandbox")
        {
            const std::string choice(demo);
            if (choice == "mesh") PushLayer(std::make_unique<Mesh3DLayer>());
            else if (choice == "assets") PushLayer(std::make_unique<AssetManagerLayer>());
            else if (choice == "physics") PushLayer(std::make_unique<PhysicsDemoLayer>());
            else if (choice == "hierarchy") PushLayer(std::make_unique<SceneHierarchyLayer>());
            else if (choice == "example") PushLayer(std::make_unique<ExampleLayer>(*this));
            else PushLayer(std::make_unique<EditorLayer>());

            // Pushed as an overlay (see LayerStack/Layer.h, M2): must sit
            // above every other layer so it gets first refusal on events
            // (blocking mouse/keyboard input ImGui itself wants, per
            // ImGuiLayer::SetBlockEvents) before any game layer beneath it
            // sees them.
            Engine::Layer* imguiLayer = PushOverlay(std::make_unique<Engine::UI::ImGuiLayer>());
            SetImGuiLayer(imguiLayer);
            if (choice == "--smoke-test") PushOverlay(std::make_unique<StartupProbe>(*this));
        }
    };

} // namespace Sandbox

int main(int argc, char** argv)
{
    // The distributed executable can live in the repository root.
    // Resolve assets relative to the executable or the source tree.
    std::error_code pathError;
    const auto executableDir = std::filesystem::absolute(argv[0], pathError).parent_path();
    if (!pathError)
    {
        if (std::filesystem::exists(executableDir / "assets", pathError))
            std::filesystem::current_path(executableDir, pathError);
        else if (std::filesystem::exists(executableDir / "GameEngine/Sandbox/assets", pathError))
            std::filesystem::current_path(executableDir / "GameEngine/Sandbox", pathError);
    }
    Engine::Log::Init();
#ifdef _WIN32
    if (argc > 1 && std::string(argv[1]) == "--software")
        return RunSoftwareShowcase();
#endif
    try
    {
        Sandbox::SandboxApp app(argc > 1 ? argv[1] : "editor");

    // Deliberately NOT called from inside Application's constructor: doing
    // so would call real GL functions even when Application is constructed
    // with the headless NullWindow factory used by Tests/ (see
    // Tests/src/TestSupport/NullWindow.h), which never loads GL function
    // pointers at all - that would crash instead of skip. Only an app that
    // actually intends to render calls this, and only after its window
    // (and GL context) already exist.
        Engine::RenderCommand::Init();

        app.Run();

    }
    catch (const std::exception& error)
    {
        std::cerr << "Unable to start the showcase: " << error.what() << '\n';
#ifdef _WIN32
        if (argc == 1 || std::string(argv[1]) == "editor")
            return RunSoftwareShowcase();
#endif
        return 1;
    }

    return 0;
}
