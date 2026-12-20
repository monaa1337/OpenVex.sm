#include "AutoJump.h"

AutoJump::AutoJump() : Module("AutoJump", "Jump Automatically", Category::MOVEMENT) {}

void AutoJump::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer) return;
    auto* mic = localPlayer->getMoveInputComponent();
    if(mic) mic->setJumping(true);
}

void AutoJump::onDisable() {
    auto* lp = GI::getLocalPlayer();
    if(!lp) return;
    auto* mic = lp->getMoveInputComponent();
    if(mic) mic->setJumping(false);
}