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

export std::string skillTool(const json &arguments) {
    std::vector<std::string> seprate_args;
    if (arguments.contains("args") && !arguments["args"].is_null())
        seprate_args = arguments["arguments"].get<std::vector<std::string>>();
    std::string combined_arg;
    for (const auto &arg : arguments)
        combined_arg += arg;

    std::string skill_name = arguments["name"];
    return std::move(substituteArgs(skill_name, seprate_args, combined_arg));
}
