#include "Lbreach.h"

bool LbReach::isTeleporting = false;

#include <DrawUtil.h>
#include <Windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>

#include "../../../../../../SDK/Core/Minecraft.h"
#include "../../../../../../SDK/Network/PacketSender.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"

static float lbReachCircleAnim = 0.f;
// s
static void drawStar8LbReach(const Vec3<float>& center, float radius, float rotation,
                             const UIColor& color) {
    constexpr int points = 8;
    constexpr int jump = 3;
    Vec3<float> verts[points];

    for(int i = 0; i < points; i++) {
        float angle = rotation + (2.f * 3.14159f * i) / points;
        verts[i] = {center.x + cosf(angle) * radius, center.y, center.z + sinf(angle) * radius};
    }

    for(int i = 0; i < points; i++) {
        int j = (i + jump) % points;
        DrawUtil::drawLine3d(verts[i], verts[j], color);
    }
}

static bool hasBlockBetweenLbReach(const Vec3<float>& from, const Vec3<float>& to) {
    auto* ci = GI::getClientInstance();
    if(!ci)
        return false;

    auto* region = ci->getRegion();
    if(!region)
        return false;

    Vec3<float> delta = to - from;
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if(dist < 0.01f)
        return false;

    int steps = std::max(2, (int)(dist / 0.35f));
    for(int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        Vec3<float> sample = {from.x + delta.x * t, from.y + delta.y * t, from.z + delta.z * t};

        BlockPos bp((int)std::floor(sample.x), (int)std::floor(sample.y), (int)std::floor(sample.z));
        Block* block = region->getBlock(bp);
        if(!block || !block->blockLegacy)
            continue;

        auto* legacy = block->blockLegacy;
        if(legacy->blockId == 0)
            continue;
        if(legacy->mMaterial && legacy->mMaterial->mIsLiquid)
            continue;
        bool isLeaf = (legacy->blockId >= 18 && legacy->blockId <= 19) ||
                      (legacy->blockId >= 161 && legacy->blockId <= 162);
        if(isLeaf || legacy->mSolid || (legacy->mMaterial && legacy->mMaterial->mIsBlockingMotion))
            return true;
    }

    return false;
}

static bool sendSingleAuthPosPacketLbReach(const Vec3<float>& pos) {
    if(!GI::getPacketSender())
        return false;

    auto mep = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
    auto* pkt = reinterpret_cast<PlayerAuthInputPacket*>(mep.get());

    pkt->mPos = pos;
    pkt->mPosDelta = {0.f, 0.f, 0.f};
    pkt->mRot = {0.f, 0.f};
    pkt->mYHeadRot = 0.f;
    pkt->mAnalogMoveVector = {0.f, 0.f};
    pkt->mMove = {0.f, 0.f};
    pkt->mInteractRots = {0.f, 0.f};
    pkt->mCameraOrientation = {0.f, 0.f, 0.f};
    pkt->mRawMoveVector = {0.f, 0.f};
    pkt->mInputData = AuthInputAction::NONE;
    pkt->mInputMode = InputMode::Mouse;
    pkt->mPlayMode = ClientPlayMode::Normal;
    pkt->mNewInteractionModel = NewInteractionModel::Classic;
    pkt->mClientTick = 0;
    pkt->TicksAlive = 0;
    pkt->mItemUseTransaction = nullptr;
    pkt->mPredictedVehicle = 0;

    GI::getPacketSender()->sendToServer(pkt);

    return true;
}

static bool sendNoFallPacket(const Vec3<float>& pos) {
    if(!GI::getPacketSender())
        return false;

    auto move = MinecraftPacket::createPacket(PacketID::MovePlayer);
    auto* movepkt = reinterpret_cast<MovePlayerPacket*>(move.get());
    movepkt->mPos = pos;
    movepkt->mOnGround = true;
    GI::getPacketSender()->sendToServer(movepkt);

    auto mep = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
    auto* pkt = reinterpret_cast<PlayerAuthInputPacket*>(mep.get());

    pkt->mPos = {pos.x, pos.y + 0.1f, pos.z};
    pkt->mPosDelta = {0.f, 0.f, 0.f};
    pkt->mRot = {0.f, 0.f};
    pkt->mYHeadRot = 0.f;
    pkt->mAnalogMoveVector = {0.f, 0.f};
    pkt->mMove = {0.f, 0.f};
    pkt->mInteractRots = {0.f, 0.f};
    pkt->mCameraOrientation = {0.f, 0.f, 0.f};
    pkt->mRawMoveVector = {0.f, 0.f};
    pkt->mInputData = AuthInputAction::NONE;
    pkt->mInputMode = InputMode::Mouse;
    pkt->mPlayMode = ClientPlayMode::Normal;
    pkt->mNewInteractionModel = NewInteractionModel::Classic;
    pkt->mClientTick = 0;
    pkt->TicksAlive = 0;
    pkt->mItemUseTransaction = nullptr;
    pkt->mPredictedVehicle = 0;

    GI::getPacketSender()->sendToServer(pkt);

    return true;
}

