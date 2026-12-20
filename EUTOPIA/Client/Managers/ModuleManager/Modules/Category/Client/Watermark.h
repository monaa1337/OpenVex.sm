#pragma once

#include "../../ModuleBase/Module.h"

class Watermark : public Module {
   public:
    Watermark();

    void onD2DRender() override;
};