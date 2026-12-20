#include "Disabler.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../../../../../../SDK/NetWork/Packets/MovePlayerPacket.h"
#include "../../../../../../SDK/NetWork/Packets/PlayerAuthInputPacket.h"
#include "../../../ModuleManager.h"
#include "../Combat/AboveAura.h"
#include "../Combat/AutoKill.h"
#include "../Combat/KillAura.h"
#include "../Combat/KillAuraH.h"
#include "../Combat/MobAura.h"
#include "../Combat/PacketAura.h"
#include "../Combat/TPAura.h"
#include "../Movement/Fly.h"
#include "../Movement/FlyLB.h"

Disabler::Disabler() : Module("AcBypass", "AntiCheat Bypasser Module", Category::MISC) {
    registerSetting(
        new EnumSetting("Mode", "change mode", {"SML", "SM", "Skywars", "SMNew"}, &Mode, 0));

    registerSetting(new BoolSetting("Fly Bypass", "Prevent Fly kicks on Lifeboat", &lbFlyBypass,
                                    true));
    registerSetting(new BoolSetting("Aura Bypass", "Prevent Aura kicks on Lifeboat", &lbAuraBypass,
                                    true));
    registerSetting(new BoolSetting("LbReach Bypass", "Prevent LbReach kicks on Lifeboat",
                                    &lbReachBypass, true));
}

std::string Disabler::getModeText() {
    return "Lifeboat";
}

bool Disabler::anyFlyActive() {
    if(auto* fly = ModuleManager::getModule<Fly>(); fly && fly->isEnabled())
        return true;

    if(auto* flylb = ModuleManager::getModule<FlyLB>();
       flylb && flylb->isEnabled() && !flylb->isBypassEnabled())
        return true;

    return false;
}

bool Disabler::anyAuraActive() {
    if(auto* m = ModuleManager::getModule<KillAura>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<AboveAura>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<MobAura>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<PacketAura>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<TPAura>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<AutoKill>(); m && m->isEnabled())
        return true;
    if(auto* m = ModuleManager::getModule<KillAuraH2>(); m && m->isEnabled())
        return true;
    return false;
}

bool Disabler::isAuraGuardActive() {
    auto* dis = ModuleManager::getModule<Disabler>();
    return dis != nullptr && dis->isEnabled() && dis->lbAuraBypass;
}

void Disabler::applyMode(Packet* packet, bool external) {
    if(packet == nullptr)
        return;

    const PacketID id = packet->getId();
    const bool isAuthInput = id == PacketID::PlayerAuthInput;
    const bool isMovePlayer = id == PacketID::MovePlayer;

    if(!isAuthInput && !isMovePlayer)
        return;

    if(external) {
        if(isAuthInput) {
            auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
            if(lastClientTick > 0)
                paip->mClientTick = lastClientTick;
            if(Mode == 0 && lastTicksAlive > 0)
                paip->TicksAlive = lastTicksAlive;
        } else {
            auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
            if(lastMoveTick > 0)
                mpp->mTick = static_cast<uint64_t>(lastMoveTick);
            if(mpp->mPlayerID == 0) {
                if(auto* lp = GI::getLocalPlayer()) {
                    int64_t rid = lp->getRuntimeID();
                    if(rid > 0)
                        mpp->mPlayerID = rid;
                }
            }
        }
    }

    if(Mode == 0) {
        if(isAuthInput) {
            auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
            float perc = static_cast<float>(paip->mClientTick % 3) / 3.0f;
            float targetY = (perc < 0.5f) ? 0.02f : -0.02f;
            paip->mPos.y = Math::lerp(paip->mPos.y, paip->mPos.y + targetY, perc);
            paip->mMove.y = -(1.0f / 3.0f);
            if(paip->mClientTick % 3 == 0) {
                paip->mInputData |= static_cast<AuthInputAction>(
                    1ULL << static_cast<int>(PlayerAuthInputPacket::InputData::StartJumping));
            }
            paip->mInputData |= static_cast<AuthInputAction>(
                1ULL << static_cast<int>(PlayerAuthInputPacket::InputData::Jumping));
        } else {
            auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
            float perc = static_cast<float>(mpp->mTick % 3) / 3.0f;
            float targetY = (perc < 0.5f) ? 0.02f : -0.02f;
            mpp->mPos.y = Math::lerp(mpp->mPos.y, mpp->mPos.y + targetY, perc);
            mpp->mOnGround = true;
        }
        return;
    }

    if(Mode == 1) {
        if(isAuthInput) {
            auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
            paip->TicksAlive = 0;
        } else {
            auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
            mpp->mTeleportTick = 0;
            mpp->mRuntimeId = 0;
        }
        return;
    }

    if(Mode == 2) {
        if(isAuthInput) {
            auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
            paip->TicksAlive = 0;
        } else {
            auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
            mpp->mTeleportTick = 0;
            mpp->mRuntimeId = 0;
        }
        return;
    }

    if(Mode == 3) {
        constexpr int randTick = 1;
        if(isAuthInput) {
            auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
            paip->TicksAlive = randTick;
        } else {
            auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
            mpp->mTick = randTick;
            mpp->mTeleportTick = 0;
            mpp->mRuntimeId = 0;
        }
    }
}

