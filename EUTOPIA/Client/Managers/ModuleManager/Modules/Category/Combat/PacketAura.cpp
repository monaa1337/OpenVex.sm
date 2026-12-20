#include "PacketAura.h"

#include <Minecraft/Utils.h>

#include <algorithm>

#include "../../../../../../SDK/Network/PacketSender.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../Misc/Disabler.h"

PacketAura::PacketAura()
    : Module("AuraPV2", "Attacks entities around you using spoofed packets", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Range in which targets will be hit", &range,
                                             6.f, 1.f, 150.f));
    registerSetting(new SliderSetting<float>("WallRange", "Range through walls", &wallRange,
                                             0.f, 0.f, 150.f));
    registerSetting(new SliderSetting<float>("APS", "Attacks per second", &apsValue, 10.f, 1.f,
                                             100.f));
    registerSetting(new SliderSetting<int>("Packets", "Packets sent per attack (high values may kick)",
                                           &packetCount, 1, 1, 20));
    registerSetting(new BoolSetting("Mobs", "Attack mobs", &includeMobs, false));
    registerSetting(new BoolSetting("Multi", "Attack all targets in range", &multi, false));
    registerSetting(new BoolSetting("Swing", "Play swing animation", &swing, true));
}

void PacketAura::onEnable() {
    targetList.clear();
    lastAttackTime = std::chrono::steady_clock::time_point{};
}

void PacketAura::onDisable() {
    targetList.clear();
    lastAttackTime = std::chrono::steady_clock::time_point{};
    Utils::resetTimer();
}

void PacketAura::sendPos(Vec3<float> p) {
    LocalPlayer* lp = Game.getLocalPlayer();
    if(!lp || !lp->getStateVectorComponent())
        return;

    PacketSender* sender = Game.getPacketSender();
    if(!sender)
        return;

    Vec2<float> rot = lp->getRotation();
    float headRot = rot.y;
    if(ActorHeadRotationComponent* headComp = lp->getActorHeadRotationComponent())
        headRot = headComp->mHeadRot;

    auto authPkt = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
    if(!authPkt)
        return;
    auto* auth = reinterpret_cast<PlayerAuthInputPacket*>(authPkt.get());
    if(!auth)
        return;

    auth->mPos = p;
    auth->mPosDelta = {0.f, 0.f, 0.f};
    auth->mRot = rot;
    auth->mYHeadRot = headRot;
    auth->mInputMode = InputMode::Mouse;
    auth->mPlayMode = ClientPlayMode::Normal;
    auth->mInputData = AuthInputAction::NONE;
    auth->mClientTick = 0;

    Disabler::sanitizeExternalPacket(auth);
    sender->sendToServer(auth);

    auto movePkt = MinecraftPacket::createPacket(PacketID::MovePlayer);
    if(!movePkt)
        return;
    auto* move = reinterpret_cast<MovePlayerPacket*>(movePkt.get());
    if(!move)
        return;
    move->mPos = p;
    move->mRot = rot;
    move->mOnGround = true;
    Disabler::sanitizeExternalPacket(move);
    sender->sendToServer(move);
}

void PacketAura::attackTarget(LocalPlayer* player, Actor* target) {
    if(!player || !target || !player->gamemode)
        return;

    Vec3<float> start = player->getPos();
    Vec3<float> end = target->getPos();

    Utils::setTimer(50000.f);
    for(int i = 0; i < packetCount; ++i)
        sendPos(end);

    player->gamemode->attack(target);
    if(swing)
        player->swing();

    sendPos(start);
    Utils::resetTimer();
}

void PacketAura::onNormalTick(LocalPlayer* player) {
    if(!player || !player->level || !player->gamemode)
        return;
    if(!player->getStateVectorComponent() || !player->getAABBShapeComponent())
        return;

    Level* level = player->level;
    BlockSource* region = GI::getRegion();

    targetList.clear();
    for(auto& entity : level->getRuntimeActorList()) {
        if(!entity || entity == player || !entity->getStateVectorComponent() ||
           !entity->getAABBShapeComponent())
            continue;
        if(!TargetUtil::isTargetValid(entity, includeMobs))
            continue;

        float rangeCheck = range;
        if(region && region->getSeenPercent(player->getEyePos(), entity->getAABB(true)) == 0.0f)
            rangeCheck = wallRange;

        if(player->getPos().dist(entity->getPos()) <= rangeCheck)
            targetList.push_back(entity);
    }

    if(targetList.empty())
        return;

    std::sort(targetList.begin(), targetList.end(), [&](Actor* a, Actor* b) {
        return a->getPos().dist(player->getPos()) < b->getPos().dist(player->getPos());
    });

    auto now = std::chrono::steady_clock::now();
    long long delay = apsValue > 0.f ? static_cast<long long>(1000.f / apsValue) : 0;
    if(lastAttackTime.time_since_epoch().count() != 0) {
        auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - lastAttackTime).count();
        if(elapsed < delay)
            return;
    }
    lastAttackTime = now;

    if(multi) {
        for(auto& target : targetList)
            attackTarget(player, target);
    } else {
        attackTarget(player, targetList[0]);
    }
}
