module;
#include <nlohmann/json.hpp>
export module tools;
import std;
import read_file_m;
import write_file_m;
import bash_m;
import lsp_m;
import skill_tool_m;

using json = nlohmann::json;

export namespace tools {
const auto read_tool = rf_desc;
const auto write_tool = wf_desc;
const auto bash_tool = bash_desc;
const auto lsp_tool = lsp_desc;
const auto skill_tool = st_desc;
bool g_lsp_status;

std::string execute(std::string tool_name, json args) {
    if (tool_name == "read_file") {
        auto path = args["file_path"].get<std::filesystem::path>();
        std::string file_content = std::format("{:?}", readFile(path));
        return file_content;
    } else if (tool_name == "write_file") {
        auto path = args["file_path"].get<std::filesystem::path>();
        auto content = args["content"].get<std::string>();
        auto result = writeFile(path, content);
        if (result) {
            if (g_lsp_status) {
                auto abs = std::filesystem::absolute(path);
                syncLSP(path, "file://" + abs.string());
            }
            return result.value();
        } else
            return result.error();
    } else if (tool_name == "bash") {
        auto cmd = args["command"].get<std::string>();
        auto bo = runBash(cmd);
        auto output = std::format("stdout: {}\nstderr: {}\nexit_code:{}",
                                  bo.stdout, bo.stderr, bo.exit_code);
        return output;
    } else if (tool_name == "lsp") {
        if (!g_lsp_status)
            return "LSP Client not connected";
        LSPQuery lsp;
        lsp.relative_p = args["filePath"].get<std::filesystem::path>();
        lsp.operation = args["operation"].get<std::string>();
        lsp.line = args["line"];
        lsp.character = args["character"];
        return lsp.query();
    } else if (tool_name == "skill") {
        std::vector<std::string> seprate_args;
        if(args.contains("args") && !args["args"].is_null())
            seprate_args = args["args"].get<std::vector<std::string>>();
        std::string combined_args;
        for (const auto &arg : args)
            combined_args += arg;
        return loadSkill(args["name"], seprate_args, combined_args);
    }
    return "Unknown tool call";
}

std::string getLspDiagnostics() { return getDiagnostics(); }
} // namespace tools
