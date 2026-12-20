#pragma once
#include "../../ModuleBase/Module.h"

#include <chrono>

class PacketCounter : public Module {
private:
    int rendermode = 0;
    int incomingCount = 0;
    int outgoingCount = 0;
    int counterMode = 0;
    bool perSecond = false;

    int incomingPerSecond = 0;
    int outgoingPerSecond = 0;
    int incomingCurrentSecond = 0;
    int outgoingCurrentSecond = 0;
    int incomingLastSecond = 0;
    int outgoingLastSecond = 0;
    std::chrono::steady_clock::time_point lastRateReset = std::chrono::steady_clock::now();

    void updateRateWindow();
    std::string getDisplayText() const;

public:
    PacketCounter();

    void onSendPacket(Packet* packet) override;
    void onReceivePacket(Packet* packet, bool* cancel) override;
    void onMCRender(MinecraftUIRenderContext* ctx) override;
    void onDisable() override;
    void onD2DRender() override;
};
