        void SelectTool(int tool) { m_Tool = tool; m_Drawer = true; }

        void TrackTransform(Engine::ECS::Entity entity, const Engine::Scene::TransformComponent& before)
        {
            if (m_Mode != Mode::Volume || m_ScriptPlaying || m_Playtest) return;
            auto& registry = m_Scene.GetRegistry();
            m_History.Record(registry.GetComponent<Engine::Scene::IDComponent>(entity).ID,
                before, registry.GetComponent<Engine::Scene::TransformComponent>(entity),
                ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsAnyItemActive());
        }

        void ApplyHistory(bool redo)
        {
            const auto entity = m_History.Apply(m_Scene, redo);
            if (entity.IsNull()) m_Workspace.SetStatus("No editable transform. Check object lock.");
            else
            {
                m_SceneHierarchyPanel.SetSelectedEntity(entity);
                m_Workspace.SetStatus(redo ? "Transform reapplied" : "Transform undone");
            }
        }

        void DrawMenus()
        {
            if (!ImGui::BeginMenuBar()) return;
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New Project", "Ctrl+N")) m_Workspace.RequestAction(0);
                if (ImGui::MenuItem("Open Project", "Ctrl+O")) m_Workspace.RequestAction(1);
                if (ImGui::MenuItem("Save Project", "Ctrl+S", false, m_Workspace.IsOpen())) m_Workspace.RequestAction(2);
                if (ImGui::MenuItem("Save Project As...", "Ctrl+Shift+S", false, m_Workspace.IsOpen())) m_Workspace.RequestAction(4);
                if (ImGui::MenuItem("Close Project", nullptr, false, m_Workspace.IsOpen())) m_Workspace.RequestAction(3);
                ImGui::EndMenu();
            }
            const bool editing = !m_Workspace.SceneChangePending() && m_Mode == Mode::Volume && !m_ScriptPlaying && !m_Playtest;
            if (ImGui::BeginMenu("Edit", editing))
            {
                if (ImGui::MenuItem("Undo transform", "Ctrl+Z", false, m_History.CanUndo())) ApplyHistory(false);
                if (ImGui::MenuItem("Redo transform", "Ctrl+Y", false, m_History.CanRedo())) ApplyHistory(true);
                ImGui::EndMenu();
            }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                (!ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsAnyItemActive()))
                m_History.EndGesture();
            if (editing && ImGui::GetIO().KeyCtrl && !ImGui::GetIO().WantTextInput &&
                !ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
            {
                if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) ApplyHistory(ImGui::GetIO().KeyShift);
                else if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) ApplyHistory(true);
            }
            if (ImGui::BeginMenu("View"))
            {
                if (ImGui::MenuItem("Content Drawer", nullptr, m_Drawer)) m_Drawer = !m_Drawer;
                if (ImGui::MenuItem("Expand Drawer", nullptr, m_Expanded)) { m_Expanded = !m_Expanded; m_Drawer = true; }
                if (ImGui::MenuItem("Reset Camera"))
                {
                    auto& camera = m_CameraController.GetCamera();
                    camera.SetPosition({4.5f, 3.3f, 6.5f});
                    camera.SetYawPitch(Engine::Math::Radians(-34.0f), Engine::Math::Radians(-24.0f));
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Tools"))
            {
                if (ImGui::MenuItem("Content Browser")) SelectTool(2);
                if (ImGui::MenuItem("Script Editor")) SelectTool(3);
                if (ImGui::MenuItem("Blueprint Graph")) SelectTool(4);
                if (ImGui::MenuItem("Profiler")) SelectTool(0);
                if (ImGui::MenuItem("Console")) SelectTool(1);
                if (ImGui::MenuItem("Terrain Editor")) SelectTool(5);
                if (ImGui::MenuItem("Extensions")) SelectTool(6);
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        void DrawViewportTools()
        {
            if (m_Mode == Mode::Physics) { ImGui::TextDisabled("Physics demo | Select only"); return; }
            const char* names[] = {"Select", "Move", "Rotate", "Scale"};
            for (int i = 0; i < 4; ++i)
            {
                if (i) ImGui::SameLine();
                const bool active = i == m_ViewportTool;
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.30f, 0.68f, 1));
                if (ImGui::Button(names[i])) m_ViewportTool = i;
                if (active) ImGui::PopStyleColor();
            }
            ImGui::SameLine();
            const char* devices[] = {"Free", "Desktop 16:9", "Tablet 4:3", "Phone 9:19.5"};
            ImGui::SetNextItemWidth(145);
            ImGui::Combo("##Device", &m_Device, devices, 4);
            if (m_ViewportTool)
            {
                ImGui::SameLine(); ImGui::TextDisabled(" | Axis");
                for (int i = 0; i < 3; ++i)
                {
                    ImGui::SameLine();
                    if (ImGui::RadioButton(i == 0 ? "X" : i == 1 ? "Y" : "Z", m_Axis == i)) m_Axis = i;
                }
                ImGui::SameLine(); ImGui::TextDisabled("Drag in viewport");
            }
        }

        void PickObject()
        {
            if ((m_Mode != Mode::Physics && m_ViewportTool != 0) || !m_ViewportPanel.IsHovered() ||
                !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) return;
            const auto a = m_ViewportPanel.ImageMin(), b = m_ViewportPanel.ImageMax();
            const auto mouse = ImGui::GetMousePos();
            if (mouse.x < a.x || mouse.x >= b.x || mouse.y < a.y || mouse.y >= b.y) return;
            const auto ray = Engine::Editor::PickSegment::FromViewport(
                m_CameraController.GetCamera().GetViewProjectionMatrix().Inverse(),
                (mouse.x - a.x) / (b.x - a.x), (mouse.y - a.y) / (b.y - a.y));
            auto& registry = m_Scene.GetRegistry();
            auto selected = Engine::ECS::NullEntity;
            float nearest = 2.0f;
            Engine::ECS::View<DemoAppearance> objects(registry);
            objects.Each([&](Engine::ECS::Entity e, DemoAppearance&)
            {
                auto mesh = m_CubeMesh;
                if (registry.HasComponent<Engine::Scene::TerrainComponent>(e))
                {
                    const auto id = registry.GetComponent<Engine::Scene::IDComponent>(e).ID.Value();
                    const auto it = m_TerrainCache.find(id);
                    if (it == m_TerrainCache.end()) return;
                    mesh = it->second.Mesh;
                }
                else if (registry.HasComponent<Engine::Scene::MeshComponent>(e))
                    mesh = MeshForPath(registry.GetComponent<Engine::Scene::MeshComponent>(e).AssetPath);
                if (mesh && ray.Hit(m_Scene.GetWorldTransform(e), mesh->Positions(), mesh->Indices(), nearest))
                    selected = e;
            });
            m_SceneHierarchyPanel.SetSelectedEntity(selected);
        }

        void ApplyViewportDrag()
        {
            using namespace Engine::Math;
            const auto entity = m_SceneHierarchyPanel.GetSelectedEntity();
            auto& registry = m_Scene.GetRegistry();
            const auto a = m_ViewportPanel.ImageMin(), b = m_ViewportPanel.ImageMax();
            const auto mouse = ImGui::GetMousePos();
            const bool inside = m_ViewportPanel.IsHovered() && mouse.x >= a.x && mouse.x < b.x &&
                mouse.y >= a.y && mouse.y < b.y && !m_WasNavigating;
            const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
            if (clicked || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) m_DragEntity = Engine::ECS::NullEntity;
            if (!registry.IsValid(entity)) return;
            const auto world = m_Scene.GetWorldTransform(entity);
            const auto center = (world * Vec4(0, 0, 0, 1)).XYZ();
            auto& camera = m_CameraController.GetCamera();
            if (inside && !ImGui::GetIO().WantTextInput && !ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F, false))
            {
                const float extent = std::max({(world * Vec4(1,0,0,0)).XYZ().Length(),
                    (world * Vec4(0,1,0,0)).XYZ().Length(), (world * Vec4(0,0,1,0)).XYZ().Length()});
                camera.SetPosition(center - camera.GetForward() * std::max(2.0f, extent * 3.5f));
            }
            if (m_Mode != Mode::Volume || !m_ViewportTool || (registry.HasComponent<DemoAppearance>(entity) &&
                registry.GetComponent<DemoAppearance>(entity).Locked)) return;
            const auto vp = camera.GetViewProjectionMatrix();
            const auto clip = vp * Vec4(center, 1);
            if (clip.w <= 0.001f || std::abs(clip.z) > clip.w) return;
            const auto project = [&](const Vec4& p)
            {
                return ImVec2(a.x + (b.x - a.x) * (1 + p.x / p.w) * 0.5f,
                              a.y + (b.y - a.y) * (1 - p.y / p.w) * 0.5f);
            };
            const auto origin = project(clip);
            const auto parent = m_Scene.GetParent(entity);
            const auto basis = m_ViewportTool == 1 ?
                (parent.IsNull() ? Mat4::Identity() : m_Scene.GetWorldTransform(parent)) : world;
            const Vec3 axes[] = {{1,0,0}, {0,1,0}, {0,0,1}};
            const ImU32 colors[] = {IM_COL32(255,97,102,255), IM_COL32(85,231,154,255), IM_COL32(95,174,255,255)};
            const char* labels[] = {"X", "Y", "Z"};
            auto* draw = ImGui::GetForegroundDrawList();
            draw->PushClipRect({a.x,a.y}, {b.x,b.y}, true);
            if (inside && clicked)
            {
                m_DragEntity = entity;
                m_DragDirection = {1, -1};
            }
            for (int i = 0; i < 3; ++i)
            {
                const auto point = clip + vp * (basis * Vec4(axes[i], 0)) * 0.1f;
                if (point.w <= 0.001f) continue;
                const auto screen = project(point);
                const float dx = screen.x - origin.x, dy = screen.y - origin.y;
                const float length = std::sqrt(dx * dx + dy * dy);
                if (length < 0.001f) continue;
                const ImVec2 dir{dx / length, dy / length};
                const ImVec2 tip{origin.x + 58 * dir.x, origin.y + 58 * dir.y};
                const bool hover = inside && std::hypot(mouse.x - tip.x, mouse.y - tip.y) < 13.0f;
                if (hover && clicked) { m_Axis = i; m_DragDirection = dir; }
                draw->AddLine(origin, tip, colors[i], i == m_Axis ? 4.0f : 2.0f);
                draw->AddCircleFilled(tip, hover ? 12.0f : 9.0f, colors[i]);
                draw->AddText({tip.x - 4, tip.y - 7}, IM_COL32(12,18,28,255), labels[i]);
            }
            draw->PopClipRect();
            if (!inside || clicked || m_DragEntity != entity ||
                !ImGui::IsMouseDragging(ImGuiMouseButton_Left, 1.0f)) return;
            auto& t = registry.GetComponent<Engine::Scene::TransformComponent>(entity);
            const auto before = t;
            const auto delta = ImGui::GetIO().MouseDelta;
            const float amount = (delta.x * m_DragDirection.x + delta.y * m_DragDirection.y) * 0.01f;
            Engine::Math::Vec3 axis{0, 0, 0};
            if (m_Axis == 0) axis.x = 1.0f;
            else if (m_Axis == 1) axis.y = 1.0f;
            else axis.z = 1.0f;
            if (m_ViewportTool == 1) t.Position += axis * amount;
            if (m_ViewportTool == 2)
                t.Rotation = (t.Rotation * Engine::Math::Quaternion::FromAxisAngle(axis, amount)).Normalized();
            if (m_ViewportTool == 3)
            {
                float& scale = m_Axis == 0 ? t.Scale.x : m_Axis == 1 ? t.Scale.y : t.Scale.z;
                scale = std::clamp(scale + amount, 0.01f, 1000.0f);
            }
            TrackTransform(entity, before);
        }

        std::shared_ptr<Engine::Mesh> MeshForPath(const std::string& relative)
        {
            if (!m_Workspace.IsOpen()) return nullptr;
            const auto path = (m_Workspace.Root() / relative).lexically_normal().string();
            auto it = m_MeshCache.find(path);
            if (it != m_MeshCache.end()) return it->second;
            const auto handle = Engine::AssetManager::LoadMesh(path);
            return m_MeshCache.emplace(path, Engine::AssetManager::GetMesh(handle)).first->second;
        }

        void PlaceMesh(const std::string& relative)
        {
            if (!MeshForPath(relative)) { m_Workspace.SetStatus("Mesh could not be loaded."); return; }
            const auto name = std::filesystem::path(relative).stem().string();
            const auto entity = m_Scene.CreateEntity(name);
            auto& registry = m_Scene.GetRegistry();
            registry.AddComponent<DemoAppearance>(entity);
            registry.AddComponent<Engine::Scene::MeshComponent>(entity).AssetPath = relative;
            m_SceneHierarchyPanel.SetSelectedEntity(entity);
            m_Workspace.SetStatus("Mesh added to level.");
        }

        void DrawDrawerTabs()
        {
            const char* labels[] = {"Profiler", "Console", "Content Browser", "Script Editor", "Blueprints", "Terrain", "Extensions", "Toolbox"};
            for (int i = 0; i < 8; ++i)
            {
                if (i) ImGui::SameLine();
                const bool active = m_Drawer && m_Tool == i;
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.30f, 0.68f, 1));
                if (ImGui::Button(labels[i])) { if (active) m_Drawer = false; else SelectTool(i); }
                if (active) ImGui::PopStyleColor();
            }
            ImGui::SameLine();
            if (ImGui::SmallButton(m_Expanded ? "Shrink" : "Expand")) { m_Expanded = !m_Expanded; m_Drawer = true; }
        }

        void DrawModernEditor()
        {
            if (!m_Styled) { ConfigureStyle(); m_Styled = true; }
            const auto* viewport = ImGui::GetMainViewport();
            const float x = viewport->WorkPos.x, y = viewport->WorkPos.y;
            const float w = viewport->WorkSize.x, h = viewport->WorkSize.y;
            const float top = 140, tabs = 46, viewportTools = 42;
            const float drawer = m_Drawer ? (m_Expanded ? h * 0.48f : std::min(205.0f, h * 0.30f)) : 0;
            const float middle = std::max(80.0f, h - top - tabs - drawer);
            const float left = std::min(245.0f, w * 0.20f);
            const float right = std::min(320.0f, w * 0.26f);
            const float center = std::max(80.0f, w - left - right);
            Place(x, y, w, top);
            ImGui::Begin("Editor Header", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_MenuBar |
                ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawMenus(); ImGui::EndDisabled();
            ImGui::TextColored(ImVec4(0.65f, 0.61f, 1, 1), "ENGINE LAB");
            ImGui::SameLine();
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawMainTabs(); ImGui::EndDisabled();
            ImGui::Separator();
            if (!m_ScriptPlaying && !m_Playtest) m_Workspace.DrawToolbar(m_Scene);
            else ImGui::TextDisabled("Project editing paused");
            if (m_Workspace.TakeSceneChanged())
            {
                m_History.Clear();
                m_Runtime.clear(); m_ScriptPlaying = false; m_Bodies.clear();
                m_World = std::make_unique<Engine::Physics::PhysicsWorld>();
                m_Mode = Mode::Volume; m_Playing = false;
                m_Blueprints.Clear(); m_MeshCache.clear(); m_TerrainCache.clear(); m_TextureCache.clear();
                m_SceneHierarchyPanel.SetContext(&m_Scene);
                m_InspectorPanel.SetContext(&m_Scene);
                if (!m_Workspace.IsOpen()) ResetScene();
                else
                {
                    auto& camera = m_CameraController.GetCamera();
                    camera.SetPosition({4.5f, 3.3f, 6.5f});
                    camera.SetYawPitch(Engine::Math::Radians(-34.0f), Engine::Math::Radians(-24.0f));
                }
            }
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest);
            if (m_MainTab == 0)
            {
            ImGui::BeginDisabled(m_Workspace.IsOpen());
            ModeButton("3D Scene", Mode::Volume); ImGui::SameLine();
            ModeButton("Physics", Mode::Physics);
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (m_Mode == Mode::Physics)
            {
                if (ImGui::Button(m_Playing ? "Pause" : "Play")) m_Playing = !m_Playing;
                ImGui::SameLine();
            }
            if (!m_Workspace.IsOpen() && ImGui::Button("Reset Scene")) ResetScene();
            ImGui::SameLine();
            if (ImGui::Button("Add...")) ImGui::OpenPopup("Add Objects");
            if (ImGui::BeginPopup("Add Objects"))
            {
                if (ImGui::MenuItem("Terrain")) AddTerrain();
                if (ImGui::MenuItem("Point Light")) AddLight();
                if (ImGui::MenuItem("Avatar")) AddAvatar();
                if (ImGui::MenuItem("UI Label")) AddLabel();
                if (ImGui::MenuItem("Group Selection")) GroupSelected();
                ImGui::EndPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Add Cube"))
            {
                const auto entity = AddObject("New Object", {0, 1.5f, 0}, {0.6f, 0.6f, 0.6f}, {0.98f, 0.66f, 0.25f});
                m_SceneHierarchyPanel.SetSelectedEntity(entity);
                if (m_Mode == Mode::Physics)
                {
                    Engine::Physics::RigidBodyDef body;
                    body.Position = {0, 1.5f, 0}; body.HalfExtents = {0.3f, 0.3f, 0.3f};
                    m_Bodies.emplace_back(entity, m_World->CreateBody(body));
                }
            }
            }
            else DrawContextActions();
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled((m_ScriptPlaying && !m_Playtest) || (m_Mode == Mode::Physics && !m_Playtest));
            if (ImGui::Button(m_Playtest ? "Stop Playtest" : "Playtest"))
            { if (m_Playtest) EndPlaytest(); else BeginPlaytest(); }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(m_Playtest);
            if (ImGui::Button(m_ScriptPlaying ? "Stop Scripts" : "Run Scripts"))
            { if (m_ScriptPlaying) StopScripts(); else StartScripts(); }
            ImGui::EndDisabled();
            ImGui::SameLine(); ImGui::TextDisabled("%s", m_Workspace.Status().c_str());
            ImGui::End();

            Place(x, y + top, left, middle);
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); m_SceneHierarchyPanel.OnImGuiRender(); ImGui::EndDisabled();
            Place(x + left, y + top, center, viewportTools);
            ImGui::Begin("Viewport Tools", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawViewportTools(); ImGui::EndDisabled(); ImGui::End();
            const float availableH = std::max(38.0f, middle - viewportTools);
            float viewW = center, viewH = availableH;
            if (m_Device)
            {
                const float aspect = m_Device == 1 ? 16.0f / 9 : m_Device == 2 ? 4.0f / 3 : 9.0f / 19.5f;
                if (viewW / viewH > aspect) viewW = viewH * aspect; else viewH = viewW / aspect;
                Place(x + left, y + top + viewportTools, center, availableH);
                ImGui::Begin("Device Frame", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
                ImGui::End();
            }
            Place(x + left + (center - viewW) * 0.5f, y + top + viewportTools + (availableH - viewH) * 0.5f, viewW, viewH);
            m_ViewportPanel.OnImGuiRender();
            if (!m_Playtest && !m_ScriptPlaying)
            {
                const auto dropped = m_ViewportPanel.TakeDroppedAsset();
                if (!dropped.empty()) AssignAsset(dropped);
                PickObject();
                ApplyViewportDrag();
            }
            if (m_Playtest)
            {
                const auto a = m_ViewportPanel.ImageMin(), b = m_ViewportPanel.ImageMax();
                DrawLevelLabels(ImVec2(a.x, a.y), ImVec2(b.x, b.y));
            }
            Place(x + left + center, y + top, right, middle);
            ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawInspector(); ImGui::EndDisabled();
            Place(x, y + top + middle, w, tabs);
            ImGui::Begin("Content Drawer Tabs", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
            DrawDrawerTabs(); ImGui::End();
            if (!m_Drawer) return;
            Place(x, y + top + middle + tabs, w, drawer);
            if (m_Tool == 0) m_ProfilerPanel.OnImGuiRender();
            else if (m_Tool == 1) m_ConsolePanel.OnImGuiRender();
            else if (m_Tool == 2)
                m_ContentBrowser.Draw(m_Workspace.IsOpen() ? m_Workspace.Root() : std::filesystem::current_path() / "assets",
                    m_Workspace.IsOpen() && !m_ScriptPlaying && !m_Playtest,
                    [this](const std::string& path) { PlaceMesh(path); },
                    [this](const std::string& path) { AssignAsset(path); });
            else if (m_Tool == 7) { ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawToolbox(); ImGui::EndDisabled(); }
            else if (m_Tool == 5) { ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest); DrawTerrainTools(); ImGui::EndDisabled(); }
            else if (m_Tool == 6)
            {
                ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest);
                m_Extensions.Draw(m_Workspace.IsOpen() ? m_Workspace.Root() : std::filesystem::path{},
                    [this](const std::string& action) { RunPreset(action); });
                ImGui::EndDisabled();
            }
            else
            {
                ImGui::BeginDisabled(m_ScriptPlaying || m_Playtest);
                if (m_Tool == 3) m_Workspace.DrawScript(m_Scene, m_SceneHierarchyPanel.GetSelectedEntity());
                else m_Blueprints.Draw(m_Scene, m_SceneHierarchyPanel.GetSelectedEntity(), m_Workspace);
                ImGui::EndDisabled();
            }
        }
