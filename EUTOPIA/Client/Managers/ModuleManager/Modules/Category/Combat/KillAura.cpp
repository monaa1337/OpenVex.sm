#include "KillAura.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

#include "../../../../../../Utils/FileUtil.h"
#include "../../Client/Client.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../Misc/Disabler.h"
int pageset = 0;
KillAura::KillAura() : Module("AuraV1", "Attacks entities around you", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Range in which targets will be hit", &range,
                                             5.f, 3.f, 150.f));
    registerSetting(new SliderSetting<float>("WallRange",
                                             "Range in which targets will be hit through walls",
                                             &wallRange, 0.f, 0.f, 150.f));
    registerSetting(new SliderSetting<float>("predict", "dd", &predictvalue, 0.f, 0.f, 15.f));
    registerSetting(new SliderSetting<float>("test", "dd", &test, 0.f, 0.f, 15.f));
    registerSetting(new SliderSetting<float>("headspeed", "dd", &headspeed, 30.f, 30.f, 360.f));
    registerSetting(
        new SliderSetting<int>("Interval", "Attack delay (Tick)", &interval, 1, 0, 20));
    registerSetting(new SliderSetting<int>("Multiplier", "numbers of attack per tick", &multiplier,
                                           1, 1, 5));
    registerSetting(new EnumSetting("Rotations", "Rotates to the targets",
                                    {"None", "Normal", "Strafe", "Predict", "Randomize", "Star",
                                     "Circle", "StrafeV2", "StrafeV3", "Simple"},
                                    &rotMode, 1, 2));
    registerSetting(new BoolSetting("Randomize", "NULL", &randomize, false));
    registerSetting(new EnumSetting("HitType", "NULL", {"Single", "Multi"}, &hitType, 0));
    registerSetting(new SliderSetting<int>("HitChance", "NULL", &hitChance, 100, 0, 100));
    registerSetting(new EnumSetting("Weapon", "Auto switch to best weapon",
                                    {"None", "Switch", "Spoof"}, &autoWeaponMode, 0, 3));
    registerSetting(new BoolSetting("Mobs", "Attack Mobs", &includeMobs, false, 0));
    registerSetting(new EnumSetting("Mode", "Attack speed mode", {"APS", "CPS"}, &rateMode, 0));
    registerSetting(new SliderSetting<float>("APS", "Attacks per second", &apsValue, 10.f, 1.f, 100.f));
    registerSetting(new SliderSetting<float>("CPS", "Clicks per second", &cpsValue, 10.f, 1.f, 100.f));
}

std::string KillAura::getModeText() {
    switch(hitType) {
        case 0: {
            return "Single";
            break;
        }
        case 1: {
            return "Multi";
            break;
        }
    }
    return "NULL";
}

void KillAura::onDisable() {
    targetList.clear();
    oTick = INT_MAX;
    shouldRot = false;
    lastAttackMs = 0;
    lastClickMs = 0;
}

void KillAura::onEnable() {
    targetList.clear();
    oTick = INT_MAX;
    shouldRot = false;
    lastAttackMs = 0;
    lastClickMs = 0;
}

bool KillAura::sortByDist(Actor* a1, Actor* a2) {
    Vec3<float> lpPos = Game.getLocalPlayer()->getPos();
    return ((a1->getPos().dist(lpPos)) < (a2->getPos().dist(lpPos)));
}

int KillAura::getBestWeaponSlot(Actor* target) {
    LocalPlayer* localPlayer = Game.getLocalPlayer();
    if(!localPlayer || !localPlayer->supplies || !localPlayer->supplies->container)
        return 0;
    float damage = 0.f;
    int slot = localPlayer->supplies->mSelectedSlot;
    for(int i = 0; i < 9; i++) {
        localPlayer->supplies->mSelectedSlot = i;
        float currentDamage = localPlayer->calculateDamage(target);
        if(currentDamage > damage) {
            damage = currentDamage;
            slot = i;
        }
    }

    return slot;
}