LbReach::LbReach() : Module("LBReachV3", "skid of darksm lbreachpro", Category::COMBAT) {
    registerSetting(
        new EnumSetting("Mode", "Activation mode", {"Press F", "Auto", "Left Click"}, &modeNZ, 0));
    registerSetting(new SliderSetting<float>("Step", "packet step size (blocks)", &tpspeed, 2.5f,
                                             0.5f, 10.f));
    registerSetting(
        new SliderSetting<float>("Range", "Target search range", &range, 50.f, 5.f, 300.f));
    registerSetting(
        new SliderSetting<float>("FOV", "attack field of view", &fov, 360.f, 30.f, 360.f));
    registerSetting(new SliderSetting<int>("Cooldown", "cooldown between tp-hits (ms)", &cooldownMs,
                                           500, 20, 2000));
    registerSetting(new SliderSetting<int>("HitsPerTP", "hits per teleport", &hitsPerTp, 1, 1, 10));
    registerSetting(
        new EnumSetting("Rotation", "rotation mode", {"None", "Silent", "Strafe"}, &rotation, 0));
    registerSetting(
        new SliderSetting<float>("RotSpeed", "rotation speed", &rotSpeed, 120.f, 10.f, 360.f));
    registerSetting(new BoolSetting(
        "NoFall Packet", "Sends classic noFall method Packet while reaching.(Still not good)", &noFallPacket,
        false));
    registerSetting(new BoolSetting("Criticals", "Sends criticals while reaching.", &crit, false));
}

std::string LbReach::getModeText() {
    return modeNZ == 0 ? "Press F" : (modeNZ == 1 ? "Auto" : "Left Click");
}

void LbReach::onEnable() {
    shouldRotate = false;
    lastActionMs = 0;
    noFallAlt = false;
}

void LbReach::onDisable() {
    shouldRotate = false;
    noFallAlt = false;
}

void LbReach::sendPosPacket(const Vec3<float>& pos) {
    sendSingleAuthPosPacketLbReach(pos);
}

