#pragma once
#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../ModuleBase/Module.h"

class DamageText : public Module {
   public:
   private:
    std::vector<Actor*> DamageList;
    std::unordered_map<std::string, int> hitCounter;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> lastHitTime;
    std::unordered_map<std::string, int> lastHurtTime;
    int damage = 0;

   public:
    DamageText();

    void onNormalTick(LocalPlayer* localPlayer) override;
};
