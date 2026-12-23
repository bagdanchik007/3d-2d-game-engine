    // The host exposes Move, Rotate and Pulse to this restricted Verse dialect.
    // This is intentionally a small compiler, with errors for unsupported syntax.
    bool CompileBehavior(const std::string& source, std::vector<BehaviorCommand>& commands, std::string& error)
    {
        if (source.find("OnBegin<") == std::string::npos && source.find("using {") == std::string::npos)
            return CompileCommands(source, commands, error);
        const std::string number = R"([-+]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+))";
        const std::regex vectorCall("^\\s*(Move|Rotate)\\(vector3\\{\\s*X\\s*:=\\s*(" + number +
            ")\\s*,\\s*Y\\s*:=\\s*(" + number + ")\\s*,\\s*Z\\s*:=\\s*(" + number +
            ")\\s*\\}\\s*(?:,\\s*(" + number + "))?\\s*\\)\\s*$");
        const std::regex pulseCall("^\\s*Pulse\\(\\s*(" + number + ")\\s*,\\s*(" + number + ")\\s*\\)\\s*$");
        std::istringstream input(source);
        std::ostringstream translated;
        std::string line;
        size_t numberLine = 0;
        bool header = false, loop = false, sleep = false;
        while (std::getline(input, line))
        {
            ++numberLine;
            if (const auto comment = line.find('#'); comment != std::string::npos)
                line.resize(comment);
            const auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos) continue;
            const auto last = line.find_last_not_of(" \t\r");
            const auto trimmed = line.substr(first, last - first + 1);
            if (!header && (trimmed == "using { /Verse.org/Simulation }" ||
                trimmed == "using { /UnrealEngine.com/Temporary/SpatialMath }")) continue;
            if (!header && trimmed == "OnBegin<override>()<suspends>:void =") { header = true; continue; }
            if (header && !loop && trimmed == "loop:") { loop = true; continue; }
            if (loop && !sleep && trimmed == "Sleep(0.0)") { sleep = true; continue; }
            std::smatch match;
            if (loop && sleep && std::regex_match(trimmed, match, vectorCall))
            {
                if ((match[1] == "Move" && !match[5].matched) || (match[1] == "Rotate" && match[5].matched))
                {
                    translated << (match[1] == "Move" ? "move " : "rotate ") << match[2] << ' ' << match[3] << ' ' << match[4];
                    if (match[5].matched) translated << ' ' << match[5];
                    translated << '\n';
                    continue;
                }
            }
            if (loop && sleep && std::regex_match(trimmed, match, pulseCall))
            { translated << "pulse " << match[1] << ' ' << match[2] << '\n'; continue; }
            error = "Verse line " + std::to_string(numberLine) + ": unsupported syntax";
            return false;
        }
        if (!header || !loop || !sleep) { error = "Verse requires OnBegin, loop and Sleep(0.0)."; return false; }
        return CompileCommands(translated.str(), commands, error);
    }

    std::string FormatBehavior(const std::vector<BehaviorCommand>& commands, bool verse)
    {
        std::ostringstream out;
        out << std::fixed << std::setprecision(6);
        if (verse)
            out << "using { /Verse.org/Simulation }\nusing { /UnrealEngine.com/Temporary/SpatialMath }\n"
                   "OnBegin<override>()<suspends>:void =\n    loop:\n        Sleep(0.0)\n";
        for (const auto& c : commands)
        {
            if (verse)
            {
                out << "        ";
                if (c.Op == BehaviorOp::Pulse) out << "Pulse(" << c.Amount << ", " << c.Frequency << ")\n";
                else
                {
                    out << (c.Op == BehaviorOp::Move ? "Move" : "Rotate")
                        << "(vector3{X := " << c.Vector.x << ", Y := " << c.Vector.y << ", Z := " << c.Vector.z << "}";
                    if (c.Op == BehaviorOp::Rotate) out << ", " << c.Amount;
                    out << ")\n";
                }
            }
            else if (c.Op == BehaviorOp::Pulse) out << "pulse " << c.Amount << ' ' << c.Frequency << '\n';
            else
            {
                out << (c.Op == BehaviorOp::Move ? "move " : "rotate ") << c.Vector.x << ' ' << c.Vector.y << ' ' << c.Vector.z;
                if (c.Op == BehaviorOp::Rotate) out << ' ' << c.Amount;
                out << '\n';
            }
        }
        return out.str();
    }
