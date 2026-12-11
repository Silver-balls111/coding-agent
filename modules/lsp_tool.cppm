module;
#include "../headers/lsp_client.hpp"
#include <filesystem>
#include <nlohmann/json.hpp>
export module lsp_m;
import read_file_m;
import std;

using json = nlohmann::json;
namespace fs = std::filesystem;

struct Issue {
    int line;
    int character;
    std::string msg;

    bool operator==(const Issue &i) {
        if ((line == i.line) && (character == i.character) && (msg == i.msg))
            return true;
        return false;
    }
};

static std::unordered_map<fs::path, std::pair<fs::file_time_type, int>>
    g_lsp_opened_files;
static int g_cursor{};
static std::unordered_map<fs::path, std::vector<Issue>> g_tracked_issue;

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

export void syncLSP(const fs::path &relative_p, const fs::path &absolute_p);

struct LSPQuery {
    std::string query();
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
    // NOTE: still not sure whether absolute_p should be file:// appended or not
    absolute_p = cwd / relative_p;
    syncLSP(relative_p, absolute_p);

    if (operation == "goToDefinition") {
        return getDefinitionLocation();
    } else if (operation == "findReferences") {
        return getReferences();
    }

    return "LSP function not implemented";
}

void syncLSP(const fs::path &relative_p, const fs::path &absolute_p) {
    auto lwt = fs::last_write_time(relative_p);
    std::string content = readFile(relative_p);
    json payload;
    if (g_lsp_opened_files.contains(absolute_p)) {
        if (g_lsp_opened_files[absolute_p].first != lwt) {
            // file already opened, but modified send change notif
            g_lsp_opened_files[absolute_p].second++;
            // clang-format off
            payload = 
            {
                {"method", "textDocument/didChange"},
                {"params", {
                    {"textDocument", {
                        {"uri", absolute_p.string()},
                        {"version", g_lsp_opened_files[absolute_p].second}
                    }},
                    {"contentChanges", json::array({ json{{"text", content}} })}
                }}
            };
            // clang-format on
        } else {
            // file already open but not modified dont send notif
            return;
        }
    } else {
        // file not opened
        g_lsp_opened_files[absolute_p] = {lwt, 1};
        std::string ext = relative_p.extension().string();
        // clang-format off
        payload = 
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
    }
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
        std::string location = std::format("Line {}:{}", start_ln, start_ch);
        files[ref_file].push_back(location);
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

export std::string getDiagnostics() {
    json payload = {{"after", g_cursor}, {"timeoutMs", 0}};
    auto response = LSPClient::call("notifications", payload);
    g_cursor = response["cursor"];
    auto cwd = "file://" + fs::current_path().string();
    std::unordered_map<std::string, std::vector<std::string>> new_issues;
    for (const auto &notif : response["notifications"]) {
        if (notif["method"] != "textDocument/publishDiagnostics")
            continue;

        auto params = notif["params"];
        if (g_lsp_opened_files.contains(params["uri"])) {
            if (params.contains("version")) {
                if (g_lsp_opened_files[params["uri"]].second != params["version"])
                    continue;
            }
        }

        if (params["diagnostics"].empty())
            g_tracked_issue[params["uri"]].clear();

        std::vector<Issue> temp_issue;
        for (auto &diag : params["diagnostics"]) {
            Issue issue;
            issue.line = diag["range"]["start"]["line"].get<int>() + 1;
            issue.character =
                diag["range"]["start"]["character"].get<int>() + 1;
            issue.msg = diag["message"].get<std::string>();

            auto &issue_vector = g_tracked_issue[params["uri"]];

            bool is_new_issue{true};
            for (const auto &err : g_tracked_issue[params["uri"]]) {
                if (err == issue) {
                    is_new_issue = false;
                    break;
                }
            }
            if (is_new_issue) {
                std::string ref_file =
                    fs::relative(params["uri"], cwd).string();
                new_issues[ref_file];
                std::string location = std::format(
                    "[Line {}:{}] {}", issue.line, issue.character, issue.msg);
                new_issues[ref_file].push_back(location);
            }
            temp_issue.push_back(issue);
        }
        g_tracked_issue[params["uri"]] = temp_issue;
    }

    if (new_issues.empty()) {
        return "";
    }

    std::string diagnostics{"\n<new-diagnostics>The following new diagnostic "
                            "issues were detected:\n"};
    for (const auto &[key, value] : new_issues) {
        std::string result1 = '\n' + key + ":\n";
        for (const auto &val : value)
            result1 += " " + val + '\n';
        diagnostics += result1;
    }
    diagnostics += "</new-diagnostics>";

    return diagnostics;
}

export std::string LSPTool(const json& arguments){
        if (!LSPClient::getStatus())
            return "LSP Client not connected";
        LSPQuery lsp;
        lsp.relative_p = arguments["filePath"].get<std::filesystem::path>();
        lsp.operation = arguments["operation"].get<std::string>();
        lsp.line = arguments["line"].get<int>();
        lsp.character = arguments["character"].get<int>();
        return lsp.query();
}
