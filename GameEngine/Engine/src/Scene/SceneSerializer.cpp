#include "Engine/Scene/SceneSerializer.h"
#include "Engine/Scene/BehaviorScript.h"
#include <stdexcept>

#include "Engine/Core/Log.h"
#include "Engine/ECS/View.h"

#include <yaml-cpp/yaml.h>

#include <fstream>

namespace Engine::Scene
{
    namespace
    {
        YAML::Emitter& operator<<(YAML::Emitter& out, const Math::Vec3& v)
        {
            out << YAML::Flow << YAML::BeginSeq << v.x << v.y << v.z << YAML::EndSeq;
            return out;
        }

        YAML::Emitter& operator<<(YAML::Emitter& out, const Math::Quaternion& q)
        {
            out << YAML::Flow << YAML::BeginSeq << q.x << q.y << q.z << q.w << YAML::EndSeq;
            return out;
        }

        Math::Vec3 ParseVec3(const YAML::Node& node)
        {
            return Math::Vec3(node[0].as<float>(), node[1].as<float>(), node[2].as<float>());
        }

        Math::Quaternion ParseQuaternion(const YAML::Node& node)
        {
            return Math::Quaternion(node[0].as<float>(), node[1].as<float>(), node[2].as<float>(), node[3].as<float>());
        }
    }

    void SceneSerializer::SerializeToFile(const std::string& path) const
    {
        const ECS::Registry& registry = m_Scene.GetRegistry();

        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "Scene" << YAML::Value << "Untitled";
        out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;

        // IDComponent is present on every Scene-created entity
        // unconditionally (see Scene::CreateEntityWithID) - so a
        // View<IDComponent> visits exactly the set of entities this
        // serializer needs to save, with no separate "get all entities"
        // Registry API required (see the note in Scene.h making the same
        // point about FindEntityByID/GetWorldTransform's design).
        ECS::View<IDComponent> view(const_cast<ECS::Registry&>(registry));
        view.Each([&](ECS::Entity entity, IDComponent& idComponent)
        {
            out << YAML::BeginMap;
            out << YAML::Key << "Entity" << YAML::Value << idComponent.ID.Value();

            if (registry.HasComponent<TagComponent>(entity))
            {
                out << YAML::Key << "TagComponent" << YAML::Value << YAML::BeginMap;
                out << YAML::Key << "Name" << YAML::Value << registry.GetComponent<TagComponent>(entity).Name;
                out << YAML::EndMap;
            }

            if (registry.HasComponent<TransformComponent>(entity))
            {
                const auto& transform = registry.GetComponent<TransformComponent>(entity);
                out << YAML::Key << "TransformComponent" << YAML::Value << YAML::BeginMap;
                out << YAML::Key << "Position" << YAML::Value << transform.Position;
                out << YAML::Key << "Rotation" << YAML::Value << transform.Rotation;
                out << YAML::Key << "Scale" << YAML::Value << transform.Scale;
                out << YAML::EndMap;
            }

            if (registry.HasComponent<RenderableComponent>(entity))
                out << YAML::Key << "Renderable" << YAML::Value << registry.GetComponent<RenderableComponent>(entity).Color;
            if (registry.HasComponent<RenderableComponent>(entity))
            {
                const auto& m = registry.GetComponent<RenderableComponent>(entity);
                out << YAML::Key << "MaterialTexture" << YAML::Value << m.TexturePath;
                out << YAML::Key << "Locked" << YAML::Value << m.Locked;
                out << YAML::Key << "Anchored" << YAML::Value << m.Anchored;
            }
            if (registry.HasComponent<TerrainComponent>(entity))
            {
                out << YAML::Key << "Terrain" << YAML::Value << YAML::BeginSeq;
                for (float h : registry.GetComponent<TerrainComponent>(entity).Heights) out << h;
                out << YAML::EndSeq;
            }
            if (registry.HasComponent<LightComponent>(entity))
            {
                const auto& l = registry.GetComponent<LightComponent>(entity);
                out << YAML::Key << "Light" << YAML::Value << YAML::BeginMap
                    << YAML::Key << "Color" << YAML::Value << l.Color
                    << YAML::Key << "Intensity" << YAML::Value << l.Intensity << YAML::EndMap;
            }
            if (registry.HasComponent<AudioComponent>(entity))
            {
                const auto& a = registry.GetComponent<AudioComponent>(entity);
                out << YAML::Key << "Audio" << YAML::Value << YAML::BeginMap
                    << YAML::Key << "Path" << YAML::Value << a.Path
                    << YAML::Key << "AutoPlay" << YAML::Value << a.AutoPlay << YAML::EndMap;
            }
            if (registry.HasComponent<LabelComponent>(entity))
            {
                const auto& l = registry.GetComponent<LabelComponent>(entity);
                out << YAML::Key << "Label" << YAML::Value << YAML::BeginMap
                    << YAML::Key << "Text" << YAML::Value << l.Text << YAML::Key << "X" << YAML::Value << l.X
                    << YAML::Key << "Y" << YAML::Value << l.Y << YAML::Key << "Size" << YAML::Value << l.Size
                    << YAML::Key << "Color" << YAML::Value << l.Color << YAML::EndMap;
            }
            if (registry.HasComponent<MeshComponent>(entity))
                out << YAML::Key << "Mesh" << YAML::Value << registry.GetComponent<MeshComponent>(entity).AssetPath;
            if (registry.HasComponent<ScriptComponent>(entity))
                out << YAML::Key << "Script" << YAML::Value << registry.GetComponent<ScriptComponent>(entity).Source;

            // Only Parent is written, never Children - see IDComponent's
            // doc comment / Scene.h for why Children is reconstructed from
            // Parent references on load rather than treated as
            // independently serialized truth.
            const ECS::Entity parent = m_Scene.GetParent(entity);
            if (!parent.IsNull() && registry.HasComponent<IDComponent>(parent))
            {
                out << YAML::Key << "RelationshipComponent" << YAML::Value << YAML::BeginMap;
                out << YAML::Key << "Parent" << YAML::Value << registry.GetComponent<IDComponent>(parent).ID.Value();
                out << YAML::EndMap;
            }

            out << YAML::EndMap;
        });

        out << YAML::EndSeq;
        out << YAML::EndMap;

        std::ofstream file(path);
        file << out.c_str();
        file.close();
        if (!file) throw std::runtime_error("Cannot write scene: " + path);
    }

