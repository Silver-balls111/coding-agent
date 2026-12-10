module;
#include <nlohmann/json.hpp>
export module skill_tool_m;
import skill_parser_m;

using json = nlohmann::json;

// clang-format off
export json st_desc = json::parse(R"(
    {
        "type": "function",
        "function": {
            "name": "skill",
            "description": "Load a skill's instruction into the conversation",
            "parameters": {
                "type": "object",
                "properties": {
                    "name": {
                        "type": "string",
                        "description": "The name of the skill to use"
                    },
                    "args": {
                        "type": "array",
                        "description": "Optional arguments for the skill"
                    }
                },
                "required": ["name"]
            }
        }
    }
)");
// clang-format on

export std::string loadSkill(const std::string &name,
                             const std::vector<std::string> &args,
                             const std::string &combined_args) {
    return std::move(substituteArgs(name, args, combined_args));
}
