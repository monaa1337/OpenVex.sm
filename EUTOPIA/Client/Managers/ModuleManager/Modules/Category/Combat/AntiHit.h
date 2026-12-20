#pragma once

#include <chrono>

#include "../../ModuleBase/Module.h"

class AntiHit : public Module {
   private:
    float longReach = 50.0f;
    float delayhit = 250.f;
    int hitmode = 0;

    std::chrono::steady_clock::time_point lastAttackTime;

    void sendPos(Vec3<float> p);

   public:
    AntiHit();

    static bool isTeleporting;

    virtual void onEnable() override;
    virtual void onLevelRender() override;
    virtual void onDisable() override;
};