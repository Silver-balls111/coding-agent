module;
#include "../headers/lsp_client.hpp"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
export module agent_loop_m;
import std;
import skill_parser_m;
import skill_tool_m;
import tools;

using json = nlohmann::json;

static std::string g_system_prompt{
    "You have access to the following skills:\n"};
static std::string g_api_key;
static std::string g_base_url;
static std::string g_model;

export int initEnvVars() {
    const char *api_key_env = std::getenv("OPENROUTER_API_KEY");
    const char *base_url_env = std::getenv("OPENROUTER_BASE_URL");
    const char *local_mode_env = std::getenv("LOCAL");

    g_api_key = api_key_env ? api_key_env : "";
    g_base_url = base_url_env ? base_url_env : "https://openrouter.ai/api/v1";
    std::string local_mode = local_mode_env ? local_mode_env : "";

    if (g_api_key.empty()) {
        std::cerr << "OPENROUTER_API_KEY is not set" << std::endl;
        return 0;
    }

    if (local_mode.empty())
        g_model = "anthropic/claude-haiku-4.5";
    else
        g_model = "~recursive/flint-latest:free";

    return 1;
}

export std::string agentLoop(const std::string &prompt, bool find_skills) {
    if (find_skills) {
        findSkills();
        for (const auto &[name, info] : g_skills) {
            g_system_prompt += std::format("\n- {}: {}", name, info.desc);
        }
    }

    json messages = json::array({});
    if (!g_skills.empty())
        messages.push_back(
            json::object({{"role", "system"}, {"content", g_system_prompt}}));
    auto skill_content{getSkills(prompt)};
    if (skill_content.empty())
        messages.push_back(
            json::object({{"role", "user"}, {"content", prompt}}));
    else {
        for (const auto &[name, body] : skill_content) {
            std::string boiler = std::format(
                "Skill: {0} (located at .claude/skills/{0})\nPaths in the "
                "instructions below are relative to that folder.\n",
                name);
            messages.push_back(
                json::object({{"role", "user"}, {"content", body}}));
        }
    }

    while (1) {
        json request_body = {
            {"model", g_model},
            {"messages", messages},
            {"tools",
             json::array({tools::read_tool, tools::write_tool, tools::bash_tool,
                          tools::lsp_tool, tools::skill_tool})}};

        cpr::Response response =
            cpr::Post(cpr::Url{g_base_url + "/chat/completions"},
                      cpr::Header{{"Authorization", "Bearer " + g_api_key},
                                  {"Content-Type", "application/json"}},
                      cpr::Body{request_body.dump()});

        if (response.status_code != 200) {
            return "HTTP error: " + std::to_string(response.status_code);
        }

        json result = json::parse(response.text);

        if (!result.contains("choices") || result["choices"].empty()) {
            return "No choices in response";
        }

        // std::cerr << "Logs from your program will appear here!" <<
        // std::endl; std::cerr << request_body.dump(2);

        auto message = result["choices"][0]["message"];
        messages.push_back(message);

        if (message.contains("tool_calls")) {
            for (json &tool_call : message["tool_calls"]) {
                auto fun_name =
                    tool_call["function"]["name"].get<std::string>();
                auto fun_arg = json::parse(
                    tool_call["function"]["arguments"].get<std::string>());

                json tool_response = {
                    {"role", "tool"},
                    {"tool_call_id", tool_call["id"]},
                    {"content", ""},
                };

                if (fun_name == "skill" &&
                    g_skills[fun_arg["name"]].context == "fork") {
                    std::string content =
                        "Skill " + fun_arg["name"].get<std::string>() +
                        " ran in a seperate context and returned: " +
                        agentLoop(skillTool(fun_arg), false);
                    tool_response["content"] = content;
                } else
                    tool_response["content"] =
                        tools::execute(fun_name, fun_arg);
                messages.push_back(tool_response);
            }
            if (LSPClient::getStatus()) {
                auto diagnostic = tools::getLspDiagnostics();
                messages.back()["content"].get_ref<std::string &>() +=
                    diagnostic;
            }
        } else {
            return message["content"].get<std::string>();
        }

        if (result["choices"][0]["finish_reason"] == "stop")
            break;
    }

    return "";
}
