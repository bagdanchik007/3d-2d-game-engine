#include "Engine/Scene/BehaviorScript.h"

#include <cmath>
#include <sstream>
#include <regex>
#include <iomanip>

namespace Engine::Scene
{
    static bool CompileCommands(const std::string& source, std::vector<BehaviorCommand>& commands, std::string& error)
    {
        std::vector<BehaviorCommand> parsed;
        std::istringstream input(source);
        std::string line;
        size_t number = 0;
        while (std::getline(input, line))
        {
            ++number;
            if (const auto comment = line.find('#'); comment != std::string::npos)
                line.resize(comment);
            std::istringstream row(line);
            std::string op, extra;
            if (!(row >> op)) continue;
            BehaviorCommand command{};
            bool valid = false;
            if (op == "move")
            {
                command.Op = BehaviorOp::Move;
                valid = static_cast<bool>(row >> command.Vector.x >> command.Vector.y >> command.Vector.z);
            }
            else if (op == "rotate")
            {
                command.Op = BehaviorOp::Rotate;
                valid = static_cast<bool>(row >> command.Vector.x >> command.Vector.y >> command.Vector.z >> command.Amount)
                    && command.Vector.LengthSquared() > 0.000001f;
            }
            else if (op == "pulse")
            {
                command.Op = BehaviorOp::Pulse;
                valid = static_cast<bool>(row >> command.Amount >> command.Frequency)
                    && command.Amount >= 0.0f && command.Amount < 0.95f && command.Frequency >= 0.0f;
            }
            valid = valid && std::isfinite(command.Vector.x) && std::isfinite(command.Vector.y)
                && std::isfinite(command.Vector.z) && std::isfinite(command.Amount) && std::isfinite(command.Frequency);
            if (!valid || (row >> extra))
            {
                error = "Line " + std::to_string(number) + ": invalid command or arguments";
                return false;
            }
            parsed.push_back(command);
        }
        commands = std::move(parsed);
        error.clear();
        return true;
    }

#include "VerseSupport.inl"

    void UpdateBehavior(const std::vector<BehaviorCommand>& commands, TransformComponent& transform,
                        const TransformComponent& initial, float elapsed, float dt)
    {
        for (const auto& command : commands)
        {
            if (command.Op == BehaviorOp::Move)
                transform.Position += command.Vector * dt;
            else if (command.Op == BehaviorOp::Rotate)
                transform.Rotation = (transform.Rotation * Math::Quaternion::FromAxisAngle(
                    command.Vector, Math::Radians(command.Amount * dt))).Normalized();
            else
                transform.Scale = initial.Scale * (1.0f + command.Amount *
                    std::sin(elapsed * command.Frequency * 6.28318530718f));
        }
    }
}
