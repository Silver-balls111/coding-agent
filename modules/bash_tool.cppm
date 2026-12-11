module;
#include <nlohmann/json.hpp>
#include "../headers/pstream.h"
export module bash_m;
import std;

using json = nlohmann::json;
// clang-format off
export json bash_desc = json::parse(R"(
    {
        "type": "function",
        "function": {
            "name": "bash",
            "description": "Execute a shell command",
            "parameters": {
                "type": "object",
                "properties": {
                    "command": {
                        "type": "string",
                        "description": "The command to execute"
                    }
                },
                "required": ["command"]
            }
        }
    }
)");
// clang-format on

struct BashOut {
    std::string stdout;
    std::string stderr;
    int exit_code;
};

export std::string BashTool(const json& arguments) {
    auto cmd = arguments["command"].get<std::string>();
    const redi::pstreams::pmode mode =
        redi::pstreams::pstdout | redi::pstreams::pstderr;
    redi::ipstream child(cmd, mode);
    char buf[1024];
    std::streamsize n;
    BashOut bo;
    bool finished[2] = {false, false};
    while (!finished[0] || !finished[1]) {
        if (!finished[0]) {
            while ((n = child.out().readsome(buf, sizeof(buf))) > 0)
                bo.stdout.append(buf, n);
            if (child.eof()) {
                finished[0] = true;
                if (!finished[1])
                    child.clear();
            }
        }

        if (!finished[1]) {
            while ((n = child.err().readsome(buf, sizeof(buf))) > 0)
                bo.stderr.append(buf, n);
            if (child.eof()) {
                finished[1] = true;
                if (!finished[0])
                    child.clear();
            }
        }
    };
    child.close();
    bo.exit_code = child.rdbuf()->status();

    return std::format("stdout: {}\nstderr: {}\nexit_code:{}", bo.stdout, bo.stderr, bo.exit_code);
}
