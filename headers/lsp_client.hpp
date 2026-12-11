// Only needed for the LSP extension.
// You can ignore this file until you reach that extension.
// Course-supplied transport, using the starter's existing HTTP and JSON
// libraries.
#pragma once
#include <cpr/cpr.h>
#include <cstdlib>
#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <string>

class LSPClient {
    static inline std::string url;
    static inline bool status;

  public:
    static inline nlohmann::json extension_to_language;

    static std::optional<LSPClient> from_environment() {
        if (!std::getenv("CODECRAFTERS_LSP_URL")){
            status = false;
            return std::nullopt;
        }
        status = true;
        return LSPClient{};
    }

    LSPClient() {
        const char *value = std::getenv("CODECRAFTERS_LSP_URL");
        if (!value)
            throw std::runtime_error("Run with the course LSP transport");
        url = value;
        extension_to_language = call("configuration", nlohmann::json::object())
                                    .at("extensionToLanguage");
    }
    static nlohmann::json call(const std::string &action,
                        const nlohmann::json &payload) {
        auto response =
            cpr::Post(cpr::Url{url + "/" + action},
                      cpr::Header{{"Content-Type", "application/json"}},
                      cpr::Body{payload.dump()}, cpr::Timeout{10000});
        if (response.status_code != 200)
            throw std::runtime_error(response.text);
        return nlohmann::json::parse(response.text);
    }

    static bool getStatus(){return status;}
};
