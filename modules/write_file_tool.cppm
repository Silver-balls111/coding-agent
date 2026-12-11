module;
#include "../headers/lsp_client.hpp"
#include <nlohmann/json.hpp>
export module write_file_m;
import std;
import lsp_m;

using json = nlohmann::json;

// clang-format off
export json wf_desc = json::parse(R"(
    {
        "type": "function",
        "function": {
            "name": "write_file",
            "description": "Write content to a file",
            "parameters": {
                "type": "object",
                "properties": {
                    "file_path": {
                        "type": "string",
                        "description": "The path of the file to read"
                    },
                    "content": {
                        "type": "string",
                        "description": "The content to write to the file"
                    }
                },
                "required": ["file_path", "content"]
            }
        }
    }
)");
// clang-format on

export std::string writeFile(const json &arguments) {
    auto path = arguments["file_path"].get<std::filesystem::path>();
    auto content = arguments["content"].get<std::string>();

    std::ofstream file{path};
    if (!file)
        return std::strerror(errno);
    if (file << content) {
        file.close();
        if (LSPClient::getStatus()) {
            auto abs = std::filesystem::absolute(path);
            syncLSP(path, "file://" + abs.string());
        }
        return "File written successfully";
    } else
        return std::strerror(errno);
}
