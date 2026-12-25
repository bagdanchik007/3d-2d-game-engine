        void DrawMainTabs()
        {
            m_Extensions.Sync(m_Workspace.IsOpen() ? m_Workspace.Root() : std::filesystem::path{});
            if (m_MainTab >= 6 && static_cast<size_t>(m_MainTab - 6) >= m_Extensions.TabCount()) m_MainTab = 0;
            const char* tabs[] = {"Start", "Modell", "Avatar", "UI", "Skript", "Plugins"};
            for (int i = 0; i < 6; ++i)
            {
                if (i) ImGui::SameLine();
                const bool active = m_MainTab == i;
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.30f, 0.68f, 1));
                if (ImGui::Button(tabs[i])) m_MainTab = i;
                if (active) ImGui::PopStyleColor();
            }
            for (size_t i = 0; i < m_Extensions.TabCount(); ++i)
            {
                ImGui::SameLine(); ImGui::PushID(static_cast<int>(i));
                const bool active = m_MainTab == static_cast<int>(i) + 6;
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.30f, 0.68f, 1));
                if (ImGui::Button(m_Extensions.TabName(i).c_str())) m_MainTab = static_cast<int>(i) + 6;
                if (active) ImGui::PopStyleColor();
                ImGui::PopID();
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("+")) SelectTool(6);
        }

        void DrawContextActions()
        {
            auto& r = m_Scene.GetRegistry();
            const auto e = m_SceneHierarchyPanel.GetSelectedEntity();
            if (m_MainTab == 1)
            {
                ImGui::BeginDisabled(m_Mode == Mode::Physics);
                if (ImGui::Button("Move")) m_ViewportTool = 1;
                ImGui::SameLine(); if (ImGui::Button("Rotate")) m_ViewportTool = 2;
                ImGui::SameLine(); if (ImGui::Button("Scale")) m_ViewportTool = 3;
                ImGui::SameLine();
                if (ImGui::Button("Snap") && r.IsValid(e) &&
                    (!r.HasComponent<DemoAppearance>(e) || !r.GetComponent<DemoAppearance>(e).Locked))
                {
                    const auto before = r.GetComponent<Engine::Scene::TransformComponent>(e);
                    auto& p = r.GetComponent<Engine::Scene::TransformComponent>(e).Position;
                    p = {std::round(p.x), std::round(p.y), std::round(p.z)};
                    TrackTransform(e, before);
                }
                ImGui::EndDisabled();
                ImGui::SameLine(); if (ImGui::Button("Group")) GroupSelected();
            }
            else if (m_MainTab == 2)
            { if (ImGui::Button("Add Avatar")) AddAvatar(); }
            else if (m_MainTab == 3)
            { if (ImGui::Button("Add UI Label")) AddLabel(); }
            else if (m_MainTab == 4)
            {
                if (ImGui::Button("Script Editor")) SelectTool(3);
                ImGui::SameLine(); if (ImGui::Button("Blueprints")) SelectTool(4);
            }
            else if (m_MainTab == 5)
            { if (ImGui::Button("Manage Extensions")) SelectTool(6); }
            else if (m_MainTab >= 6)
            {
                const auto index = static_cast<size_t>(m_MainTab - 6);
                if (index < m_Extensions.TabCount() && ImGui::Button("Run Preset")) RunPreset(m_Extensions.TabAction(index));
            }
        }
