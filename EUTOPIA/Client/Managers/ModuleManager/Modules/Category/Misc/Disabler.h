#pragma once
#include <cstdint>
#include "../../ModuleBase/Module.h"

class Disabler : public Module {
   public:
    Disabler();

    std::string getModeText() override;
    void onSendPacket(Packet* packet) override;

    void onPostSendPacket(Packet* packet);

    static void sanitizeExternalPacket(Packet* packet);

    static bool isAuraGuardActive();

   private:
    void applyMode(Packet* packet, bool external);
    void applyLifeboatGuards(Packet* packet, bool external);

    bool anyFlyActive();
    bool anyAuraActive();

   private:
    int Mode = 0;

    bool lbFlyBypass = true;
    bool lbAuraBypass = true;
    bool lbReachBypass = true;

    int64_t lastClientTick = 0;
    int32_t lastTicksAlive = 0;
    int64_t lastMoveTick = 0;

    float flyOffsetY = 0.2f;

    float lastYaw = 0.f;
    float lastPitch = 0.f;
    bool hasLastRot = false;
};
