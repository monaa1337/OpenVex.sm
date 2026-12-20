#pragma once
// s
#include <Windows.h>

#include "../../ModuleBase/Module.h"

class LbReach : public Module {
   private:
    int modeNZ = 0;
    float tpspeed = 10.0f;
    float range = 50.f;
    float fov = 360.f;
    int cooldownMs = 120;
    int hitsPerTp = 2;
    int rotation = 0;
    float rotSpeed = 0.1f;
    bool noFallPacket = false;
    bool noFallAlt = false;
    bool nofall = noFallPacket;
    bool crit = false;

    bool shouldRotate = false;
    DWORD lastActionMs = 0;
    Vec2<float> rotAngle{};

    void sendPosPacket(const Vec3<float>& pos);

   public:
    LbReach();

    static bool isTeleporting;

    std::string getModeText() override;
    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onUpdateRotation(LocalPlayer* localPlayer) override;
    void onLevelRender() override;
};
