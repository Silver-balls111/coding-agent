module;
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/yaml.h>
export module skill_parser_m;

import std;

namespace fs = std::filesystem;

struct Meta {
    std::string desc;
    std::string context;
    fs::path path;
    std::streampos pos;
};

export std::unordered_map<std::string, Meta> g_skills;

std::string safeAt(const std::vector<std::string> &v, std::size_t n) {
    return n < v.size() ? v[n] : "";
}

export void findSkills() {
    fs::path skill_dir{".claude/skills"};
    // NOTE: simply return the empty map or std::expected?
    if (!fs::exists(skill_dir))
        return;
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

        std::string skill_name = node["name"].as<std::string>();
        auto dir_name = entry.path().stem().string();
        if (skill_name != dir_name) {
            // NOTE: later log it
            std::cerr << "Skill name: " << skill_name
                      << " dosen't match directory name: " << dir_name << '\n';
            continue;
        }

        Meta info;
        info.desc = node["description"].as<std::string>();
        if (node["context"])
            info.context = node["context"].as<std::string>();

        // control won't reach here if file was in badstate, so no need to check
        // for pos == -1
        info.pos = skill_file.tellg();
        info.path = skill_file_p;
        g_skills[skill_name] = info;
    }
    return;
}

export std::string substituteArgs(const std::string &skill_name,
                                  const std::vector<std::string> &arguments,
                                  const std::string &complete_args) {
    Meta skill = g_skills[skill_name];
    std::ifstream skill_file{skill.path};
    skill_file.seekg(skill.pos);
    std::stringstream ss;
    ss << skill_file.rdbuf();
    std::string content{ss.str()};

    std::regex idx_re(R"(\$(\d+)|\$ARGUMENTS\[(\d+)\])");
    auto begin = std::sregex_iterator(content.begin(), content.end(), idx_re);
    auto end = std::sregex_iterator();

    std::string content_copy;
    size_t last_pos = 0;
    for (auto it = begin; it != end; ++it) {
        std::smatch match = *it;
        content_copy.append(content, last_pos, match.position() - last_pos);
        int idx = match[1].matched ? std::stoi(match[1].str())
                                   : std::stoi(match[2].str());
        content_copy += safeAt(arguments, idx);
        last_pos = match.position() + match.length();
    }
    content_copy.append(content, last_pos, content.size() - last_pos);

    std::regex re(R"(\$ARGUMENTS)");
    content_copy = std::regex_replace(content_copy, re, complete_args);

    return std::move(content_copy);
}

export std::map<std::string, std::string> getSkills(const std::string &prompt) {
    std::map<std::string, std::string> name_body;
    std::vector<std::string> names;
    std::vector<std::string> body;
    std::istringstream prompt_stream{prompt};

    while (1) {
        std::streampos pos{prompt_stream.tellg()};
        std::string token;
        prompt_stream >> token;
        // if invoked without args a single skill
        if (!prompt_stream) {
            prompt_stream.clear();
            prompt_stream.seekg(pos);
            break;
        }
        std::string name = token.substr(1);
        if (!token.starts_with('/') || !g_skills.contains(name)) {
            prompt_stream.seekg(pos);
            break;
        }
        name_body[name];
    }
    if (name_body.empty())
        return name_body;

    std::vector<std::string> arguments;
    std::string arg;
    while (prompt_stream >> arg) {
        arguments.push_back(arg);
    }
    std::string complete_args;
    for (const auto &arg : arguments)
        complete_args += arg + ' ';

    for (const auto &skill : name_body | std::views::keys)
        name_body[skill] = substituteArgs(skill, arguments, complete_args);

    return std::move(name_body);
}
