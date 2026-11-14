#include "json.hpp"
#include <print>

using json = nlohmann::json;
int main(){
        json messages = json::array({
        {
        {"role", "user"},
        {"content", "hi"},
        },
    });
    std::println("{}", messages.dump(2));

}
