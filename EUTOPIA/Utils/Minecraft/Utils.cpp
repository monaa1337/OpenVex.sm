#include "Utils.h"

#include "../../SDK/GlobalInstance.h"

void Utils::setTimer(float timer) {
    if(auto ci = GI::getClientInstance()) {
        if(auto mc = ci->minecraftSim) {
            mc->setSimTimer(timer);
            mc->setSimSpeed(timer / 20.f);
        }
    }
}

void Utils::resetTimer() {
    setTimer(20.f);
}
