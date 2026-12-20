#include "AntiLagBack.h"

#include <DrawUtil.h>

#include <algorithm>
#include <cmath>

#include "../../../../../../SDK/NetWork/MinecraftPacket.h"
#include "../../../../../../SDK/NetWork/PacketSender.h"
#include "LbReachV2.h"

bool shadow;

AntiLagBack::AntiLagBack() : Module("AntiLagBack", "Prevents desync", Category::MOVEMENT) {
    registerSetting(new BoolSetting("Show shadow", "Display the fake player", &shadow, false));
    currentX = 0.0f;
    currentY = 0.0f;
    currentZ = 0.0f;
}

void AntiLagBack::onEnable() {
    auto lp = Game.getLocalPlayer();
    if(lp) {
        Vec3<float> pos = lp->getPos();
        currentX = pos.x;
        currentY = pos.y;
        currentZ = pos.z;
    }
}

void AntiLagBack::onLevelRender() {
    auto lp = Game.getLocalPlayer();
    if(!lp || !lp->getStateVectorComponent())
        return;

    if(!LbReachV2::isTeleporting) {
        Vec3<float> realPos = lp->getPos();
        float dx = realPos.x - currentX;
        float dz = realPos.z - currentZ;
        float dist = sqrt(dx * dx + dz * dz);

        auto updateCoord = [](float& current, float target, float offset = 0.0f) {
            float diff = (target + offset) - current;
            float step = std::max(-8.05f, std::min(8.05f, diff));
            current += step;
        };

        float curlX = 0.0f;
        float curlZ = 0.0f;

        if(dist > 0.01f) {
            float baseCurl = 2.0f;
            float dirX = dx / dist;
            float dirZ = dz / dist;

            float repelFactor = (dist < 10.0f) ? (10.0f / (dist + 0.2f)) : 1.0f;
            float finalIntensity = baseCurl * repelFactor;

            curlX = -dirZ * finalIntensity;
            curlZ = dirX * finalIntensity;
        }

        updateCoord(currentX, realPos.x, curlX);
        updateCoord(currentY, realPos.y);
        updateCoord(currentZ, realPos.z, curlZ);

        auto packet = MinecraftPacket::createPacket(PacketID::PlayerAuthInput);
        if(!packet)
            return;
        auto* authPkt = reinterpret_cast<PlayerAuthInputPacket*>(packet.get());
        if(!authPkt)
            return;

        Vec2<float> rot = {0.f, 0.f};
        if(auto* rotComp = lp->getActorRotationComponent())
            rot = Vec2<float>(rotComp->mYaw, rotComp->mPitch);
        float headRot = rot.y;
        if(auto* headComp = lp->getActorHeadRotationComponent())
            headRot = headComp->mHeadRot;

        authPkt->mPos = {currentX, currentY, currentZ};
        authPkt->mPosDelta = {0.f, 0.f, 0.f};
        authPkt->mRot = rot;
        authPkt->mYHeadRot = headRot;
        authPkt->mInputMode = InputMode::Mouse;
        authPkt->mPlayMode = ClientPlayMode::Normal;
        authPkt->mInputData = AuthInputAction::NONE;
        authPkt->mClientTick = 0;

        if(auto* sender = Game.getPacketSender())
            sender->sendToServer(authPkt);
    }

    if(shadow) {
        float w = 0.6f / 2.0f;
        float h = 1.8f;
        AABB shadowBox;
        shadowBox.lower = {currentX - w, currentY, currentZ - w};
        shadowBox.upper = {currentX + w, currentY + h, currentZ + w};

        DrawUtil::drawBox3dFilled(shadowBox, UIColor(0, 0, 255, 40), UIColor(0, 0, 255, 135));
    }
}