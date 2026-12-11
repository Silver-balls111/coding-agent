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

std::string execute(const std::string &tool_name, const json &args) {
    if (tool_name == "read_file")
        return readFile(args);
    if (tool_name == "write_file")
        writeFile(args);
    if (tool_name == "bash")
        return BashTool(args);
    if (tool_name == "lsp")
        return LSPTool(args);
    if (tool_name == "skill")
        return skillTool(args);

    return "Unknown tool call";
}

std::string getLspDiagnostics() { return getDiagnostics(); }
} // namespace tools
