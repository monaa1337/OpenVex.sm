#pragma once
#include <chrono>
#include <vector>

#include "../../ModuleBase/Module.h"

class PacketAura : public Module {
   private:
    float range = 6.f;
    float wallRange = 0.f;
    float apsValue = 10.f;
    int packetCount = 1;
    bool includeMobs = false;
    bool multi = false;
    bool swing = true;

    std::chrono::steady_clock::time_point lastAttackTime;
    std::vector<Actor*> targetList;

    void sendPos(Vec3<float> p);
    void attackTarget(LocalPlayer* player, Actor* target);

   public:
    PacketAura();

    virtual void onEnable() override;
    virtual void onDisable() override;
    virtual void onNormalTick(LocalPlayer* localPlayer) override;
};
