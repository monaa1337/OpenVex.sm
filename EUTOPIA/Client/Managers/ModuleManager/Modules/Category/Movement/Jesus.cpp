#include "Jesus.h"

Jesus::Jesus() : Module("Jesus", "Walk over water, like Jesus.", Category::MOVEMENT) {}
Jesus::~Jesus() {}
void Jesus::onNormalTick(LocalPlayer* gm) {
    if(!gm || !gm->stateVector)
        return;
    auto* mic = gm->getMoveInputComponent();
    if(mic && mic->mIsSneakDown)
        return;

    auto* ci = GI::getClientInstance();
    if(!ci) return;
    auto* region = ci->getRegion();
    if(!region) return;
    auto* block = region->getBlock(gm->getPos().toInt());
    if(block && block->blockLegacy &&
       block->blockLegacy->blockName.find("water") != std::string::npos) {
        gm->stateVector->mVelocity.y = 0.06f;
        wasInWater = true;
    } else if(gm->isInWater() || gm->isInLava()) {
        gm->stateVector->mVelocity.y = 0.1f;
        wasInWater = true;
    } else {
        if(wasInWater) {
            wasInWater = false;
            gm->stateVector->mVelocity.x *= 1.2f;
            gm->stateVector->mVelocity.z *= 1.2f;
        }
    }
}
