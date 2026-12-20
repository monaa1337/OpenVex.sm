#include "DamageText.h"

#include <chrono>

#include "../../../../../Client.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"

DamageText::DamageText()
    : Module("DamageText", "Display message when ur hitting someone", Category::COMBAT) {}

static bool envaledcharr(char c) {
    return !(c >= 0 && *reinterpret_cast<unsigned char*>(&c) < 128);
}

std::string sanitizexB(const std::string& text) {
    std::string out;
    bool wasValid = true;
    for(char c : text) {
        bool isValid = !envaledcharr(c);
        if(wasValid) {
            if(!isValid) {
                wasValid = false;
            } else {
                out += c;
            }
        } else {
            wasValid = isValid;
        }
    }
    return out;
}

void DamageText::onNormalTick(LocalPlayer* localPlayer) {
    if(localPlayer == nullptr)
        return;
    Level* level = localPlayer->level;
    if(level == nullptr)
        return;

    DamageList.clear();

    for(auto& ent : level->getRuntimeActorList()) {
        if(ent == nullptr || ent == localPlayer)
            continue;
        if(TargetUtil::isTargetValid(ent, false)) {
            DamageList.push_back(ent);
        }
    }

    auto now = std::chrono::steady_clock::now();
    constexpr double COMBO_WINDOW = 15.0; 

    for(Actor* ent : DamageList) {
        if(ent == nullptr)
            continue;

        int hurtTime = ent->getHurtTime();

        std::string playerName = ent->getNameTag();
        playerName = sanitizexB(playerName);
        if(playerName.empty())
            continue;

        auto prevIt = lastHurtTime.find(playerName);
        int prevHurt = (prevIt != lastHurtTime.end()) ? prevIt->second : 0;
        lastHurtTime[playerName] = hurtTime;

        if(hurtTime > 8 && prevHurt <= 8) {
            auto timeIt = lastHitTime.find(playerName);
            if(timeIt != lastHitTime.end()) {
                double elapsed = std::chrono::duration<double>(now - timeIt->second).count();
                if(elapsed <= COMBO_WINDOW) {
                    hitCounter[playerName]++;
                } else {
                    hitCounter[playerName] = 1;
                }
            } else {
                hitCounter[playerName] = 1;
            }

            lastHitTime[playerName] = now;
            int combo = hitCounter[playerName];

            Client::DisplayClientMessage("%sEnemy damaged:%s %s %sx%d", MCTF::RED, MCTF::WHITE,
                                         playerName.c_str(), MCTF::YELLOW, combo);
        }
    }

    for(auto it = lastHitTime.begin(); it != lastHitTime.end();) {
        double elapsed = std::chrono::duration<double>(now - it->second).count();
        if(elapsed > COMBO_WINDOW) {
            hitCounter.erase(it->first);
            lastHurtTime.erase(it->first);
            it = lastHitTime.erase(it);
        } else {
            ++it;
        }
    }
}
