module;
#include <nlohmann/json.hpp>
export module read_file_m;
import std;

using json = nlohmann::json;
// clang-format off
export json rf_desc = json::parse(R"(
    {
        "type": "function",
        "function": {
            "name": "read_file",
            "description": "Read and return the contents of a file",
            "parameters": {
                "type": "object",
                "required": ["file_path"],
                "properties": {
                    "file_path": {
                        "type": "string",
                        "description": "The path of the file to read"
                    }
                }
            }
        }
    }
)");
// clang-format on

export std::string readFile(const std::filesystem::path &path) {
    std::ifstream file{path};
    if (!file)
        return std::strerror(errno);
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}
