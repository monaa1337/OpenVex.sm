#include "DiscordRPC.h"
#include "FileUtil.h"

#include <fstream>
#include <string>

namespace {
std::string g_details = "Playing Minecraft";
std::string g_state = "Vex.sm Client";

std::string escapeJson(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

std::string statusPath() {
    return FileUtil::getClientPath() + "discord_status.json";
}

void writeStatus(bool running) {
    std::ofstream f(statusPath(), std::ios::trunc);
    if (f.is_open()) {
        f << "{\"running\":" << (running ? "true" : "false")
          << ",\"details\":\"" << escapeJson(g_details) << "\""
          << ",\"state\":\"" << escapeJson(g_state) << "\"}";
    }
}
} // namespace

namespace DiscordRPC {
void init(const std::string& applicationId) {
    (void)applicationId;
    g_details = "Playing Minecraft";
    g_state = "Vex.sm Client";
    writeStatus(true);
}

void update(const std::string& details, const std::string& state) {
    g_details = details;
    g_state = state;
    writeStatus(true);
}

void shutdown() {
    writeStatus(false);
}
}