void LbReach::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return;
    Level* level = localPlayer->level;
    GameMode* gm = localPlayer->gamemode;
    if(!level || !gm)
        return;

    bool shouldActivate = false;
    if(modeNZ == 0) {
        shouldActivate = (GetAsyncKeyState(0x46) & 0x8000) != 0;
    } else if(modeNZ == 1) {
        shouldActivate = true;
    } else if(modeNZ == 2) {
        shouldActivate = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    }

    if(!shouldActivate) {
        shouldRotate = false;
        return;
    }

    DWORD now = GetTickCount();
    if(now - lastActionMs < (DWORD)cooldownMs)
        return;

    Actor* closestTarget = nullptr;
    float minDistance = range;
    for(auto& actor : level->getRuntimeActorList()) {
        if(!TargetUtil::isTargetValid(actor, false))
            continue;
        float distance = actor->getEyePos().dist(localPlayer->getEyePos());
        if(distance >= minDistance)
            continue;
        if(fov < 360.f) {
            Vec3<float> diff = actor->getPos() - localPlayer->getPos();
            float targetYaw = std::atan2(diff.z, diff.x) * (180.f / 3.14159265f) - 90.f;
            auto* rotComp = localPlayer->getActorRotationComponent();
            if(rotComp) {
                float playerYaw = rotComp->mYaw;
                float deltaYaw = targetYaw - playerYaw;
                while(deltaYaw > 180.f)
                    deltaYaw -= 360.f;
                while(deltaYaw < -180.f)
                    deltaYaw += 360.f;
                if(std::abs(deltaYaw) > fov / 2.f)
                    continue;
            }
        }
        minDistance = distance;
        closestTarget = actor;
    }

    if(!closestTarget) {
        shouldRotate = false;
        return;
    }

    lastActionMs = now;

    Vec3<float> playerPos = localPlayer->getPos();
    Vec3<float> targetPos = closestTarget->getPos();

    Vec3<float> dirToTarget = targetPos - playerPos;
    float totalDist = std::sqrt(dirToTarget.x * dirToTarget.x + dirToTarget.y * dirToTarget.y +
                                dirToTarget.z * dirToTarget.z);
    if(totalDist < 0.01f)
        return;

    Vec3<float> dirNorm = Vec3<float>(dirToTarget.x / totalDist, dirToTarget.y / totalDist,
                                      dirToTarget.z / totalDist);

    constexpr float HIT_RANGE = 5.0f;
    float attackDist = totalDist - HIT_RANGE;
    if(attackDist < 0.f)
        attackDist = 0.f;

    Vec3<float> attackPos =
        Vec3<float>(playerPos.x + dirNorm.x * attackDist, playerPos.y + dirNorm.y * attackDist,
                    playerPos.z + dirNorm.z * attackDist);

    constexpr float BLOCKED_STEP = 3.0f;
    bool playerHigher = playerPos.y > targetPos.y;

    float fwdStep = tpspeed;
    bool fwdNoFall = false;
    float backStep = tpspeed;
    bool backNoFall = false;

    if(noFallPacket) {
        if(playerHigher) {
            fwdStep = BLOCKED_STEP;
            fwdNoFall = true;
        } else {
            backStep = BLOCKED_STEP;
            backNoFall = true;
        }
    }

    auto* ci = GI::getClientInstance();
    auto* sim = ci ? ci->minecraftSim : nullptr;

    if(sim) {
        sim->setSimTimer(50000.f);
        sim->setSimSpeed(50000.f / 20.f);
    }

    for(float d = 0.f; d < attackDist;) {
        float remaining = attackDist - d;
        float probeLen = std::min(std::max(fwdStep, BLOCKED_STEP), remaining);
        Vec3<float> probeEnd = Vec3<float>(playerPos.x + dirNorm.x * (d + probeLen),
                                           playerPos.y + dirNorm.y * (d + probeLen),
                                           playerPos.z + dirNorm.z * (d + probeLen));
        Vec3<float> probeStart = Vec3<float>(playerPos.x + dirNorm.x * d,
                                             playerPos.y + dirNorm.y * d,
                                             playerPos.z + dirNorm.z * d);
        bool blocked = hasBlockBetweenLbReach(probeStart, probeEnd);
        float stepSize = blocked ? BLOCKED_STEP : fwdStep;
        d += stepSize;
        if(d > attackDist)
            d = attackDist;
        Vec3<float> p = Vec3<float>(playerPos.x + dirNorm.x * d, playerPos.y + dirNorm.y * d,
                                    playerPos.z + dirNorm.z * d);
        sendPosPacket(p);
        if(fwdNoFall) {
            sendNoFallPacket(p);
        }
    }

    sendPosPacket(attackPos);

    if(sim) {
        sim->setSimTimer(20.f);
        sim->setSimSpeed(1.f);
    }

    if(rotation != 0) {
        rotAngle = attackPos.CalcAngle(targetPos);
        shouldRotate = true;
    }

    for(int i = 0; i < hitsPerTp; i++) {

if(crit) {
        auto mep = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
        auto* pkt = reinterpret_cast<PlayerAuthInputPacket*>(mep.get());
        pkt->mPos = attackPos;
        pkt->mPosDelta = {0.f, -0.1f, 0.f};
        pkt->mRot = {0.f, 0.f};
        pkt->mYHeadRot = 0.f;
        pkt->mAnalogMoveVector = {0.f, 0.f};
        pkt->mMove = {0.f, 0.f};
        pkt->mInteractRots = {0.f, 0.f};
        pkt->mCameraOrientation = {0.f, 0.f, 0.f};
        pkt->mRawMoveVector = {0.f, 0.f};
        pkt->mInputData = AuthInputAction::NONE;
        pkt->mInputMode = InputMode::Mouse;
        pkt->mPlayMode = ClientPlayMode::Normal;
        pkt->mNewInteractionModel = NewInteractionModel::Classic;
        pkt->mClientTick = 0;
        pkt->TicksAlive = 0;
        pkt->mItemUseTransaction = nullptr;
        pkt->mPredictedVehicle = 0;
        GI::getPacketSender()->sendToServer(pkt);
    }

        gm->attack(closestTarget);
        localPlayer->swing();
    }

    

    if(sim) {
        sim->setSimTimer(50000.f);
        sim->setSimSpeed(50000.f / 20.f);
    }

    Vec3<float> dirBack = Vec3<float>(-dirNorm.x, -dirNorm.y, -dirNorm.z);
    for(float d = 0.f; d < attackDist;) {
        float remaining = attackDist - d;
        float probeLen = std::min(std::max(backStep, BLOCKED_STEP), remaining);
        Vec3<float> probeEnd = Vec3<float>(attackPos.x + dirBack.x * (d + probeLen),
                                           attackPos.y + dirBack.y * (d + probeLen),
                                           attackPos.z + dirBack.z * (d + probeLen));
        Vec3<float> probeStart = Vec3<float>(attackPos.x + dirBack.x * d,
                                             attackPos.y + dirBack.y * d,
                                             attackPos.z + dirBack.z * d);
        bool blocked = hasBlockBetweenLbReach(probeStart, probeEnd);
        float stepSize = blocked ? BLOCKED_STEP : backStep;
        d += stepSize;
        if(d > attackDist)
            d = attackDist;
        Vec3<float> p = Vec3<float>(attackPos.x + dirBack.x * d, attackPos.y + dirBack.y * d,
                                    attackPos.z + dirBack.z * d);
        sendPosPacket(p);
        if(backNoFall) {
            sendNoFallPacket(p);
        }
    }

    sendPosPacket(playerPos);

    if(sim) {
        sim->setSimTimer(20.f);
        sim->setSimSpeed(1.f);
    }

    shouldRotate = false;
}

