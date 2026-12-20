#include "AntiHit.h"

#include <DrawUtil.h>
#include <Minecraft/Utils.h>

#include "../../../../../../SDK/Network/PacketSender.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"

AntiHit::AntiHit() : Module("LBReachV1", "exp", Category::COMBAT) {
    registerSetting(
        new SliderSetting<float>("Reach", "Total Reach", &longReach, 50.0f, 5.0f, 150.0f));
    registerSetting(new EnumSetting("Hit mode", "How to hit target", {"Press F", "Auto"}, &hitmode, 0));
    registerSetting(new SliderSetting<float>("Delay (ms)", "Hit delay (lower delay can cause kicks)",
                                             &delayhit, 250.f, 100.f, 250.f));
}

bool AntiHit::isTeleporting = false;

void AntiHit::onEnable() {
    isTeleporting = false;
    lastAttackTime = std::chrono::steady_clock::time_point{};
}

void AntiHit::onDisable() {
    isTeleporting = false;
    Utils::resetTimer();
}

void AntiHit::onLevelRender() {
    auto lp = Game.getLocalPlayer();
    if(!lp || !lp->level || !lp->gamemode || !lp->getStateVectorComponent())
        return;
    if(isTeleporting)
        return;

    Actor* target = nullptr;
    float scan = longReach;
    for(auto& actor : lp->level->getRuntimeActorList()) {
        if(!actor || actor == lp || !actor->getStateVectorComponent())
            continue;
        if(!actor->isAlive())
            continue;
        if(TargetUtil::isTargetValid(actor, false)) {
            float d = actor->getPos().dist(lp->getPos());
            if(d < scan) {
                scan = d;
                target = actor;
            }
        }
    }

    bool shouldAttack = false;
    if(hitmode == 0) {
        if(GetAsyncKeyState(0x46) & 0x8000)
            shouldAttack = true;
    } else {
        shouldAttack = true;
    }

    if(!shouldAttack || !target || !target->isAlive())
        return;

    auto currentTime = std::chrono::steady_clock::now();
    if(lastAttackTime.time_since_epoch().count() != 0) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime -
                                                                           lastAttackTime)
                           .count();
        if(elapsed < delayhit)
            return;
    }

    lastAttackTime = currentTime;
    AntiHit::isTeleporting = true;

    Vec3<float> start = lp->getPos();
    Vec3<float> end = target->getPos();

    float dist = start.dist(end);
    float step = 3.f;
    int packets = static_cast<int>(dist / step);
    if(packets < 1)
        packets = 1;

    Utils::setTimer(50000.f);
    for(int i = 1; i <= packets; i++) {
        float r = static_cast<float>(i) / static_cast<float>(packets);
        sendPos({start.x + (end.x - start.x) * r, start.y + (end.y - start.y) * r,
                 start.z + (end.z - start.z) * r});
    }

    sendPos(end);
    Utils::resetTimer();

    if(lp->gamemode && target->isAlive()) {
        lp->gamemode->attack(target);
        lp->swing();
    }

    Utils::setTimer(50000.f);
    for(int i = packets; i >= 0; i--) {
        float r = static_cast<float>(i) / static_cast<float>(packets);
        sendPos({start.x + (end.x - start.x) * r, start.y + (end.y - start.y) * r,
                 start.z + (end.z - start.z) * r});
    }

    Utils::resetTimer();
    AntiHit::isTeleporting = false;
}

void AntiHit::sendPos(Vec3<float> p) {
    auto lp = Game.getLocalPlayer();
    if(!lp || !lp->getStateVectorComponent())
        return;

    auto sender = Game.getPacketSender();
    if(!sender)
        return;

    Vec2<float> rot = {0.f, 0.f};
    if(auto* rotComp = lp->getActorRotationComponent())
        rot = Vec2<float>(rotComp->mYaw, rotComp->mPitch);
    float headRot = rot.y;
    if(auto* headComp = lp->getActorHeadRotationComponent())
        headRot = headComp->mHeadRot;

    auto mep = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
    if(!mep)
        return;
    auto* pkt = reinterpret_cast<PlayerAuthInputPacket*>(mep.get());
    if(!pkt)
        return;

    pkt->mPos = p;
    pkt->mPosDelta = {0.f, 0.f, 0.f};
    pkt->mRot = rot;
    pkt->mYHeadRot = headRot;
    pkt->mInputMode = InputMode::Mouse;
    pkt->mPlayMode = ClientPlayMode::Normal;
    pkt->mInputData = AuthInputAction::NONE;
    pkt->mClientTick = 0;
    sender->sendToServer(pkt);

    auto move = MinecraftPacket::createPacket(PacketID::MovePlayer);
    if(!move)
        return;
    auto* movepkt = reinterpret_cast<MovePlayerPacket*>(move.get());
    if(!movepkt)
        return;
    movepkt->mPos = p;
    movepkt->mRot = rot;
    movepkt->mOnGround = true;
    sender->sendToServer(movepkt);

    auto mep2 = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
    if(!mep2)
        return;
    auto* pkt2 = reinterpret_cast<PlayerAuthInputPacket*>(mep2.get());
    if(!pkt2)
        return;

    pkt2->mPos = {p.x, p.y + 0.1f, p.z};
    pkt2->mPosDelta = {0.f, 0.f, 0.f};
    pkt2->mRot = rot;
    pkt2->mYHeadRot = headRot;
    pkt2->mAnalogMoveVector = {0.f, 0.f};
    pkt2->mMove = {0.f, 0.f};
    pkt2->mInteractRots = {0.f, 0.f};
    pkt2->mCameraOrientation = {0.f, 0.f, 0.f};
    pkt2->mRawMoveVector = {0.f, 0.f};
    pkt2->mInputData = AuthInputAction::NONE;
    pkt2->mInputMode = InputMode::Mouse;
    pkt2->mPlayMode = ClientPlayMode::Normal;
    pkt2->mNewInteractionModel = NewInteractionModel::Classic;
    pkt2->mClientTick = 0;
    pkt2->TicksAlive = 0;
    pkt2->mItemUseTransaction = nullptr;
    pkt2->mPredictedVehicle = 0;
    sender->sendToServer(pkt2);
}