void KillAura::Attack(Actor* target) {
    if(!target)
        return;
    LocalPlayer* localPlayer = Game.getLocalPlayer();
    if(!localPlayer)
        return;
    GameMode* gm = localPlayer->gamemode;

    int randomNumber = (int)(rand() % 100);
    if(randomNumber < hitChance && gm) {
        gm->attack(target);
    }

    localPlayer->swing();
}

void KillAura::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return;
    Level* level = localPlayer->level;
    if(!level)
        return;
    ClientInstance* client = Game.getClientInstance();
    if(!client)
        return;
    BlockSource* region = client->getRegion();
    if(!region)
        return;

    targetList.clear();

    for(auto& entity : level->getRuntimeActorList()) {
        if(!entity || !entity->getStateVectorComponent() || !entity->getAABBShapeComponent())
            continue;
        if(TargetUtil::isTargetValid(entity, includeMobs)) {
            float rangeCheck = range;
            if(region->getSeenPercent(localPlayer->getPos(), entity->getAABB(entity)) == 0.0f)
                rangeCheck = wallRange;

            if(TargetUtil::sortByDist(localPlayer, entity) <= rangeCheck)
                targetList.push_back(entity);
        }
    }

    if(targetList.empty()) {
        shouldRot = false;
        return;
    }

    std::sort(targetList.begin(), targetList.end(), KillAura::sortByDist);

    PlayerInventory* supplies = localPlayer->supplies;
    if(!supplies) {
        shouldRot = false;
        return;
    }

    int oldSlot = supplies->mSelectedSlot;
    if(autoWeaponMode == 2) {
        supplies->mSelectedSlot = getBestWeaponSlot(targetList[0]);
    } else if(autoWeaponMode == 1)
        supplies->mSelectedSlot = getBestWeaponSlot(targetList[0]);


    Vec3<float> aimPos = targetList[0]->getPos();
    aimPos.y = targetList[0]->getAABB(targetList[0]).getCenter().y;
    rotAngle = localPlayer->getPos().CalcAngle(aimPos);
    rotAngle5 = localPlayer->getPos().CalcAngle(aimPos);
    Vec2<float> ange = localPlayer->getPos().CalcAngle(targetList[0]->getPos()).normAngles();

    shouldRot = true;

    long long nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now().time_since_epoch())
                          .count();
    bool canAttack = false;
    if(rateMode == 0) {
        long long delay = apsValue > 0.f ? (long long)(1000.f / apsValue) : 0;
        if(nowMs - lastAttackMs >= delay) {
            canAttack = true;
            lastAttackMs = nowMs;
        }
    } else {
        long long delay = cpsValue > 0.f ? (long long)(1000.f / cpsValue) : 0;
        if(nowMs - lastClickMs >= delay) {
            canAttack = true;
            lastClickMs = nowMs;
        }
    }

    if(canAttack) {
        if(hitType == 1) {
            for(auto& target : targetList) {
                for(int j = 0; j < multiplier; ++j) {
                    Attack(target);
                }
            }
        } else {
            for(int j = 0; j < multiplier; ++j) {
                Attack(targetList[0]);
            }
        }
        oTick = 0;
    } else {
        oTick++;
    }

    if(autoWeaponMode == 2)
        supplies->mSelectedSlot = oldSlot;
}

