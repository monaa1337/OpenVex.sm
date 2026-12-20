#pragma once

#include <vector>
#include <deque>

#include "../../ModuleBase/Module.h"

class BreadCrumbs : public Module {
   private:
    UIColor color = UIColor(255, 255, 255, 200);
    float size = 0.15f;
    int length = 50;
    int style = 0; // 0=Line,1=Dots,2=Stars,3=Cross
    std::deque<Vec3<float>> trail;

   public:
    BreadCrumbs();
    virtual void onEnable() override;
    virtual void onDisable() override;
    virtual void onNormalTick(LocalPlayer* localPlayer) override;
    void onLevelRender() override;
};