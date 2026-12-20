#pragma once

#include "../../ModuleBase/Module.h"

class AntiLagBack : public Module {
   public:
    AntiLagBack();

    float currentX = 0.f;
    float currentY = 0.f;
    float currentZ = 0.f;

    virtual void onEnable() override;
    virtual void onLevelRender() override;
};