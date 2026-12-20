#include "Spider.h"

Spider::Spider() : Module("Spider", "Climb walls like a spider", Category::MOVEMENT) {
    registerSetting(new SliderSetting<float>("Speed", "NULL", &speed, 0.5f, 0.1f, 1.f));
}

void Spider::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer) return;
    auto* sv = localPlayer->getStateVectorComponent();
    if(!sv) return;
    if(localPlayer->isCollidingHorizontal()) {
        sv->mVelocity.y = speed;
        wasHorizontalCollision = true;
    } else {
        if(wasHorizontalCollision) {
            sv->mVelocity.y = 0.f;
            wasHorizontalCollision = false;
        }
    }
}