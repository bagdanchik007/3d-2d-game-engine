#pragma once

#include "Engine/Scene/BehaviorScript.h"
#include "ProjectWorkspace.h"
#include <imgui.h>
#include <algorithm>
#include <unordered_map>

namespace Sandbox
{
    // A linear execution graph. Its links are the order of the stored commands.
    class BlueprintEditor
    {
        struct Graph
        {
            std::string Source;
            std::vector<Engine::Scene::BehaviorCommand> Nodes;
            int Selected = 0;
        };
        std::unordered_map<uint64_t, Graph> m_Graphs;
        static const char* Label(Engine::Scene::BehaviorOp op)
        {
            using enum Engine::Scene::BehaviorOp;
            return op == Move ? "Move" : op == Rotate ? "Rotate" : "Pulse";
        }
    public:
        void Clear() { m_Graphs.clear(); }
        void Draw(Engine::Scene::Scene& scene, Engine::ECS::Entity entity, ProjectWorkspace& workspace)
        {
            using namespace Engine::Scene;
            ImGui::Begin("Blueprint Graph", nullptr, ImGuiWindowFlags_NoSavedSettings);
            auto& registry = scene.GetRegistry();
            if (!registry.IsValid(entity) || !registry.HasComponent<ScriptComponent>(entity))
            {
                ImGui::TextDisabled("Select an object and attach a script in Details.");
                ImGui::End(); return;
            }
            const auto id = registry.GetComponent<IDComponent>(entity).ID.Value();
            auto& script = registry.GetComponent<ScriptComponent>(entity);
            auto& graph = m_Graphs[id];
            if (graph.Source != script.Source)
            {
                graph.Source = script.Source;
                std::string error;
                graph.Nodes.clear();
                if (!CompileBehavior(script.Source, graph.Nodes, error)) workspace.SetStatus(error);
                graph.Selected = 0;
            }
            auto add = [&](BehaviorOp op)
            {
                BehaviorCommand node{};
                node.Op = op; node.Vector = {0, 1, 0}; node.Amount = op == BehaviorOp::Rotate ? 45.0f : 0.15f;
                node.Frequency = 1.0f;
                graph.Nodes.push_back(node);
                graph.Selected = static_cast<int>(graph.Nodes.size()) - 1;
            };
            if (ImGui::Button("+ Move")) add(BehaviorOp::Move);
            ImGui::SameLine();
            if (ImGui::Button("+ Rotate")) add(BehaviorOp::Rotate);
            ImGui::SameLine();
            if (ImGui::Button("+ Pulse")) add(BehaviorOp::Pulse);
            ImGui::SameLine();
            if (ImGui::Button("Apply Graph"))
            {
                const bool verse = script.Source.find("OnBegin<") != std::string::npos;
                const auto source = FormatBehavior(graph.Nodes, verse);
                std::vector<BehaviorCommand> checked;
                std::string error;
                if (CompileBehavior(source, checked, error))
                {
                    script.Source = source;
                    graph.Source = script.Source;
                    workspace.ForgetDraft(id);
                    workspace.SetStatus("Graph applied. Save Project to persist.");
                }
                else workspace.SetStatus(error);
            }
            const float width = 145.0f, gap = 34.0f, height = 50.0f;
            const float total = 115.0f + (width + gap) * static_cast<float>(graph.Nodes.size());
            ImGui::BeginChild("GraphCanvas", ImVec2(0, 82), true, ImGuiWindowFlags_HorizontalScrollbar);
            const ImVec2 origin = ImGui::GetCursorScreenPos();
            auto* draw = ImGui::GetWindowDrawList();
            const auto wire = IM_COL32(88, 195, 220, 255);
            draw->AddLine(ImVec2(origin.x + 78, origin.y + 25), ImVec2(origin.x + 115, origin.y + 25), wire, 2);
            ImGui::SetCursorScreenPos(origin);
            ImGui::Button("On Begin", ImVec2(78, height));
            for (size_t i = 0; i < graph.Nodes.size(); ++i)
            {
                const float left = origin.x + 115 + static_cast<float>(i) * (width + gap);
                if (i + 1 < graph.Nodes.size())
                    draw->AddLine(ImVec2(left + width, origin.y + 25), ImVec2(left + width + gap, origin.y + 25), wire, 2);
                ImGui::SetCursorScreenPos(ImVec2(left, origin.y));
                ImGui::PushID(static_cast<int>(i));
                const bool selected = static_cast<int>(i) == graph.Selected;
                if (selected) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.13f, 0.48f, 0.56f, 1));
                if (ImGui::Button(Label(graph.Nodes[i].Op), ImVec2(width, height))) graph.Selected = static_cast<int>(i);
                if (selected) ImGui::PopStyleColor();
                ImGui::PopID();
            }
            ImGui::SetCursorScreenPos(origin);
            ImGui::Dummy(ImVec2(total, height));
            ImGui::EndChild();
            if (graph.Selected >= 0 && graph.Selected < static_cast<int>(graph.Nodes.size()))
            {
                auto& node = graph.Nodes[static_cast<size_t>(graph.Selected)];
                ImGui::PushItemWidth(130);
                if (node.Op == BehaviorOp::Pulse)
                {
                    ImGui::DragFloat("Amplitude", &node.Amount, 0.01f, 0, 0.94f);
                    ImGui::SameLine(); ImGui::DragFloat("Hz", &node.Frequency, 0.05f, 0, 100);
                }
                else
                {
                    ImGui::DragFloat3("Vector", &node.Vector.x, 0.05f);
                    if (node.Op == BehaviorOp::Rotate)
                    {
                        ImGui::SameLine(); ImGui::DragFloat("Degrees/s", &node.Amount, 0.5f);
                    }
                }
                ImGui::PopItemWidth();
                if (ImGui::Button("Earlier") && graph.Selected > 0)
                { std::swap(graph.Nodes[static_cast<size_t>(graph.Selected)], graph.Nodes[static_cast<size_t>(graph.Selected - 1)]); --graph.Selected; }
                ImGui::SameLine();
                if (ImGui::Button("Later") && graph.Selected + 1 < static_cast<int>(graph.Nodes.size()))
                { std::swap(graph.Nodes[static_cast<size_t>(graph.Selected)], graph.Nodes[static_cast<size_t>(graph.Selected + 1)]); ++graph.Selected; }
                ImGui::SameLine();
                if (ImGui::Button("Remove Node"))
                { graph.Nodes.erase(graph.Nodes.begin() + graph.Selected); graph.Selected = std::max(0, graph.Selected - 1); }
            }
            ImGui::End();
        }
    };
}
