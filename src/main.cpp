// #include <cstdlib>
#include "../headers/lsp_client.hpp"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <optional>

import std;
import tools;
import agent_loop_m;

using json = nlohmann::json;

int main(int argc, char *argv[]) {
    if (argc < 3 || std::string(argv[1]) != "-p") {
        std::cerr << "Expected first argument to be '-p'" << std::endl;
        return 1;
    }

    std::string prompt = argv[2];

    if (prompt.empty()) {
        std::cerr << "Prompt must not be empty" << std::endl;
        return 1;
    }

    if(!initEnvVars())
        return 1;

    auto lsp = LSPClient::from_environment();
    if (lsp == std::nullopt) {
        // std::cerr << "No enviroment variable CODECRAFTERS_LSP_URL found";
        // NOTE: returning here causes error in cc tests, so no rtrn for now
        tools::g_lsp_status = false;
    } else {
        std::cerr << "LSP client connected";
        tools::g_lsp_status = true;
    }

    std::println("{}", agentLoop(prompt, true));


    return 0;
}