void LbReach::onUpdateRotation(LocalPlayer* player) {
    if(!shouldRotate || !player)
        return;
    if(rotation == 0)
        return;

    auto* rot = player->getActorRotationComponent();
    if(!rot)
        return;

    Vec2<float> targetAngle = rotAngle;
    if(targetAngle.x < -89.f)
        targetAngle.x = -89.f;
    if(targetAngle.x > 89.f)
        targetAngle.x = 89.f;

    if(rotation == 2) {
        float yawDiff = targetAngle.y - rot->mYaw;
        while(yawDiff > 180.f)
            yawDiff -= 360.f;
        while(yawDiff < -180.f)
            yawDiff += 360.f;
        float pitchDiff = targetAngle.x - rot->mPitch;
        float step = rotSpeed * 0.05f;
        if(std::abs(yawDiff) > step)
            yawDiff = (yawDiff > 0 ? step : -step);
        if(std::abs(pitchDiff) > step)
            pitchDiff = (pitchDiff > 0 ? step : -step);
        targetAngle.y = rot->mYaw + yawDiff;
        targetAngle.x = rot->mPitch + pitchDiff;
    }

    rot->mYaw = targetAngle.y;
    rot->mPitch = targetAngle.x;
    rot->mOldYaw = targetAngle.y;
    rot->mOldPitch = targetAngle.x;

    auto* head = player->getActorHeadRotationComponent();
    if(head) {
        head->mHeadRot = targetAngle.y;
    }

    auto* body = player->getMobBodyRotationComponent();
    if(body) {
        body->yBodyRot = targetAngle.y;
    }
}

void LbReach::onLevelRender() {
    auto lp = GI::getLocalPlayer();
    if(!lp)
        return;

    Level* level = lp->level;
    if(!level)
        return;

    lbReachCircleAnim += DrawUtil::deltaTime * 3.3f;

    Actor* closestTarget = nullptr;
    float minDistance = range;
    for(auto& actor : level->getRuntimeActorList()) {
        if(TargetUtil::isTargetValid(actor, false)) {
            float distance = actor->getEyePos().dist(lp->getEyePos());
            if(distance < minDistance) {
                minDistance = distance;
                closestTarget = actor;
            }
        }
    }

    if(closestTarget) {
        Vec3<float> targetPos = closestTarget->getPos();

        float yOffset = sinf(lbReachCircleAnim) * -0.5f + 2.f;

        Vec3<float> circleCenter = {targetPos.x, (targetPos.y - 2.5f) + yOffset, targetPos.z};

        constexpr float circleRadius = 0.9f;
        constexpr float starRadius = circleRadius;

        DrawUtil::drawCircle3d(circleCenter, circleRadius, UIColor(225, 225, 225, 255), 64);

        drawStar8LbReach(circleCenter, starRadius, 0.f, UIColor(225, 225, 225, 255));
    }
}