    bool SceneSerializer::DeserializeFromFile(const std::string& path) const
    {
        YAML::Node data;
        try
        {
            data = YAML::LoadFile(path);
        }
        catch (const YAML::Exception& e)
        {
            ENGINE_CORE_ERROR("Failed to load scene '{}': {}", path, e.what());
            return false;
        }

        if (!data["Scene"] || !data["Entities"])
        {
            ENGINE_CORE_ERROR("Failed to load scene '{}': missing top-level 'Scene' or 'Entities' key", path);
            return false;
        }

        try
        {
            // Pass 1: create every entity with its ORIGINAL UUID (see
            // Scene::CreateEntityWithID) and every non-relationship
            // component. Parent references are deliberately NOT resolved
            // in this pass: a child can appear in the file before its
            // parent, and YAML's sequence order is whatever this file
            // happens to have been written or hand-edited in - nothing
            // about the format guarantees parents precede children.
            for (const auto& entityNode : data["Entities"])
            {
                const auto uuidValue = entityNode["Entity"].as<uint64_t>();
                const UUID uuid(uuidValue);

                std::string name = "Entity";
                if (entityNode["TagComponent"])
                {
                    name = entityNode["TagComponent"]["Name"].as<std::string>();
                }

                const ECS::Entity entity = m_Scene.CreateEntityWithID(uuid, name);

                if (entityNode["Renderable"])
                    m_Scene.GetRegistry().AddComponent<RenderableComponent>(entity, ParseVec3(entityNode["Renderable"]));
                auto& registry = m_Scene.GetRegistry();
                if (registry.HasComponent<RenderableComponent>(entity))
                {
                    auto& m = registry.GetComponent<RenderableComponent>(entity);
                    if (entityNode["MaterialTexture"]) m.TexturePath = entityNode["MaterialTexture"].as<std::string>();
                    if (entityNode["Locked"]) m.Locked = entityNode["Locked"].as<bool>();
                    if (entityNode["Anchored"]) m.Anchored = entityNode["Anchored"].as<bool>();
                }
                if (const auto t = entityNode["Terrain"]; t && t.IsSequence() && t.size() == TerrainComponent::Resolution * TerrainComponent::Resolution)
                {
                    auto& terrain = registry.AddComponent<TerrainComponent>(entity);
                    for (size_t i = 0; i < terrain.Heights.size(); ++i) terrain.Heights[i] = t[i].as<float>();
                }
                if (const auto l = entityNode["Light"]; l)
                {
                    auto& light = registry.AddComponent<LightComponent>(entity);
                    light.Color = ParseVec3(l["Color"]); light.Intensity = l["Intensity"].as<float>();
                }
                if (const auto a = entityNode["Audio"]; a)
                {
                    auto& audio = registry.AddComponent<AudioComponent>(entity);
                    audio.Path = a["Path"].as<std::string>(); audio.AutoPlay = a["AutoPlay"].as<bool>();
                }
                if (const auto l = entityNode["Label"]; l)
                {
                    auto& label = registry.AddComponent<LabelComponent>(entity);
                    label.Text = l["Text"].as<std::string>(); label.X = l["X"].as<float>();
                    label.Y = l["Y"].as<float>(); label.Size = l["Size"].as<float>(); label.Color = ParseVec3(l["Color"]);
                }
                if (entityNode["Mesh"])
                    m_Scene.GetRegistry().AddComponent<MeshComponent>(entity).AssetPath = entityNode["Mesh"].as<std::string>();
                if (entityNode["Script"])
                    m_Scene.GetRegistry().AddComponent<ScriptComponent>(entity).Source = entityNode["Script"].as<std::string>();
                if (entityNode["TransformComponent"])
                {
                    const auto transformNode = entityNode["TransformComponent"];
                    auto& transform = m_Scene.GetRegistry().GetComponent<TransformComponent>(entity);
                    transform.Position = ParseVec3(transformNode["Position"]);
                    transform.Rotation = ParseQuaternion(transformNode["Rotation"]);
                    transform.Scale = ParseVec3(transformNode["Scale"]);
                }
            }

            // Pass 2: now that every entity exists, resolve each child's
            // Parent UUID (re-reading the file, not any in-memory
            // structure carried over from pass 1) via FindEntityByID and
            // wire up the hierarchy through Scene::SetParent - which is
            // also where cycle-safety is enforced (see Scene.h), so a
            // corrupted or hand-edited file that describes a parenting
            // cycle is rejected there rather than infinite-looping here.
            for (const auto& entityNode : data["Entities"])
            {
                if (!entityNode["RelationshipComponent"] || !entityNode["RelationshipComponent"]["Parent"])
                {
                    continue;
                }

                const auto childUUID = UUID(entityNode["Entity"].as<uint64_t>());
                const auto parentUUID = UUID(entityNode["RelationshipComponent"]["Parent"].as<uint64_t>());

                const ECS::Entity child = m_Scene.FindEntityByID(childUUID);
                const ECS::Entity parent = m_Scene.FindEntityByID(parentUUID);

                if (child.IsNull() || parent.IsNull())
                {
                    ENGINE_CORE_WARN("Scene '{}': could not resolve a parent/child UUID reference - skipped", path);
                    continue;
                }

                m_Scene.SetParent(child, parent);
            }
        }
        catch (const YAML::Exception& e)
        {
            ENGINE_CORE_ERROR("Failed to parse scene '{}': malformed entity data ({})", path, e.what());
            return false;
        }

        return true;
    }

} // namespace Engine::Scene
