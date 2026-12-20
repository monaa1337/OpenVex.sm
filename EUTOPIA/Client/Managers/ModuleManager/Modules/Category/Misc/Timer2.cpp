#include <algorithm>
#include <cstdlib>  
#include <ctime>    

#include "Timer2.h"

#include "../../../../../../SDK/GlobalInstance.h"

static float timerMax = 20.f;
static float timerMin = 20.f;
static float timerSpeed = 1.0f;
static float stutterFrequency = 1.0f;
static float stutterValue = 5.0f;

Timer2::Timer2() : Module("TimerV2", "Slider", Category::MISC) {
    registerSetting(
        new SliderSetting<float>("Min", "Min ticks per second", &timerMin, 24.f, 20.f, 70.f));
    registerSetting(
        new SliderSetting<float>("Max", "Max ticks per second", &timerMax, 24.f, 20.f, 70.f));
    registerSetting(new SliderSetting<float>("Step", "tickshift", &timerSpeed, 1.f, 0.f, 5.f));
    registerSetting(new SliderSetting<float>("Stutter frequence",
                                             "how often stuttering occurs (0 = none)",
                                             &stutterFrequency, 1.f, 0.f, 5.f));
    registerSetting(new SliderSetting<float>(
        "Stutter Value", "how much timer drops when stuttering", &stutterValue, 5.f, 0.f, 20.f));
    std::srand(static_cast<unsigned>(std::time(nullptr)));
}

void Timer2::onDisable() {
    if(auto ci = GI::getClientInstance(); ci && ci->minecraftSim) {
        ci->minecraftSim->setSimTimer(20.f);
    }
}

void Timer2::onClientTick() {
    static bool increasing = true;
    static float currentTimer = timerMin;

    auto ci = GI::getClientInstance();
    if(!ci || !ci->minecraftSim)
        return;

    if(stutterFrequency > 0) {
        int stutterChance = static_cast<int>(100 / stutterFrequency);
        if(stutterChance > 0 && std::rand() % stutterChance == 0) {
            currentTimer = std::max(timerMin, currentTimer - stutterValue);
            increasing = true;
        }
    }

    float step = timerSpeed;
    if(increasing) {
        currentTimer += step;
        if(currentTimer >= timerMax) {
            currentTimer = timerMax;
            increasing = false;
        }
    } else {
        currentTimer -= step;
        if(currentTimer <= timerMin) {
            currentTimer = timerMin;
            increasing = true;
        }
    }

    ci->minecraftSim->setSimTimer(currentTimer);
}
