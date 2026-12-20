#pragma once
#include "../../ModuleBase/Module.h"

class StashTP : public Module {
   private:
    int range = 50;

    bool hopperSetting = false;
    bool enchantingTableSetting = false;
    bool chestSetting = false;
    bool bookshelfSetting = false;
    bool trappedChestSetting = false;
    bool enderChestSetting = false;
    bool anvilSetting = false;
    bool furnaceSetting = false;

    bool works = false;
    bool tpdone = false;
    Vec3<float> goal;
    float closestDistance = 0.f;

   public:
    StashTP();

    void onEnable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onDisable() override;
};