#include <cstdlib>
#include <format>
#include <fstream>
#include <iostream>
#include <print>
#include <sstream>
#include <string>

#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::string readFile(std::string &path) {
    std::ifstream file{path};
    if (!file)
        return std::strerror(errno);
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

std::string writeFile(std::string &path, std::string& content) {
    std::ofstream file{path};
    if (!file)
        return std::strerror(errno);
    if (file << content)
        return "File written successfully";
    else
        return std::strerror(errno);
}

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

    json read_file = {
        {"type", "function"},
        {"function",
         {
             {"name", "read_file"},
             {"description", "Read and return the contents of a file"},
             {"parameters",
              {
                  {"type", "object"},
                  {"properties",
                   {{"file_path",
                     {
                         {"type", "string"},
                         {"description", "The path of the file to read"},
                     }}}},
                  {"required", json::array({"file_path"})},
              }},
         }},
    };

    json write_file = json::parse(R"(
        {
          "type": "function",
          "function": {
            "name": "write_file",
            "description": "Write content to a file",
            "parameters": {
              "type": "object",
              "required": ["file_path", "content"],
              "properties": {
                "file_path": {
                  "type": "string",
                  "description": "The path of the file to write to"
                },
                "content": {
                  "type": "string",
                  "description": "The content to write to the file"
                }
              }
            }
          }
        })");

    json messages = json::array({
        {
            {"role", "user"},
            {"content", prompt},
        },
    });

    while (1) {
        json request_body = {
            {"model", model},
            {"messages", messages},
            {"tools", json::array({read_file, write_file})}, // read ({ as [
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

        // std::cerr << "Logs from your program will appear here!" << std::endl;
        // std::cerr << request_body.dump(2);

        auto message = result["choices"][0]["message"];
        messages.push_back(message);

        if (message.contains("tool_calls")) {
            json tool_call = message["tool_calls"][0];
            for (json &tool_call : message["tool_calls"]) {
                auto fun_name =
                    tool_call["function"]["name"].get<std::string>();
                auto fun_arg = json::parse(
                    tool_call["function"]["arguments"].get<std::string>());

                json tool_response = {
                    {"role", "tool"},
                    {"tool_call_id", tool_call["id"]},
                };
                if (fun_name == "read_file") {
                    auto path = fun_arg["file_path"].get<std::string>();
                    std::string file_content =
                        std::format("{:?}", readFile(path));
                    tool_response.push_back({"content", file_content});
                } else if (fun_name == "write_file") {
                    auto path = fun_arg["file_path"].get<std::string>();
                    auto content = fun_arg["content"].get<std::string>();
                    auto status = writeFile(path, content);
                    tool_response.push_back({"content", content});
                }
                messages.push_back(tool_response);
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
