#include "Step.h"
#include "../../../../../../SDK/World/Actor/Components/MaxAutoStepComponent.h"

Step::Step() : Module("Step", "Stepping on blocks", Category::MOVEMENT) {
    registerSetting(new SliderSetting<int>("Step value", "NULL", &value, 2, 2, 5));
}

void Step::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer) return;
    auto* ctx = localPlayer->getEntityContext();
    if(!ctx) return;
    auto stepComponent = ctx->tryGetComponent<MaxAutoStepComponent>();
    if(stepComponent) {
        stepComponent->mMaxStepHeight = static_cast<float>(value);
    }
}

void Step::onDisable() {
    auto localPlayer = GI::getLocalPlayer();
    if(localPlayer != nullptr) {
        auto* ctx2 = localPlayer->getEntityContext();
        auto stepComponent = ctx2 ? ctx2->tryGetComponent<MaxAutoStepComponent>() : nullptr;
        if(stepComponent) {
            stepComponent->mMaxStepHeight = 0.5625f;
        }
    }
}