module;
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/yaml.h>
export module skill_parser_m;

import std;

namespace fs = std::filesystem;

static std::unordered_map<std::string, std::pair<fs::path, std::streampos>>
    g_file_path_pos;

export auto findSkills() -> std::unordered_map<std::string, std::string> {
    fs::path skill_dir{".claude/skills"};
    std::unordered_map<std::string, std::string> skills;
    // NOTE: simply return the empty map or std::expected?
    if (!fs::exists(skill_dir))
        return skills;
    for (const auto &entry : fs::directory_iterator(skill_dir)) {
        if (!entry.is_directory())
            continue;
        fs::path skill_file_p{entry.path() / "SKILL.md"};
        if (!fs::exists(skill_file_p))
            continue;

        std::ifstream skill_file{skill_file_p};
        std::string marker;
        std::getline(skill_file, marker);
        if (marker != "---")
            continue;
        bool last_line{false};
        std::string content{'{'};
        while (std::getline(skill_file, marker)) {
            if (marker == "---") {
                last_line = true;
                break;
            }
            content += marker + ',';
        }
        content += '}';
        if (!last_line)
            continue;

        auto node = YAML::Load(content);
        if (!(node["name"] && node["description"]))
            continue;
        auto skill_name = node["name"].as<std::string>();
        auto dir_name = entry.path().stem().string();
        if (skill_name != dir_name) {
            // NOTE: later log it
            std::cerr << "Skill name: " << skill_name
                      << " dosen't match directory name: " << dir_name << '\n';
            continue;
        }
        auto skill_description = node["description"].as<std::string>();
        skills[skill_name] = skill_description;

        std::streampos pos = skill_file.tellg();
        // control won't reach here if file was in badstate, so no need to check
        // for pos == -1
        g_file_path_pos[skill_name] = std::make_pair(skill_file_p, pos);
    }
    return skills;
}

export std::string getSkill(std::string &skill_name) {
    auto path_position = g_file_path_pos[skill_name];
    std::ifstream skill_file{path_position.first};
    skill_file.seekg(path_position.second);
    std::ostringstream ss;
    ss << skill_file.rdbuf();
    return std::move(ss.str());
}
