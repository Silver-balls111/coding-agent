module;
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

export std::expected<std::string,std::string> writeFile(const std::filesystem::path &path,
                             const std::string &content) {
    std::ofstream file{path};
    if (!file)
        return std::unexpected(std::strerror(errno));
    if (file << content)
        return "File written successfully";
    else
        return std::unexpected(std::strerror(errno));
}
