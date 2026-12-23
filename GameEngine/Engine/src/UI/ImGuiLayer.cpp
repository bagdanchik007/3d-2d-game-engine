#include "Engine/UI/ImGuiLayer.h"

#include "Engine/Core/Application.h"

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include <GLFW/glfw3.h>
#include <cstdlib>
#include <filesystem>

namespace Engine::UI
{
    void ImGuiLayer::OnAttach()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
#ifdef _WIN32
        if (const char* windows = std::getenv("WINDIR"))
        {
            const auto fonts = std::filesystem::path(windows) / "Fonts";
            std::error_code ec;
            const auto uiFont = fonts / "segoeui.ttf";
            if (std::filesystem::exists(uiFont, ec))
            {
                if (io.Fonts->AddFontFromFileTTF(uiFont.string().c_str(), 17.0f))
                {
                    const auto codeFont = fonts / "consola.ttf";
                    if (std::filesystem::exists(codeFont, ec))
                        io.Fonts->AddFontFromFileTTF(codeFont.string().c_str(), 16.0f);
                }
            }
        }
#endif

        ImGui::StyleColorsDark();

        auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow().GetNativeWindow());
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 330 core");
    }

    void ImGuiLayer::OnDetach()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void ImGuiLayer::OnEvent(Event& event)
    {
        if (!m_BlockEvents)
        {
            return;
        }

        const ImGuiIO& io = ImGui::GetIO();
        if (event.IsInCategory(EventCategoryMouse) && io.WantCaptureMouse)
        {
            event.Handled = true;
        }
        if (event.IsInCategory(EventCategoryKeyboard) && io.WantCaptureKeyboard)
        {
            event.Handled = true;
        }
    }

    void ImGuiLayer::OnImGuiFrameBegin()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void ImGuiLayer::OnImGuiFrameEnd()
    {
        ImGuiIO& io = ImGui::GetIO();
        const Window& window = Application::Get().GetWindow();
        io.DisplaySize = ImVec2(static_cast<float>(window.GetWidth()), static_cast<float>(window.GetHeight()));

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

} // namespace Engine::UI
