        static int CompleteScript(ImGuiInputTextCallbackData* data)
        {
            int start = data->CursorPos;
            while (start > 0 && std::isalpha(static_cast<unsigned char>(data->Buf[start - 1]))) --start;
            if (start == data->CursorPos) return 0;
            const std::string prefix(data->Buf + start, static_cast<size_t>(data->CursorPos - start));
            const char* words[] = {"move", "rotate", "pulse", "Move", "Rotate", "Pulse", "OnBegin", "Sleep", "loop"};
            const char* match = nullptr;
            for (const char* word : words)
            {
                if (std::string(word).starts_with(prefix))
                {
                    if (match) return 0;
                    match = word;
                }
            }
            if (match) data->InsertChars(data->CursorPos, match + prefix.size());
            return 0;
        }

        void DrawScriptAids(char* buffer, size_t capacity)
        {
            using namespace Engine::Scene;
            ImGui::SameLine();
            if (ImGui::SmallButton(m_ShowHelp ? "Hide Help" : "Code Help")) m_ShowHelp = !m_ShowHelp;
            ImGui::SameLine();
            if (ImGui::SmallButton(m_Debug ? "Close Debug" : "Debug")) { m_Debug = !m_Debug; m_Step = 0; }
            if (m_ShowHelp)
            {
                ImGui::TextDisabled("Insert a command at the end of the script");
                const char* labels[] = {"move", "rotate", "pulse"};
                const char* snippets[] = {"move 1 0 0\n", "rotate 0 1 0 45\n", "pulse 0.15 1\n"};
                const char* docs[] = {"Velocity x y z, units per second", "Axis x y z and degrees per second", "Relative scale amplitude and frequency in Hz"};
                for (int i = 0; i < 3; ++i)
                {
                    if (i) ImGui::SameLine();
                    if (ImGui::SmallButton(labels[i]))
                    {
                        std::string text(buffer);
                        if (!text.empty() && text.back() != '\n') text += '\n';
                        text += snippets[i];
                        if (text.size() < capacity) { std::memcpy(buffer, text.c_str(), text.size() + 1); }
                        else m_Status = "Script buffer is full.";
                    }
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", docs[i]);
                }
                ImGui::BeginChild("SyntaxPreview", ImVec2(0, 80), true);
                std::istringstream input(buffer);
                std::string line;
                while (std::getline(input, line))
                {
                    const auto comment = line.find('#');
                    const auto code = line.substr(0, comment);
                    bool first = true;
                    for (size_t i = 0; i < code.size();)
                    {
                        size_t end = i + 1;
                        const unsigned char c = static_cast<unsigned char>(code[i]);
                        const bool word = std::isalpha(c) != 0;
                        const bool number = std::isdigit(c) != 0 || c == '-';
                        if (word || number)
                            while (end < code.size() && (std::isalnum(static_cast<unsigned char>(code[end])) || code[end] == '.')) ++end;
                        if (!first) ImGui::SameLine(0, 0);
                        const auto color = word ? ImVec4(0.55f, 0.80f, 1, 1) : number ? ImVec4(1, 0.73f, 0.48f, 1) : ImVec4(0.8f, 0.8f, 0.85f, 1);
                        ImGui::TextColored(color, "%s", code.substr(i, end - i).c_str());
                        first = false; i = end;
                    }
                    if (first) ImGui::TextUnformatted(" ");
                    if (comment != std::string::npos)
                    { ImGui::SameLine(0, 0); ImGui::TextColored(ImVec4(0.48f, 0.57f, 0.53f, 1), "%s", line.substr(comment).c_str()); }
                }
                ImGui::EndChild();
            }
            if (m_Debug)
            {
                if (ImGui::SmallButton("Load Debug")) 
                {
                    m_DebugCommands.clear(); m_Step = 0; m_DebugTransform = {};
                    std::string error;
                    if (!CompileBehavior(buffer, m_DebugCommands, error)) m_Status = error;
                    else m_Status = "Debug program loaded.";
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Step") && m_Step < m_DebugCommands.size())
                {
                    const auto command = m_DebugCommands[m_Step++];
                    UpdateBehavior({command}, m_DebugTransform, TransformComponent{}, static_cast<float>(m_Step), 1.0f);
                }
                ImGui::SameLine();
                ImGui::Text("Step %zu/%zu | Position %.2f %.2f %.2f", m_Step, m_DebugCommands.size(),
                    static_cast<double>(m_DebugTransform.Position.x), static_cast<double>(m_DebugTransform.Position.y),
                    static_cast<double>(m_DebugTransform.Position.z));
            }
        }
