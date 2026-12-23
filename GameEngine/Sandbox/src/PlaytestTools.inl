        Engine::Scene::Scene CloneLevel()
        {
            using namespace Engine::Scene;
            Scene copy;
            auto& src = m_Scene.GetRegistry();
            auto& dst = copy.GetRegistry();
            std::unordered_map<uint64_t, Engine::ECS::Entity> mapping;
            Engine::ECS::View<IDComponent> entities(src);
            entities.Each([&](Engine::ECS::Entity e, IDComponent& id)
            {
                const auto n = copy.CreateEntity(src.GetComponent<TagComponent>(e).Name);
                mapping.emplace(id.ID.Value(), n);
                dst.GetComponent<TransformComponent>(n) = src.GetComponent<TransformComponent>(e);
                auto component = [&]<typename T>()
                { if (src.HasComponent<T>(e)) dst.AddComponent<T>(n, src.GetComponent<T>(e)); };
                component.template operator()<RenderableComponent>();
                component.template operator()<MeshComponent>();
                component.template operator()<ScriptComponent>();
                component.template operator()<TerrainComponent>();
                component.template operator()<LightComponent>();
                component.template operator()<AudioComponent>();
                component.template operator()<LabelComponent>();
            });
            entities.Each([&](Engine::ECS::Entity e, IDComponent& id)
            {
                const auto parent = m_Scene.GetParent(e);
                if (parent.IsNull()) return;
                const auto parentId = src.GetComponent<IDComponent>(parent).ID;
                copy.SetParent(mapping.at(id.ID.Value()), mapping.at(parentId.Value()));
            });
            return copy;
        }

        void BeginPlaytest()
        {
            if (m_Playtest) return;
            auto runtime = CloneLevel();
            m_EditScene = std::make_unique<Engine::Scene::Scene>(std::move(m_Scene));
            m_Scene = std::move(runtime);
            m_SceneHierarchyPanel.SetContext(&m_Scene);
            m_InspectorPanel.SetContext(&m_Scene);
            m_Playtest = true;
            m_Blueprints.Clear();
            auto& r = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::ScriptComponent> scripts(r);
            bool hasScripts = false;
            scripts.Each([&](Engine::ECS::Entity, Engine::Scene::ScriptComponent&) { hasScripts = true; });
            if (hasScripts) StartScripts();
            if (hasScripts && !m_ScriptPlaying)
            {
                const auto error = m_Workspace.Status();
                EndPlaytest();
                m_Workspace.SetStatus(error);
                return;
            }
            Engine::ECS::View<Engine::Scene::AudioComponent> sounds(r);
            sounds.Each([&](Engine::ECS::Entity, Engine::Scene::AudioComponent& audio)
            { if (audio.AutoPlay) PlayAudio(audio.Path); });
            m_Workspace.SetStatus("Playtest running");
        }

        void EndPlaytest()
        {
            if (!m_Playtest) return;
            if (m_ScriptPlaying) StopScripts();
            StopAudio();
            m_Scene = std::move(*m_EditScene);
            m_EditScene.reset();
            m_Playtest = false;
            m_SceneHierarchyPanel.SetContext(&m_Scene);
            m_InspectorPanel.SetContext(&m_Scene);
            m_TerrainCache.clear();
            m_Workspace.SetStatus("Playtest stopped. Editor scene restored.");
        }

        void DrawLevelLabels(ImVec2 min, ImVec2 max)
        {
            if (max.x <= min.x || max.y <= min.y) return;
            auto& r = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::LabelComponent> labels(r);
            labels.Each([&](Engine::ECS::Entity, Engine::Scene::LabelComponent& label)
            {
                const ImVec2 p(min.x + label.X * (max.x - min.x), min.y + label.Y * (max.y - min.y));
                const ImU32 color = ImGui::ColorConvertFloat4ToU32(ImVec4(label.Color.x, label.Color.y, label.Color.z, 1));
                auto* draw = ImGui::GetForegroundDrawList();
                draw->PushClipRect(min, max, true);
                draw->AddText(ImGui::GetFont(), label.Size, p, color, label.Text.c_str());
                draw->PopClipRect();
            });
        }

        void PlayAudio(const std::string& relative)
        {
#ifdef _WIN32
            if (!m_Workspace.IsOpen()) return;
            const auto path = (m_Workspace.Root() / relative).lexically_normal();
            if (path.extension() == ".wav")
                PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#else
            (void)relative;
#endif
        }

        void StopAudio()
        {
#ifdef _WIN32
            PlaySoundW(nullptr, nullptr, 0);
#endif
        }
