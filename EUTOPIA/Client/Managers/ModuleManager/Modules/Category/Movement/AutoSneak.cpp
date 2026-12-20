#include "AutoSneak.h"

AutoSneak::AutoSneak() : Module("AutoSneak", "Sneak Automatically", Category::MOVEMENT) {}

void AutoSneak::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer) return;
    auto* mic = localPlayer->getMoveInputComponent();
    if(mic) mic->setSneaking(true);
}

void AutoSneak::onDisable() {
    auto* lp = GI::getLocalPlayer();
    if(!lp) return;
    auto* mic = lp->getMoveInputComponent();
    if(mic) mic->setSneaking(false);
}