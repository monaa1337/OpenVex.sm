#pragma once
#pragma once
#include "../../ModuleBase/Module.h"

class Phase : public Module {
private:
    bool getPlayerAABB(AABB*& aabb);  
    
public:
    Phase();
    virtual void onDisable() override;
    virtual void onLevelTick(Level* level) override;
};
