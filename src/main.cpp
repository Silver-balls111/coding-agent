// #include <cstdlib>
#include "../headers/lsp_client.hpp"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <optional>

import std;
import tools;
import skill_parser_m;

using json = nlohmann::json;

int main(int argc, char *argv[]) {
    if (argc < 3 || std::string(argv[1]) != "-p") {
        std::cerr << "Expected first argument to be '-p'" << std::endl;
        return 1;
    }

    std::string prompt = argv[2];

    if (prompt.empty()) {
        std::cerr << "Prompt must not be empty" << std::endl;
        return 1;
    }

    const char *api_key_env = std::getenv("OPENROUTER_API_KEY");
    const char *base_url_env = std::getenv("OPENROUTER_BASE_URL");
    const char *local_mode_env = std::getenv("LOCAL");

    std::string api_key = api_key_env ? api_key_env : "";
    std::string base_url =
        base_url_env ? base_url_env : "https://openrouter.ai/api/v1";
    std::string local_mode = local_mode_env ? local_mode_env : "";

    if (api_key.empty()) {
        std::cerr << "OPENROUTER_API_KEY is not set" << std::endl;
        return 1;
    }

    std::string model;
    if (local_mode.empty())
        model = "anthropic/claude-haiku-4.5";
    else
        model = "recursive/flint-v1.0:free";

    auto lsp = LSPClient::from_environment();
    if (lsp == std::nullopt) {
        // std::cerr << "No enviroment variable CODECRAFTERS_LSP_URL found";
        // NOTE: returning here causes error in cc tests, so no rtrn for now
        tools::g_lsp_status = false;
    } else {
        std::cerr << "LSP client connected";
        tools::g_lsp_status = true;
    }

    findSkills();
    std::string system_prompt{"You have access to the following skills:\n"};
    for (const auto &[skill, desc] : g_skills) {
        system_prompt += std::format("\n- {}: {}", skill, desc);
    }

    json messages = json::array({});
    if (!g_skills.empty())
        messages.push_back(
            json::object({{"role", "system"}, {"content", system_prompt}}));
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
            {"model", model},
            {"messages", messages},
            {"tools", json::array({tools::read_tool, tools::write_tool,
                                   tools::bash_tool, tools::lsp_tool,
                                   tools::skill_tool})}
        };

        cpr::Response response =
            cpr::Post(cpr::Url{base_url + "/chat/completions"},
                      cpr::Header{{"Authorization", "Bearer " + api_key},
                                  {"Content-Type", "application/json"}},
                      cpr::Body{request_body.dump()});

        if (response.status_code != 200) {
            std::cerr << "HTTP error: " << response.status_code << std::endl;
            return 1;
        }

        json result = json::parse(response.text);

        if (!result.contains("choices") || result["choices"].empty()) {
            std::cerr << "No choices in response" << std::endl;
            return 1;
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
                tool_response["content"] = tools::execute(fun_name, fun_arg);
                messages.push_back(tool_response);
            }
            if (tools::g_lsp_status) {
                auto diagnostic = tools::getLspDiagnostics();
                messages.back()["content"].get_ref<std::string &>() +=
                    diagnostic;
            }
        } else {
            std::println("{}", message["content"].get<std::string>());
            break;
        }

        if (result["choices"][0]["finish_reason"] == "stop")
            break;
    }

    return 0;
}
