#include "FastStop.h"



FastStop::FastStop() : Module("FastStop", "Instantly stop on key release", Category::MOVEMENT) {
}

void FastStop::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return;

    static bool wasUsingMoveKeys = false;


    bool isUsingMoveKeys =
        GI::isKeyDown('W') || GI::isKeyDown('A') || GI::isKeyDown('S') || GI::isKeyDown('D');

    if(wasUsingMoveKeys && !isUsingMoveKeys) {
        auto* sv = localPlayer->getStateVectorComponent();
        if(sv) {
            sv->mVelocity.x = 0;
            sv->mVelocity.z = 0;
        }
    }

    wasUsingMoveKeys = isUsingMoveKeys;
}