void Disabler::applyLifeboatGuards(Packet* packet, bool external) {
    if(packet == nullptr)
        return;

    const PacketID id = packet->getId();

    if(id == PacketID::PlayerAuthInput) {
        auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
        if(paip == nullptr)
            return;

        if(lbFlyBypass && anyFlyActive()) {
            paip->mPos.y -= flyOffsetY;
            flyOffsetY += 0.012f;
            if(flyOffsetY >= 0.44f)
                flyOffsetY = 0.2f;
        }

        const bool auraGuard = lbAuraBypass && (external ? true : anyAuraActive());
        if(auraGuard) {
            if(!std::isfinite(paip->mRot.x))
                paip->mRot.x = lastPitch;
            if(!std::isfinite(paip->mRot.y))
                paip->mRot.y = lastYaw;

            paip->mRot.x = std::clamp(paip->mRot.x, -89.f, 89.f);
            while(paip->mRot.y > 180.f)
                paip->mRot.y -= 360.f;
            while(paip->mRot.y < -180.f)
                paip->mRot.y += 360.f;

            if(hasLastRot) {
                float yawDelta = paip->mRot.y - lastYaw;
                while(yawDelta > 180.f)
                    yawDelta -= 360.f;
                while(yawDelta < -180.f)
                    yawDelta += 360.f;
                float pitchDelta = paip->mRot.x - lastPitch;

                constexpr float MAX_YAW_STEP = 45.f;
                constexpr float MAX_PITCH_STEP = 30.f;
                yawDelta = std::clamp(yawDelta, -MAX_YAW_STEP, MAX_YAW_STEP);
                pitchDelta = std::clamp(pitchDelta, -MAX_PITCH_STEP, MAX_PITCH_STEP);

                paip->mRot.y = lastYaw + yawDelta;
                paip->mRot.x = lastPitch + pitchDelta;
                while(paip->mRot.y > 180.f)
                    paip->mRot.y -= 360.f;
                while(paip->mRot.y < -180.f)
                    paip->mRot.y += 360.f;
            }

            paip->mYHeadRot = paip->mRot.y;
        }

        if(!external || auraGuard || lbReachBypass) {
            lastYaw = paip->mRot.y;
            lastPitch = paip->mRot.x;
            hasLastRot = true;
        }
    } else if(id == PacketID::MovePlayer) {
        auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
        if(mpp == nullptr)
            return;

        if(lbFlyBypass && anyFlyActive()) {
            mpp->mOnGround = true;
        }
    }
}

void Disabler::onSendPacket(Packet* packet) {
    applyMode(packet, false);
}

void Disabler::onPostSendPacket(Packet* packet) {
    if(packet == nullptr)
        return;

    applyLifeboatGuards(packet, false);

    const PacketID id = packet->getId();
    if(id == PacketID::PlayerAuthInput) {
        auto* paip = reinterpret_cast<PlayerAuthInputPacket*>(packet);
        lastClientTick = static_cast<int64_t>(paip->mClientTick);
        lastTicksAlive = static_cast<int32_t>(paip->TicksAlive);
    } else if(id == PacketID::MovePlayer) {
        auto* mpp = reinterpret_cast<MovePlayerPacket*>(packet);
        lastMoveTick = static_cast<int64_t>(mpp->mTick);
    }
}

void Disabler::sanitizeExternalPacket(Packet* packet) {
    if(packet == nullptr)
        return;

    auto* dis = ModuleManager::getModule<Disabler>();
    if(dis == nullptr || !dis->isEnabled() || !dis->lbReachBypass)
        return;

    dis->applyMode(packet, true);
    dis->applyLifeboatGuards(packet, true);
}
