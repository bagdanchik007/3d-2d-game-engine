        struct RuntimeEntry
        {
            Engine::ECS::Entity Entity;
            Engine::Scene::TransformComponent Initial;
            std::vector<Engine::Scene::BehaviorCommand> Commands;
        };

        void StartScripts()
        {
            std::vector<RuntimeEntry> entries;
            auto& registry = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::ScriptComponent, Engine::Scene::TransformComponent> view(registry);
            bool valid = true;
            view.Each([&](Engine::ECS::Entity entity, Engine::Scene::ScriptComponent& script, Engine::Scene::TransformComponent& transform)
            {
                if (registry.HasComponent<DemoAppearance>(entity) && registry.GetComponent<DemoAppearance>(entity).Anchored) return;
                for (const auto& body : m_Bodies)
                {
                    if (body.first == entity)
                    {
                        valid = false;
                        m_Workspace.SetStatus("Transform scripts cannot run on physics bodies.");
                        return;
                    }
                }
                RuntimeEntry entry{entity, transform, {}};
                std::string error;
                if (!Engine::Scene::CompileBehavior(script.Source, entry.Commands, error))
                { valid = false; m_Workspace.SetStatus(error); }
                entries.push_back(std::move(entry));
            });
            if (!valid) return;
            if (entries.empty()) { m_Workspace.SetStatus("Attach a script in the Inspector first."); return; }
            m_Runtime = std::move(entries);
            m_ScriptTime = 0.0f;
            m_ScriptPlaying = true;
            m_Workspace.SetStatus("Scripts running");
        }

        void StopScripts()
        {
            auto& registry = m_Scene.GetRegistry();
            for (const auto& entry : m_Runtime)
                if (registry.IsValid(entry.Entity))
                    registry.GetComponent<Engine::Scene::TransformComponent>(entry.Entity) = entry.Initial;
            m_Runtime.clear();
            m_ScriptPlaying = false;
            m_Workspace.SetStatus("Scripts stopped");
        }

        void DrawInspector()
        {
            ImGui::Begin("Details");
            auto& registry = m_Scene.GetRegistry();
            const auto entity = m_SceneHierarchyPanel.GetSelectedEntity();
            if (!registry.IsValid(entity))
            { ImGui::TextDisabled("Select an object in the hierarchy."); ImGui::End(); return; }
            auto& tag = registry.GetComponent<Engine::Scene::TagComponent>(entity);
            std::array<char, 256> name{};
            std::memcpy(name.data(), tag.Name.data(), std::min(tag.Name.size(), name.size() - 1));
            if (ImGui::InputText("Name", name.data(), name.size())) tag.Name = name.data();
            auto& transform = registry.GetComponent<Engine::Scene::TransformComponent>(entity);
            const auto beforeEdit = transform;
            const bool locked = registry.HasComponent<DemoAppearance>(entity) && registry.GetComponent<DemoAppearance>(entity).Locked;
            ImGui::BeginDisabled(locked || m_Mode == Mode::Physics);
            if (ImGui::Button("Snap Position"))
            {
                transform.Position.x = std::round(transform.Position.x);
                transform.Position.y = std::round(transform.Position.y);
                transform.Position.z = std::round(transform.Position.z);
            }
            ImGui::SameLine();
            if (ImGui::Button("Reset Rotation")) transform.Rotation = {};
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::DragFloat3("Position", &transform.Position.x, 0.1f);
                auto [axis, angle] = transform.Rotation.ToAxisAngle();
                float degrees = Engine::Math::Degrees(angle);
                bool changed = ImGui::DragFloat3("Axis", &axis.x, 0.01f);
                changed |= ImGui::DragFloat("Angle", &degrees, 0.5f);
                if (changed && axis.LengthSquared() > 0.000001f)
                    transform.Rotation = Engine::Math::Quaternion::FromAxisAngle(axis, Engine::Math::Radians(degrees));
                ImGui::DragFloat3("Scale", &transform.Scale.x, 0.1f, 0.01f, 1000.0f);
            }
            ImGui::EndDisabled();
            TrackTransform(entity, beforeEdit);
            if (ImGui::BeginCombo("Parent", "Choose parent"))
            {
                if (ImGui::Selectable("Root")) m_Scene.SetParent(entity, Engine::ECS::NullEntity);
                Engine::ECS::View<Engine::Scene::IDComponent, Engine::Scene::TagComponent> parents(registry);
                parents.Each([&](Engine::ECS::Entity candidate, Engine::Scene::IDComponent& id, Engine::Scene::TagComponent& parentTag)
                {
                    if (candidate == entity) return;
                    ImGui::PushID(static_cast<int>(candidate.Index()));
                    if (ImGui::Selectable(parentTag.Name.c_str())) m_Scene.SetParent(entity, candidate);
                    ImGui::PopID();
                    (void)id;
                });
                ImGui::EndCombo();
            }
            if (ImGui::CollapsingHeader("Appearance", ImGuiTreeNodeFlags_DefaultOpen))
            {
                if (registry.HasComponent<DemoAppearance>(entity))
                {
                    auto& material = registry.GetComponent<DemoAppearance>(entity);
                    ImGui::ColorEdit3("Color", &material.Color.x);
                    ImGui::Checkbox("Locked", &material.Locked);
                    ImGui::Checkbox("Anchored", &material.Anchored);
                    if (!material.TexturePath.empty())
                    {
                        ImGui::TextWrapped("Texture: %s", material.TexturePath.c_str());
                        if (ImGui::SmallButton("Clear Texture")) material.TexturePath.clear();
                    }
                }
                else if (ImGui::Button("Add Cube Appearance"))
                    registry.AddComponent<DemoAppearance>(entity);
            }
            if (ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen))
            {
                if (!registry.HasComponent<Engine::Scene::ScriptComponent>(entity))
                {
                    if (ImGui::Button("Attach Script"))
                    {
                        registry.AddComponent<Engine::Scene::ScriptComponent>(entity);
                        m_Tool = 3; m_Drawer = true;
                    }
                }
                else
                {
                    if (ImGui::Button("Edit Script")) { m_Tool = 3; m_Drawer = true; }
                    ImGui::SameLine();
                    if (ImGui::Button("Blueprint")) { m_Tool = 4; m_Drawer = true; }
                    ImGui::SameLine();
                    if (ImGui::Button("Remove"))
                    {
                        m_Workspace.ForgetDraft(registry.GetComponent<Engine::Scene::IDComponent>(entity).ID.Value());
                        registry.RemoveComponent<Engine::Scene::ScriptComponent>(entity);
                    }
                }
            }
            if (registry.HasComponent<Engine::Scene::LightComponent>(entity))
            {
                auto& light = registry.GetComponent<Engine::Scene::LightComponent>(entity);
                ImGui::ColorEdit3("Light Color", &light.Color.x);
                ImGui::SliderFloat("Intensity", &light.Intensity, 0, 5);
            }
            if (registry.HasComponent<Engine::Scene::AudioComponent>(entity))
            {
                auto& audio = registry.GetComponent<Engine::Scene::AudioComponent>(entity);
                ImGui::TextWrapped("Audio: %s", audio.Path.c_str());
                ImGui::Checkbox("Play on start", &audio.AutoPlay);
                if (ImGui::SmallButton("Preview Audio")) PlayAudio(audio.Path);
                ImGui::SameLine();
                if (ImGui::SmallButton("Stop Audio")) StopAudio();
            }
            if (registry.HasComponent<Engine::Scene::LabelComponent>(entity))
            {
                auto& label = registry.GetComponent<Engine::Scene::LabelComponent>(entity);
                std::array<char, 256> text{};
                std::memcpy(text.data(), label.Text.data(), std::min(label.Text.size(), text.size() - 1));
                if (ImGui::InputText("Label Text", text.data(), text.size())) label.Text = text.data();
                ImGui::SliderFloat("Screen X", &label.X, 0, 1);
                ImGui::SliderFloat("Screen Y", &label.Y, 0, 1);
                ImGui::SliderFloat("Text Size", &label.Size, 12, 72);
                ImGui::ColorEdit3("Text Color", &label.Color.x);
            }
            ImGui::Separator();
            if (ImGui::Button("Duplicate"))
            {
                const auto transformCopy = transform;
                const auto color = registry.HasComponent<DemoAppearance>(entity)
                    ? registry.GetComponent<DemoAppearance>(entity).Color : Engine::Math::Vec3(0.3f, 0.7f, 0.65f);
                const bool hasScript = registry.HasComponent<Engine::Scene::ScriptComponent>(entity);
                const std::string source = hasScript ? registry.GetComponent<Engine::Scene::ScriptComponent>(entity).Source : "";
                const bool hasAppearance = registry.HasComponent<DemoAppearance>(entity);
                const auto materialCopy = registry.HasComponent<DemoAppearance>(entity)
                    ? registry.GetComponent<DemoAppearance>(entity) : DemoAppearance{};
                const auto terrainCopy = registry.HasComponent<Engine::Scene::TerrainComponent>(entity)
                    ? std::optional(registry.GetComponent<Engine::Scene::TerrainComponent>(entity)) : std::nullopt;
                const auto lightCopy = registry.HasComponent<Engine::Scene::LightComponent>(entity)
                    ? std::optional(registry.GetComponent<Engine::Scene::LightComponent>(entity)) : std::nullopt;
                const auto audioCopy = registry.HasComponent<Engine::Scene::AudioComponent>(entity)
                    ? std::optional(registry.GetComponent<Engine::Scene::AudioComponent>(entity)) : std::nullopt;
                const auto labelCopy = registry.HasComponent<Engine::Scene::LabelComponent>(entity)
                    ? std::optional(registry.GetComponent<Engine::Scene::LabelComponent>(entity)) : std::nullopt;
                const bool hasMesh = registry.HasComponent<Engine::Scene::MeshComponent>(entity);
                const std::string meshPath = hasMesh ? registry.GetComponent<Engine::Scene::MeshComponent>(entity).AssetPath : "";
                const std::string copyName = tag.Name + " Copy";
                const auto copy = AddObject(copyName.c_str(), transformCopy.Position + Engine::Math::Vec3(1, 0, 0),
                    transformCopy.Scale, color);
                registry.GetComponent<Engine::Scene::TransformComponent>(copy).Rotation = transformCopy.Rotation;
                if (hasAppearance) registry.GetComponent<DemoAppearance>(copy) = materialCopy;
                else registry.RemoveComponent<DemoAppearance>(copy);
                if (terrainCopy) registry.AddComponent<Engine::Scene::TerrainComponent>(copy, *terrainCopy);
                if (lightCopy) registry.AddComponent<Engine::Scene::LightComponent>(copy, *lightCopy);
                if (audioCopy) registry.AddComponent<Engine::Scene::AudioComponent>(copy, *audioCopy);
                if (labelCopy) registry.AddComponent<Engine::Scene::LabelComponent>(copy, *labelCopy);
                if (hasScript) registry.AddComponent<Engine::Scene::ScriptComponent>(copy).Source = source;
                if (hasMesh) registry.AddComponent<Engine::Scene::MeshComponent>(copy).AssetPath = meshPath;
                m_SceneHierarchyPanel.SetSelectedEntity(copy);
            }
            ImGui::SameLine();
            if (ImGui::Button("Delete")) ImGui::OpenPopup("Delete object?");
            if (ImGui::BeginPopupModal("Delete object?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("Delete this object and its children?");
                if (ImGui::Button("Delete"))
                {
                    m_Scene.DestroyEntity(entity);
                    m_SceneHierarchyPanel.SetSelectedEntity(Engine::ECS::NullEntity);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            ImGui::End();
        }
