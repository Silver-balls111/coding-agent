module;
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/yaml.h>
export module skill_parser_m;

import std;

namespace fs = std::filesystem;

export std::unordered_map<std::string, std::string> g_skills;
static std::unordered_map<std::string, std::pair<fs::path, std::streampos>>
    g_file_path_pos;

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
        auto skill_name = node["name"].as<std::string>();
        auto dir_name = entry.path().stem().string();
        if (skill_name != dir_name) {
            // NOTE: later log it
            std::cerr << "Skill name: " << skill_name
                      << " dosen't match directory name: " << dir_name << '\n';
            continue;
        }
        auto skill_description = node["description"].as<std::string>();
        g_skills[skill_name] = skill_description;

        std::streampos pos = skill_file.tellg();
        // control won't reach here if file was in badstate, so no need to check
        // for pos == -1
        g_file_path_pos[skill_name] = std::make_pair(skill_file_p, pos);
    }
    return;
}

std::string substituteArgs(const std::string &skill_name,
                     const std::vector<std::string> &arguments,
                     const std::string &complete_args) {
    auto path_position = g_file_path_pos[skill_name];
    std::ifstream skill_file{path_position.first};
    skill_file.seekg(path_position.second);
    std::ostringstream ss;
    ss << skill_file.rdbuf();
    std::string content = std::move(ss.str());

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

export std::vector<std::string> getSkills(const std::string &prompt) {
    std::vector<std::string> names;
    std::vector<std::string> body;
    std::istringstream prompt_stream{prompt};

    while (1) {
        std::streampos pos{prompt_stream.tellg()};
        std::string token;
        prompt_stream >> token;
        if (!token.starts_with('/') || !g_skills.contains(token.substr(1))) {
            prompt_stream.seekg(pos);
            break;
        }
        names.push_back(token);
    }
    if (names.empty())
        return body;

    std::vector<std::string> arguments;
    std::string arg;
    while (prompt_stream >> arg) {
        arguments.push_back(arg);
    }
    std::string complete_args;
    for (const auto &arg : arguments)
        complete_args += arg + ' ';

    for(const auto& skill: names)
        body.push_back(substituteArgs(skill, arguments, complete_args));

    return std::move(body);
}

/*
export void skillBody(std::string &prompt) {
    std::istringstream prompt_stream{prompt};
    if (!prompt.starts_with('/'))
        return;

    std::string skill_name;
    prompt_stream >> skill_name;
    if (!g_skills.contains(skill_name))
        return;

    std::vector<std::string> arguments;
    std::string arg;
    while (prompt_stream >> arg) {
        arguments.push_back(arg);
    }
    std::string complete_args;
    for (const auto &arg : arguments)
        complete_args += arg + ' ';

    std::string content = substituteArgs(skill_name);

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

    prompt = content_copy;
}
*/
