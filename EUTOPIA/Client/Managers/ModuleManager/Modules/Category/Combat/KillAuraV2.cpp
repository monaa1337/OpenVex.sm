#include <Minecraft/InvUtil.h>
#include <Minecraft/TargetUtil.h>
#include "../../../../../../SDK/NetWork/Packets/PlayerAuthInputPacket.h"

#include "KillAuraV2.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <random>

#include "../../../../../../Utils/FileUtil.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../../Client/Client.h"

#define NOW                                                  \
    std::chrono::duration_cast<std::chrono::milliseconds>(   \
        std::chrono::system_clock::now().time_since_epoch()) \
        .count()

KillAura2::KillAura2() : Module("AuraV2", "Attacks entities around you", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Range in which targets will be hit", &range,
                                             5.f, 3.f, 400.f));
    registerSetting(new SliderSetting<int>("Interval", "Attack delay (Tick)", &interval, 1, 0, 20));
    registerSetting(
        new SliderSetting<int>("Multiplier", "Number of attacks per tick", &multiplier, 1, 1, 5));
    registerSetting(new SliderSetting<float>("APS", "Attacks per second", &aps, 1.f, 1.f, 500.f));
    registerSetting(new EnumSetting(
        "Rotation", "", {"None", "Strafe", "Randomize", "Star", "Circle"},
        &rotMode, 1));
    registerSetting(new BoolSetting("Mobs", "Attack Mobs", &includeMobs, false));
}
void KillAura2::onEnable() {
    targetList.clear();
    shouldRotate = false;
    start = GetTickCount64();
}
void KillAura2::onDisable() {
    targetList.clear();
    oTick = INT_MAX;
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(localPlayer)
        localPlayer->setSprinting(false);
}
bool KillAura2::sortByDist(Actor* a1, Actor* a2) {
    LocalPlayer* lp = GI::getLocalPlayer();
    if(!lp) return false;
    Vec3<float> lpPos = lp->getPos();
    return a1->getPos().dist(lpPos) < a2->getPos().dist(lpPos);
}
int KillAura2::getBestWeaponSlot(Actor* target) {
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return 0;
    int bestSlot = InvUtil::getSelectedSlot();
    float highestDamage = 0.f;
    for(int i = 0; i < 9; i++) {
        ItemStack* item = InvUtil::getItem(i);
        if(!InvUtil::isVaildItem(item))
            continue;
        float itemDamage = 1.0f;
        std::string itemName = InvUtil::getItemName(item);
        if(itemName.find("Sword") != std::string::npos)
            itemDamage = 6.0f;
        else if(itemName.find("Axe") != std::string::npos)
            itemDamage = 7.0f;
        else if(itemName.find("Pickaxe") != std::string::npos)
            itemDamage = 5.0f;
        else if(itemName.find("Shovel") != std::string::npos)
            itemDamage = 4.0f;
        itemDamage *= (1.0f + (1.0f - InvUtil::caculateItemDurability(item)));
        if(itemDamage > highestDamage) {
            highestDamage = itemDamage;
            bestSlot = i;
        }
    }
    return bestSlot;
}
void KillAura2::Attack(Actor* target) {
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer || !localPlayer->gamemode)
        return;
    localPlayer->gamemode->attack(target);
    localPlayer->swing();
}
bool KillAura2::Counter(double a1) {
    if((GetTickCount64() - start) >= (a1 / timer)) {
        start = GetTickCount64();
        return true;
    }
    return false;
}
void KillAura2::onNormalTick(LocalPlayer* player) {
    if(!player)
        return;
    Level* level = player->level;
    if(!level)
        return;
    BlockSource* region = GI::getRegion();
    if(!region)
        return;
    targetList.clear();
    for(auto& entity : level->getRuntimeActorList()) {
        if(!TargetUtil::isTargetValid(entity, includeMobs))
            continue;
        if(player->getPos().dist(entity->getPos()) <= range)
            targetList.push_back(entity);
    }
    if(targetList.empty()) {
        shouldRotate = false;
        return;
    }
    std::sort(targetList.begin(), targetList.end(), sortByDist);
    if(rotMode != 0) {
        Vec3<float> targetPos = targetList[0]->getEyePos();
        rotAngle = player->getEyePos().CalcAngle(targetPos);
        shouldRotate = true;
    } else {
        shouldRotate = false;
    }
    if(Counter(1000.0 / aps)) {
        for(int j = 0; j < multiplier; ++j) {
            Attack(targetList[0]);
        }
    }
}
void KillAura2::onUpdateRotation(LocalPlayer* player) {
    if(!player || !shouldRotate || rotMode == 0)
        return;
    auto* rot = player->getActorRotationComponent();
    auto* head = player->getActorHeadRotationComponent();
    auto* body = player->getMobBodyRotationComponent();
    if(!rot || !head || !body)
        return;
    Vec2<float> finalAngle = rotAngle;
    if(rotMode == 2) {
        static std::default_random_engine rng(std::random_device{}());
        std::uniform_real_distribution<float> yawJitter(-3.f, 3.f);
        std::uniform_real_distribution<float> pitchJitter(-2.f, 2.f);
        finalAngle.y += yawJitter(rng);
        finalAngle.x += pitchJitter(rng);
        finalAngle.x = std::clamp(finalAngle.x, -90.f, 90.f);
    }
    if(rotMode == 1 || rotMode == 2) {
        rot->mYaw = finalAngle.y;
        rot->mPitch = finalAngle.x;
        rot->mOldYaw = finalAngle.y;
        rot->mOldPitch = finalAngle.x;
        head->mHeadRot = finalAngle.y;
        body->yBodyRot = finalAngle.y;
    }
    if(rotMode == 3 && !targetList.empty()) {
        static float t = 0.f;
        t += 0.15f;
        float angle = t * 2.f * M_PI / 5.f;
        float r = fmodf(t * 2.f, 2.f) < 1.f ? 8.f : 5.f;
        float offsetX = cos(angle) * r;
        float offsetZ = sin(angle) * r;
        Vec3<float> targetPos = targetList[0]->getPos();
        Vec3<float> newPos = targetPos + Vec3<float>(offsetX, 0, offsetZ);
        if(auto* state = player->getStateVectorComponent())
            player->SetPosition(state, newPos);
    }
    if(rotMode == 4 && !targetList.empty()) {
        auto* stateVec = player->getStateVectorComponent();
        if(!stateVec)
            return;
        Actor* target = targetList[0];
        Vec3<float> targetPos = target->getPos();
        Vec3<float> playerPos = player->getPos();
        float distanceToTarget = playerPos.dist(targetPos);
        static float circleAngle = 0.f;
        circleAngle += 0.05f;
        if(circleAngle > 2 * M_PI)
            circleAngle -= 2 * M_PI;
        float radius = 2.5f;
        float offsetX = cos(circleAngle) * radius;
        float offsetZ = sin(circleAngle) * radius;
        Vec3<float> moveDir = (targetPos + Vec3<float>(offsetX, 0, offsetZ)) - playerPos;
        moveDir.y = 0;
        float speed = 0.3f;
        float len = sqrt(moveDir.x * moveDir.x + moveDir.z * moveDir.z);
        if(len > 0.001f)
            moveDir = Vec3<float>(moveDir.x / len * speed, stateVec->mVelocity.y,
                                  moveDir.z / len * speed);
        stateVec->mVelocity = moveDir;
        Vec2<float> angle = playerPos.CalcAngle(targetPos).normAngles();
        rot->mYaw = angle.y;
        rot->mPitch = angle.x;
        rot->mOldYaw = angle.y;
        rot->mOldPitch = angle.x;
        head->mHeadRot = angle.y;
        body->yBodyRot = angle.y;
        player->setSprinting(true);
    }
}

void KillAura2::onLevelRender() {}
void KillAura2::onSendPacket(Packet* packet) {
    if(!packet || !shouldRotate)
        return;
    if(rotMode == 0)
        return;
    if(packet->getId() == PacketID::PlayerAuthInput) {
        PlayerAuthInputPacket* paip = static_cast<PlayerAuthInputPacket*>(packet);
        paip->mRot = rotAngle;
        paip->mYHeadRot = rotAngle.y;
    }
}