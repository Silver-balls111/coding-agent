module;
#include "../headers/lsp_client.hpp"
#include <filesystem>
#include <nlohmann/json.hpp>
export module lsp_m;
import read_file_m;
import std;

using json = nlohmann::json;
namespace fs = std::filesystem;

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
                        "enum": ["goToDefinition", "findReferences"]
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

export struct LSPQuery {
    std::string query();
    void notifyOpen();
    std::string getDefinitionLocation();
    std::string getReferences();

    // initialized by models response
    fs::path relative_p;
    std::string operation;
    int line;
    int character;

    // initialized in query()
    std::string cwd;
    fs::path absolute_p;
};

std::string LSPQuery::query() {
    cwd = "file://" + fs::current_path().string();
    absolute_p = cwd / relative_p;
    notifyOpen();

    if (operation == "goToDefinition") {
        return getDefinitionLocation();
    } else if (operation == "findReferences") {
        return getReferences();
    }

    return "LSP function not implemented";
}

void LSPQuery::notifyOpen() {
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

std::string LSPQuery::getDefinitionLocation() {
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
                {"character", character - 1},
            }}
        }}
    };
    // clang-format on

    auto response = LSPClient::call("request", payload);
    if (response.empty())
        return "No definition found.";

    // NOTE: currently its comparasion against file:// but it can break later
    auto rel_path = fs::relative(response["uri"], cwd);
    int start_ln = response["range"]["start"]["line"].get<int>() + 1;
    int start_ch = response["range"]["start"]["character"].get<int>() + 1;
    return std::format("Definition in {}:{}:{}", rel_path.string(), start_ln,
                       start_ch);
}

std::string LSPQuery::getReferences() {
    // clang-format off
    json payload = 
    {
        {"method", "textDocument/references"},
        {"params", {
            {"textDocument", {
                    {"uri", absolute_p.string()} 
            }},
            {"position", {
                {"line", line - 1},
                {"character", character - 1},
            }},
            {"context", {
                {"includeDeclaration", true} 
            }}
        }}
    };
    // clang-format on

    auto response = LSPClient::call("request", payload);
    if (response.empty())
        return "No references found.";

    int num_ref{0};
    std::unordered_map<std::string, std::vector<std::string>> files;
    for (const json &reference : response) {
        std::string ref_file = fs::relative(reference["uri"], cwd).string();
        files[ref_file];
        int start_ln = reference["range"]["start"]["line"].get<int>() + 1;
        int start_ch = reference["range"]["start"]["character"].get<int>() + 1;
        std::string ahh = std::format("Line {}:{}", start_ln, start_ch);
        files[ref_file].push_back(ahh);
        ++num_ref;
    }

    std::string result = std::format("Found {} references across {} files:\n",
                                     num_ref, files.size());
    for (const auto &[key, value] : files) {
        std::string result1 = '\n' + key + ":\n";
        for (const auto &val : value)
            result1 += " " + val + '\n';
        result += result1;
    }

    return result;
}
