#pragma once
#include "../../ModuleBase/Module.h"

class Welcomer : public Module {
   public:
    Welcomer();
    virtual void onD2DRender() override;

   private:
    float posX = 850.f;
    float posY = 10.f;
    float scale = 1.0f;
    int opacity = 140;
    bool border = true;
    float thickness = 1.f;
    UIColor color = UIColor(255, 255, 255);
};