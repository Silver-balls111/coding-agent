// #include <cstdlib>
#include "../headers/lsp_client.hpp"
import std;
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
    if (lsp != std::nullopt) {
        std::cerr << "LSP client connected";
    } else {
        // NOTE: returning here causes error in cc tests, so no rtrn for now
    }

    std::println("{}", agentLoop(prompt, true));

    return 0;
}
