module;
#include <nlohmann/json.hpp>
export module tools;
import std;
import read_file_m;
import write_file_m;
import bash_m;

using json = nlohmann::json;

export namespace tools {
auto read_tool = rf_desc;
auto write_tool = wf_desc;
auto bash_tool = bash_desc;

std::string execute(std::string tool_name, json args) {
    if (tool_name == "read_file") {
        auto path = args["file_path"].get<std::string>();
        std::string file_content = std::format("{:?}", readFile(path));
        return file_content;
    }
    if (tool_name == "write_file") {
        auto path = args["file_path"].get<std::string>();
        auto content = args["content"].get<std::string>();
        return writeFile(path, content);
    }
    if (tool_name == "bash") {
        auto cmd = args["command"].get<std::string>();
        auto bo = runBash(cmd);
        auto output = std::format("stdout: {}\nstderr: {}\nexit_code:{}",
                                  bo.stdout, bo.stderr, bo.exit_code);
        return output;
    }
    return "Unknown tool call";
}
} // namespace tools
