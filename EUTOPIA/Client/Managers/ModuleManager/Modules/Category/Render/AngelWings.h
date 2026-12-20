#pragma once

#include "../../ModuleBase/Module.h"

class AngelWings : public Module {
   private:
    UIColor color = UIColor(255, 255, 255, 220);
    float size = 0.9f;
    float speed = 1.0f;
    bool outline = false;

   public:
    AngelWings();
    void onLevelRender() override;
};