void KillAura::onUpdateRotation(LocalPlayer* localPlayer) {
    if(!localPlayer || !shouldRot)
        return;
    if(targetList.empty()) {
        shouldRot = false;
        return;
    }

    ActorRotationComponent* rotation = localPlayer->getActorRotationComponent();
    ActorHeadRotationComponent* headRot = localPlayer->getActorHeadRotationComponent();
    MobBodyRotationComponent* bodyRot = localPlayer->getMobBodyRotationComponent();
    if(!rotation)
        return;

    switch(rotMode) {
        case 0: {
            return;
            break;
        }
        case 1: {
            rotation->mPitch = rotAngle5.x;
            rotation->mYaw = rotAngle5.y;
            rotation->mOldPitch = rotAngle5.x;
            rotation->mOldYaw = rotAngle5.y;
            if(headRot)
                headRot->mHeadRot = rotAngle5.y;
            if(bodyRot)
                bodyRot->yBodyRot = rotAngle5.y;
            break;
        }

        case 2: {
            rotation->mYaw = rotAngle5.y;
            rotation->mPitch = rotAngle5.x;
            rotation->mOldYaw = rotAngle5.y;
            rotation->mOldPitch = rotAngle5.x;
            break;
        }
        case 3: {  
            if(!targetList.empty()) {
                float distanceXZ1 = localPlayer->getPos().dist(Vec3<float>(
                    targetList[0]->getPos().x, localPlayer->getPos().y, targetList[0]->getPos().z));
                Actor* target = targetList[0];
                if(!target || !target->getStateVectorComponent())
                    break;
                ActorRotationComponent* targetRot = target->getActorRotationComponent();
                if(!targetRot)
                    break;
                float targetYaw = targetRot->mYaw;
                float predictYaw = targetYaw + (headspeed - 90.0f);  
                if(distanceXZ1 < predictvalue) {
                    float predictRad = predictYaw * (PI / 180.0f);

                    Vec3<float> targetPos = target->getPos();
                    Vec3<float> backwardOffset(-cos(predictRad) * test, 0, -sin(predictRad) * test);
                    Vec3<float> backwardPos =
                        Vec3<float>(targetPos.x + backwardOffset.x, targetPos.y + backwardOffset.y,
                                    targetPos.z + backwardOffset.z);

                    rotAngle = localPlayer->getPos().CalcAngle(backwardPos).normAngles();
                    Vec3<float> aimPos = targetList[0]->getPos();
                    rotAngle2 = localPlayer->getPos().CalcAngle(aimPos).normAngles();

                    rotation->mYaw = rotAngle.y;
                    rotation->mPitch = rotAngle.x;

                } else {
                    Vec3<float> aimPos = targetList[0]->getPos();
                    rotAngle = localPlayer->getPos().CalcAngle(aimPos).normAngles();
                    rotAngle2 = localPlayer->getPos().CalcAngle(aimPos).normAngles();
                    rotation->mYaw = rotAngle.y;
                    rotation->mPitch = rotAngle.x;
                }
            }
            break;
        }
        case 4: {  
            if(targetList.empty())
                break;
            Vec2<float> finalAngle = localPlayer->getEyePos().CalcAngle(targetList[0]->getEyePos());
            static std::default_random_engine rng(std::random_device{}());
            std::uniform_real_distribution<float> yawJitter(-3.f, 3.f);
            std::uniform_real_distribution<float> pitchJitter(-2.f, 2.f);
            finalAngle.y += yawJitter(rng);
            finalAngle.x += pitchJitter(rng);
            finalAngle.x = std::clamp(finalAngle.x, -89.f, 89.f);
            rotation->mYaw = finalAngle.y;
            rotation->mPitch = finalAngle.x;
            rotation->mOldYaw = finalAngle.y;
            rotation->mOldPitch = finalAngle.x;
            if(headRot)
                headRot->mHeadRot = finalAngle.y;
            if(bodyRot)
                bodyRot->yBodyRot = finalAngle.y;
            break;
        }
        case 5: {  
            if(targetList.empty())
                break;
            static float t = 0.f;
            t += 0.15f;
            float angle = t * 2.f * PI / 5.f;
            float r = fmodf(t * 2.f, 2.f) < 1.f ? 8.f : 5.f;
            float offsetX = cos(angle) * r;
            float offsetZ = sin(angle) * r;
            StateVectorComponent* state = localPlayer->getStateVectorComponent();
            if(!state)
                break;
            Vec3<float> targetPos = targetList[0]->getPos();
            Vec3<float> newPos = targetPos + Vec3<float>(offsetX, 0, offsetZ);
            localPlayer->SetPosition(state, newPos);
            Vec2<float> finalAngle = localPlayer->getEyePos().CalcAngle(targetList[0]->getEyePos());
            rotation->mYaw = finalAngle.y;
            rotation->mPitch = finalAngle.x;
            rotation->mOldYaw = finalAngle.y;
            rotation->mOldPitch = finalAngle.x;
            if(headRot)
                headRot->mHeadRot = finalAngle.y;
            if(bodyRot)
                bodyRot->yBodyRot = finalAngle.y;
            break;
        }
        case 6:   
        case 8: {  
            if(targetList.empty())
                break;
            Vec3<float> targetPos = targetList[0]->getPos();
            Vec3<float> playerPos = localPlayer->getPos();
            static float circleAngle = 0.f;
            circleAngle += 0.05f;
            if(circleAngle > 2 * PI)
                circleAngle -= 2 * PI;
            float radius = 2.5f;
            float offsetX = cos(circleAngle) * radius;
            float offsetZ = sin(circleAngle) * radius;
            Vec3<float> moveDir = (targetPos + Vec3<float>(offsetX, 0, offsetZ)) - playerPos;
            moveDir.y = 0;
            float speed = 0.3f;
            StateVectorComponent* state = localPlayer->getStateVectorComponent();
            if(!state)
                break;
            float len = sqrt(moveDir.x * moveDir.x + moveDir.z * moveDir.z);
            if(len > 0.001f)
                moveDir = Vec3<float>(moveDir.x / len * speed, state->mVelocity.y,
                                      moveDir.z / len * speed);
            state->mVelocity = moveDir;
            Vec2<float> angle = playerPos.CalcAngle(targetPos).normAngles();
            rotation->mYaw = angle.y;
            rotation->mPitch = angle.x;
            rotation->mOldYaw = angle.y;
            rotation->mOldPitch = angle.x;
            if(headRot)
                headRot->mHeadRot = angle.y;
            if(bodyRot)
                bodyRot->yBodyRot = angle.y;
            localPlayer->setSprinting(true);
            Vec2<float> finalAngle = localPlayer->getEyePos().CalcAngle(targetList[0]->getEyePos());
            rotation->mYaw = finalAngle.y;
            rotation->mPitch = finalAngle.x;
            rotation->mOldYaw = finalAngle.y;
            rotation->mOldPitch = finalAngle.x;
            if(headRot)
                headRot->mHeadRot = finalAngle.y;
            if(bodyRot)
                bodyRot->yBodyRot = finalAngle.y;
            break;
        }
        case 7: {  
            if(targetList.empty())
                break;
            Vec2<float> angle = localPlayer->getPos().CalcAngle(targetList[0]->getPos()).normAngles();
            rotation->mYaw = angle.y;
            rotation->mPitch = angle.x;
            rotation->mOldYaw = angle.y;
            rotation->mOldPitch = angle.x;
            if(headRot)
                headRot->mHeadRot = angle.y;
            if(bodyRot)
                bodyRot->yBodyRot = angle.y;
            break;
        }
        case 9: {  
            if(targetList.empty())
                break;
            Vec2<float> desiredAngle =
                localPlayer->getEyePos().CalcAngle(targetList[0]->getEyePos()).normAngles();
            float headSmooth = 0.15f;
            float bodySmooth = 0.08f;
            float yawDiff = desiredAngle.y - rotation->mYaw;
            while(yawDiff > 180.f)
                yawDiff -= 360.f;
            while(yawDiff < -180.f)
                yawDiff += 360.f;
            rotation->mYaw += yawDiff * headSmooth;
            float pitchDiff = desiredAngle.x - rotation->mPitch;
            rotation->mPitch += pitchDiff * headSmooth;
            rotation->mOldYaw = rotation->mYaw;
            rotation->mOldPitch = rotation->mPitch;
            if(headRot)
                headRot->mHeadRot = rotation->mYaw;
            if(bodyRot) {
                float bodyYawDiff = rotation->mYaw - bodyRot->yBodyRot;
                while(bodyYawDiff > 180.f)
                    bodyYawDiff -= 360.f;
                while(bodyYawDiff < -180.f)
                    bodyYawDiff += 360.f;
                bodyRot->yBodyRot += bodyYawDiff * bodySmooth;
            }
            break;
        }
    }
}
void KillAura::onSendPacket(Packet* packet) {
    if(!packet || !shouldRot)
        return;

    if(rotMode == 0 && !Disabler::isAuraGuardActive())
        return;

    if(packet->getId() == PacketID::PlayerAuthInput) {
        PlayerAuthInputPacket* paip = static_cast<PlayerAuthInputPacket*>(packet);
        paip->mRot = rotAngle;
        paip->mYHeadRot = rotAngle.y;
    }
}
