#pragma once
#include <string>

namespace DiscordRPC {
    void init(const std::string& applicationId);
    void update(const std::string& details, const std::string& state);
    void shutdown();
}