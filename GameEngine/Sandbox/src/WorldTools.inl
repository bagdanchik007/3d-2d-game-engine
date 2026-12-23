        void AddTerrain()
        {
            const auto e = m_Scene.CreateEntity("Terrain");
            auto& r = m_Scene.GetRegistry();
            r.AddComponent<DemoAppearance>(e, Engine::Math::Vec3(0.30f, 0.53f, 0.29f));
            r.AddComponent<Engine::Scene::TerrainComponent>(e);
            m_SceneHierarchyPanel.SetSelectedEntity(e);
            SelectTool(5);
        }

        void AddLight()
        {
            const auto e = AddObject("Point Light", {0, 4, 0}, {0.25f, 0.25f, 0.25f}, {1, 0.8f, 0.4f});
            m_Scene.GetRegistry().AddComponent<Engine::Scene::LightComponent>(e);
            m_SceneHierarchyPanel.SetSelectedEntity(e);
        }

        void AddAvatar()
        {
            const auto root = m_Scene.CreateEntity("Avatar");
            const auto body = Engine::Math::Vec3(0.22f, 0.52f, 0.85f);
            auto part = [&](const char* name, Engine::Math::Vec3 pos, Engine::Math::Vec3 scale, Engine::Math::Vec3 color)
            { m_Scene.SetParent(AddObject(name, pos, scale, color), root); };
            part("Torso", {0, 1.25f, 0}, {0.8f, 0.9f, 0.4f}, body);
            part("Head", {0, 1.95f, 0}, {0.55f, 0.55f, 0.55f}, {0.88f, 0.66f, 0.47f});
            part("Left arm", {-0.57f, 1.25f, 0}, {0.26f, 0.9f, 0.34f}, body);
            part("Right arm", {0.57f, 1.25f, 0}, {0.26f, 0.9f, 0.34f}, body);
            part("Left leg", {-0.23f, 0.43f, 0}, {0.34f, 0.85f, 0.38f}, {0.15f, 0.19f, 0.28f});
            part("Right leg", {0.23f, 0.43f, 0}, {0.34f, 0.85f, 0.38f}, {0.15f, 0.19f, 0.28f});
            m_Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(root).Source = "rotate 0 1 0 20\n";
            m_SceneHierarchyPanel.SetSelectedEntity(root);
        }

        void AddLabel()
        {
            const auto e = m_Scene.CreateEntity("UI Label");
            m_Scene.GetRegistry().AddComponent<Engine::Scene::LabelComponent>(e);
            m_SceneHierarchyPanel.SetSelectedEntity(e);
        }

        void GroupSelected()
        {
            const auto selected = m_SceneHierarchyPanel.GetSelectedEntity();
            auto& r = m_Scene.GetRegistry();
            const auto group = m_Scene.CreateEntity("Group");
            if (r.IsValid(selected)) m_Scene.SetParent(selected, group);
            m_SceneHierarchyPanel.SetSelectedEntity(group);
        }

        void RunPreset(const std::string& action)
        {
            if (action == "cube")
            {
                const auto e = AddObject("Cube", {0, 1, 0}, {1, 1, 1}, {0.3f, 0.7f, 0.65f});
                m_SceneHierarchyPanel.SetSelectedEntity(e);
            }
            else if (action == "terrain") AddTerrain();
            else if (action == "light") AddLight();
            else if (action == "avatar") AddAvatar();
            else if (action == "label") AddLabel();
        }

        void AssignAsset(const std::string& path)
        {
            if (!path.empty() && path[0] == '@') { RunPreset(path.substr(1)); return; }
            const auto ext = std::filesystem::path(path).extension().string();
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") { ApplyTexture(path); return; }
            if (ext == ".obj") { PlaceMesh(path); return; }
            if (ext == ".wav")
            {
                auto& r = m_Scene.GetRegistry();
                auto e = m_SceneHierarchyPanel.GetSelectedEntity();
                if (!r.IsValid(e)) { e = m_Scene.CreateEntity("Audio"); m_SceneHierarchyPanel.SetSelectedEntity(e); }
                if (!r.HasComponent<Engine::Scene::AudioComponent>(e)) r.AddComponent<Engine::Scene::AudioComponent>(e);
                r.GetComponent<Engine::Scene::AudioComponent>(e).Path = path;
                m_Workspace.SetStatus("Audio assigned.");
            }
        }

        void DrawToolbox()
        {
            ImGui::Begin("Toolbox", nullptr, ImGuiWindowFlags_NoSavedSettings);
            const char* names[] = {"Cube", "Terrain", "Point Light", "Avatar", "UI Label"};
            const char* actions[] = {"cube", "terrain", "light", "avatar", "label"};
            for (int i = 0; i < 5; ++i)
            {
                if (ImGui::Button(names[i])) RunPreset(actions[i]);
                if (ImGui::BeginDragDropSource())
                {
                    const std::string payload = std::string("@") + actions[i];
                    ImGui::SetDragDropPayload("LEVEL_ASSET", payload.c_str(), payload.size() + 1);
                    ImGui::TextUnformatted(names[i]);
                    ImGui::EndDragDropSource();
                }
                if (i < 4) ImGui::SameLine();
            }
            ImGui::End();
        }

        void DrawTerrainTools()
        {
            ImGui::Begin("Terrain Editor", nullptr, ImGuiWindowFlags_NoSavedSettings);
            auto& r = m_Scene.GetRegistry();
            const auto e = m_SceneHierarchyPanel.GetSelectedEntity();
            if (!r.IsValid(e) || !r.HasComponent<Engine::Scene::TerrainComponent>(e))
                ImGui::TextDisabled("Select a terrain in the Outliner.");
            else
            {
                ImGui::SliderFloat("Local X", &m_BrushX, -8, 8);
                ImGui::SliderFloat("Local Z", &m_BrushZ, -8, 8);
                ImGui::SliderFloat("Radius", &m_BrushRadius, 1, 8);
                ImGui::SliderFloat("Strength", &m_BrushStrength, 0.1f, 3);
                auto& terrain = r.GetComponent<Engine::Scene::TerrainComponent>(e);
                if (ImGui::Button("Raise")) Engine::Scene::SculptTerrain(terrain, m_BrushX, m_BrushZ, m_BrushRadius, m_BrushStrength);
                ImGui::SameLine();
                if (ImGui::Button("Lower")) Engine::Scene::SculptTerrain(terrain, m_BrushX, m_BrushZ, m_BrushRadius, -m_BrushStrength);
                ImGui::SameLine();
                if (ImGui::Button("Flatten")) { terrain.Heights.fill(0); ++terrain.Revision; }
            }
            ImGui::End();
        }

        void BindMaterial(const DemoAppearance& material)
        {
            std::shared_ptr<Engine::Texture2D> texture;
            if (m_Workspace.IsOpen() && !material.TexturePath.empty())
            {
                const auto path = (m_Workspace.Root() / material.TexturePath).lexically_normal().string();
                auto it = m_TextureCache.find(path);
                if (it == m_TextureCache.end())
                {
                    try
                    {
                        const auto handle = Engine::AssetManager::LoadTexture2D(path);
                        texture = Engine::AssetManager::GetTexture2D(handle);
                    }
                    catch (const std::exception&) {}
                    it = m_TextureCache.emplace(path, texture).first;
                }
                texture = it->second;
            }
            m_Shader->SetInt("u_UseTexture", texture ? 1 : 0);
            m_Shader->SetInt("u_Texture", 0);
            if (texture) texture->Bind(0);
        }

        void RenderTerrain()
        {
            auto& r = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::TerrainComponent, Engine::Scene::TransformComponent, DemoAppearance> view(r);
            view.Each([&](Engine::ECS::Entity e, Engine::Scene::TerrainComponent& terrain, Engine::Scene::TransformComponent&, DemoAppearance& mat)
            {
                const auto id = r.GetComponent<Engine::Scene::IDComponent>(e).ID.Value();
                auto& cached = m_TerrainCache[id];
                if (!cached.Mesh || cached.Revision != terrain.Revision)
                {
                    auto data = Engine::Scene::BuildTerrainData(terrain);
                    cached.Mesh = std::make_shared<Engine::Mesh>(data.Vertices, data.Indices);
                    cached.Revision = terrain.Revision;
                }
                BindMaterial(mat);
                m_Shader->SetMat4("u_Model", m_Scene.GetWorldTransform(e));
                m_Shader->SetFloat3("u_Color", e == m_SceneHierarchyPanel.GetSelectedEntity()
                    ? Engine::Math::Vec3(1, 0.8f, 0.3f) : mat.Color);
                Engine::RenderCommand::DrawIndexed(cached.Mesh->GetVertexArray(), cached.Mesh->GetIndexCount());
            });
        }

        void BindLighting()
        {
            Engine::Math::Vec3 position{5, 10, 7}, color{2.5f, 2.5f, 2.5f};
            auto& r = m_Scene.GetRegistry();
            bool found = false;
            Engine::ECS::View<Engine::Scene::LightComponent, Engine::Scene::TransformComponent> lights(r);
            lights.Each([&](Engine::ECS::Entity e, Engine::Scene::LightComponent& light, Engine::Scene::TransformComponent&)
            {
                if (found) return;
                position = r.GetComponent<Engine::Scene::TransformComponent>(e).Position;
                color = light.Color * light.Intensity;
                found = true;
            });
            m_Shader->SetFloat3("u_LightPosition", position);
            m_Shader->SetFloat3("u_LightColor", color);
        }

        void ApplyTexture(const std::string& path)
        {
            auto& r = m_Scene.GetRegistry();
            const auto e = m_SceneHierarchyPanel.GetSelectedEntity();
            if (!r.IsValid(e) || !r.HasComponent<DemoAppearance>(e))
            { m_Workspace.SetStatus("Select an object with a material first."); return; }
            r.GetComponent<DemoAppearance>(e).TexturePath = path;
            m_Workspace.SetStatus("Texture assigned.");
        }
