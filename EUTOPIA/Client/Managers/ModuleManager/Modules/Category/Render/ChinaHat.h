#pragma once

#include "../../ModuleBase/Module.h"

class ChinaHat : public Module {
   private:
    UIColor color = UIColor(255, 255, 255, 200);
    float size = 0.8f;

   public:
    ChinaHat();
    void onLevelRender() override;
};