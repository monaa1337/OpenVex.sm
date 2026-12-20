#pragma once
#include "../../ModuleBase/Module.h"
#include <vector>
#include <string>

class NameTags : public Module {
public:
    NameTags();
    void onD2DRender() override;

private:
    int renderMode = 2;
    int opacity = 125;
    bool displayArmor = true;
    bool self = true;
    bool mobTags = false;
    bool itemTags = false;
    UIColor rectColor = UIColor(255, 255, 255, 255);
};