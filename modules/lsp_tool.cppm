module;
#include "../headers/lsp_client.hpp"
#include <filesystem>
#include <nlohmann/json.hpp>
export module lsp_m;
import read_file_m;
import std;

using json = nlohmann::json;

//clang-format off
export json lsp_desc = json::parse(R"(
    {
        "type": "function",
        "function": {
            "name": "lsp",
            "description": "Find where a symbol at a given file position is defined. Input line and character are one-based UTF-16; returned ranges are zero-based. Add 1 to each returned coordinate before reusing it as input.",
            "parameters": {
                "type": "object",
                "properties": {
                    "operation": {
                        "type": "string",
                        "enum": ["goToDefinition"]
                    },
                    "filePath": {
                        "type": "string",
                        "description": "Path relative to the agent's current working directory."
                    },
                    "line": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "1-based line number of the symbol."
                    },
                    "character": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "1-based character offset in UTF-16 code units (same as character count for ASCII)."
                    }
                },
                "required": ["operation", "filePath", "line", "character"]
            }
        }
    }
)");
//clang-format on

void notifyOpen(const std::filesystem::path &absolute_p,
                const std::filesystem::path &relative_p) {
    std::string content = readFile(relative_p);
    std::string ext = relative_p.extension().string();
    // clang-format off
    json payload = 
    {
        {"method", "textDocument/didOpen"},
        {"params", {
            {"textDocument", {
                {"uri", absolute_p.string()},
                {"languageId", LSPClient::extension_to_language[ext]},
                {"version", 1},
                {"text", content}
            }}
        }}
    };
    // clang-format on
    LSPClient::call("notify", payload);
}

// std::string getDefinitionLocation(){}
export std::string lspQuery(const std::filesystem::path &relative_p,
                            const std::string &op, int line, int ch) {
    auto cwd = "file://" + std::filesystem::current_path().string();
    auto absolute_p = cwd / relative_p;
    notifyOpen(absolute_p, relative_p);
    if (op == "goToDefinition") {
        // clang-format off
        json payload = 
        {
            {"method", "textDocument/definition"},
            {"params", {
                {"textDocument",{
                    {"uri", absolute_p.string()},
                }},
                {"position", {
                    {"line", line - 1},
                    {"character", ch - 1},
                }}
            }}
        };
        // clang-format on
        auto response = LSPClient::call("request", payload);
        // NOTE: currently its comparasion against file:// but it can break later
        auto rel_path = std::filesystem::relative(response["uri"], cwd);
        int start_ln = response["range"]["start"]["line"].get<int>() + 1;
        int start_ch = response["range"]["start"]["character"].get<int>() + 1;
        auto a = std::format("Definition in {}:{}:{}", rel_path.string(),
                             start_ln, start_ch);
        std::cerr << a << std::endl;
        return a;
    }
    return "LSP function not implemented";
}
