#define NOMINMAX
#include "AntiKA.h"

#include <Minecraft/Utils.h>
#include <Minecraft/TargetUtil.h>

#include <cmath>

#include "../../../../../../SDK/NetWork/MinecraftPacket.h"
#include "../../../../../../SDK/NetWork/PacketSender.h"
#include "../../../../../../SDK/NetWork/Packets/MovePlayerPacket.h"
#include "../../../../../../SDK/NetWork/Packets/SetActorMotionPacket.h"

#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif

static inline float maxf(float a, float b) {
    return (a > b) ? a : b;
}

static inline float clampf(float v, float lo, float hi) {
    if(v < lo)
        return lo;
    if(v > hi)
        return hi;
    return v;
}

AntiKA::AntiKA() : Module("AntiKA", "Anti-killaura desync and evasion", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Horizontal KB", "Horizontal knockback scale",
                                             &horizontalKB, 100.f, 0.f, 100.f));
    registerSetting(new SliderSetting<float>("Vertical KB", "Vertical knockback scale", &verticalKB,
                                             100.f, 0.f, 100.f));
    registerSetting(new BoolSetting("Only Hurt", "Apply only when hurt", &onlyHurt, false));
    registerSetting(
        new BoolSetting("Only Near Enemy", "Apply only near enemies", &onlyNearEnemy, false));

    registerSetting(new BoolSetting("Hitbox Evasion", "Shrink your hitbox", &hitboxEvasion, false));
    registerSetting(
        new BoolSetting("Hitbox Only Threat", "Only near threat", &hitboxOnlyThreat, false));
    registerSetting(
        new SliderSetting<float>("Hitbox Scale", "Hitbox scale", &hitboxScale, 1.f, 0.2f, 1.5f));
    registerSetting(new SliderSetting<float>("Min Hitbox", "Minimum hitbox width", &minHitbox,
                                             0.30f, 0.05f, 0.60f));
    registerSetting(new SliderSetting<float>("Trigger Range", "Enemy range check", &triggerRange,
                                             6.f, 1.f, 20.f));

    registerSetting(new BoolSetting("Burst Jitter", "Burst position jitter", &burstJitter, false));
    registerSetting(
        new BoolSetting("Random Jitter", "Randomize jitter direction", &randomJitter, false));
    registerSetting(
        new BoolSetting("Vertical Jitter", "Add vertical jitter", &verticalJitter, false));
    registerSetting(new SliderSetting<float>("Jitter Amount", "Jitter offset", &jitterAmount, 0.12f,
                                             0.f, 1.0f));
    registerSetting(new SliderSetting<float>("Jitter Delay", "Jitter delay (ms)", &jitterDelayMs,
                                             45.f, 0.f, 200.f));
    registerSetting(new SliderSetting<float>("Vertical Amount", "Vertical jitter amount",
                                             &verticalAmount, 0.03f, 0.f, 0.5f));

    registerSetting(
        new SliderSetting<int>("Spoof Count", "Extra spoof packets", &spoofCount, 3, 0, 10));

    registerSetting(new BoolSetting("Ghost Offset", "Enable ghost offset", &ghostOffset, false));
    registerSetting(new BoolSetting("Ghost Random", "Randomize ghost offset", &ghostRandom, false));
    registerSetting(
        new SliderSetting<float>("Ghost Radius", "Ghost radius", &ghostRadius, 0.45f, 0.f, 2.0f));
    registerSetting(
        new SliderSetting<float>("Ghost Y", "Ghost vertical offset", &ghostY, 0.04f, -1.f, 1.f));
    registerSetting(new SliderSetting<float>("Ghost Delay", "Ghost delay (ms)", &ghostDelayMs, 80.f,
                                             0.f, 200.f));
    registerSetting(new SliderSetting<float>("Ghost Reset", "Ghost reset (ms)", &ghostResetMs, 50.f,
                                             0.f, 200.f));

    registerSetting(
        new BoolSetting("Strafe Evasion", "Strafe around targets", &strafeEvasion, false));
    registerSetting(new SliderSetting<float>("Strafe Strength", "Strafe strength", &strafeStrength,
                                             0.12f, 0.f, 1.0f));
}

void AntiKA::onEnable() {
    hitboxApplied = false;
    hasSavedAABB = false;
    cachedThreat = nullptr;
    cachedHasThreat = false;
    burstTicksRemaining = 0;
    ghostActive = false;
    lastThreatUpdateMs = 0;
    lastJitterMs = 0;
    lastGhostMs = 0;
    lastStrafeSwitchMs = 0;
    strafeDir = 1;
}

void AntiKA::onDisable() {
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(localPlayer && hitboxApplied && hasSavedAABB) {
        localPlayer->setAABB(savedAABB);
    }
    hitboxApplied = false;
    hasSavedAABB = false;
}

void AntiKA::updateThreat(LocalPlayer* localPlayer) {
    if(!localPlayer || !localPlayer->level) {
        cachedThreat = nullptr;
        cachedHasThreat = false;
        return;
    }

    uint64_t now = TimerUtil::getCurrentMs();
    if(now - lastThreatUpdateMs < 50)
        return;
    lastThreatUpdateMs = now;

    float range = maxf(0.1f, triggerRange);
    cachedThreat = findThreat(localPlayer, range);
    cachedHasThreat = cachedThreat != nullptr;
}

Actor* AntiKA::findThreat(LocalPlayer* localPlayer, float range) {
    if(!localPlayer || !localPlayer->level)
        return nullptr;

    Actor* best = nullptr;
    float bestDist = range;
    for(auto& entity : localPlayer->level->getRuntimeActorList()) {
        if(!TargetUtil::isTargetValid(entity, false, range))
            continue;
        float dist = localPlayer->getPos().dist(entity->getPos());
        if(dist < bestDist) {
            bestDist = dist;
            best = entity;
        }
    }
    return best;
}

bool AntiKA::shouldEvade(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return false;

    updateThreat(localPlayer);

    if(onlyHurt) {
        int hurtTime = 0;
        if(auto* hurtComp = localPlayer->getMobHurtTimeComponent())
            hurtTime = hurtComp->mHurtTime;
        if(hurtTime <= 0)
            return false;
    }

    if(onlyNearEnemy && !cachedHasThreat)
        return false;

    return true;
}

bool AntiKA::shouldApplyHitbox(LocalPlayer* localPlayer) {
    if(!hitboxEvasion)
        return false;
    if(!shouldEvade(localPlayer))
        return false;
    if(hitboxOnlyThreat && !cachedHasThreat)
        return false;
    return true;
}

void AntiKA::applyHitbox(LocalPlayer* localPlayer, bool apply) {
    if(!localPlayer)
        return;

    if(apply) {
        if(!hitboxApplied) {
            savedAABB = localPlayer->getAABB(true);
            hasSavedAABB = true;
            hitboxApplied = true;
        }

        AABB baseRef = hasSavedAABB ? savedAABB : localPlayer->getAABB(true);
        AABB baseCurrent = localPlayer->getAABB(true);
        Vec3<float> pos = localPlayer->getPos();
        float widthX = baseRef.upper.x - baseRef.lower.x;
        float widthZ = baseRef.upper.z - baseRef.lower.z;
        float baseWidth = maxf(widthX, widthZ);
        float scaledWidth = maxf(minHitbox, baseWidth * hitboxScale);
        float halfWidth = scaledWidth * 0.5f;

        AABB newAABB;
        newAABB.lower.x = pos.x - halfWidth;
        newAABB.lower.z = pos.z - halfWidth;
        newAABB.upper.x = pos.x + halfWidth;
        newAABB.upper.z = pos.z + halfWidth;
        newAABB.lower.y = baseCurrent.lower.y;
        newAABB.upper.y = baseCurrent.upper.y;
        localPlayer->setAABB(newAABB);
    } else if(hitboxApplied && hasSavedAABB) {
        localPlayer->setAABB(savedAABB);
        hitboxApplied = false;
        hasSavedAABB = false;
    }
}

void AntiKA::applyStrafe(LocalPlayer* localPlayer, Actor* threat, uint64_t nowMs) {
    if(!localPlayer || !threat)
        return;

    if(nowMs - lastStrafeSwitchMs > 400) {
        strafeDir *= -1;
        lastStrafeSwitchMs = nowMs;
    }

    Vec3<float> toTarget = threat->getPos().sub(localPlayer->getPos());
    toTarget.y = 0.f;
    float len = std::sqrt((toTarget.x * toTarget.x) + (toTarget.z * toTarget.z));
    if(len < 0.001f)
        return;

    Vec3<float> dir(toTarget.x / len, 0.f, toTarget.z / len);
    Vec3<float> perp(-dir.z * (float)strafeDir, 0.f, dir.x * (float)strafeDir);

    auto* state = localPlayer->getStateVectorComponent();
    if(!state)
        return;

    state->mVelocity.x += perp.x * strafeStrength;
    state->mVelocity.z += perp.z * strafeStrength;
}

Vec3<float> AntiKA::computeJitterOffset(uint64_t nowMs) {
    bool jitterEnabled = burstJitter || randomJitter || verticalJitter;
    if(!jitterEnabled)
        return {0.f, 0.f, 0.f};

    auto makeOffset = [&]() -> Vec3<float> {
        float x = 0.f;
        float z = 0.f;
        float y = 0.f;

        if(burstJitter || randomJitter) {
            if(randomJitter) {
                float angle = Math::randomFloat(0.f, 2.f * PI);
                x = std::cos(angle) * jitterAmount;
                z = std::sin(angle) * jitterAmount;
            } else {
                jitterSign = !jitterSign;
                float s = jitterSign ? 1.f : -1.f;
                x = jitterAmount * s;
                z = -jitterAmount * s;
            }
        }

        if(verticalJitter) {
            if(randomJitter)
                y = Math::randomFloat(-verticalAmount, verticalAmount);
            else
                y = verticalAmount * (jitterSign ? 1.f : -1.f);
        }

        return {x, y, z};
    };

    uint64_t delayMs = static_cast<uint64_t>(maxf(1.f, jitterDelayMs));

    if(burstJitter) {
        if(nowMs - lastJitterMs >= delayMs) {
            lastJitterMs = nowMs;
            burstTicksRemaining = 3;
            cachedJitter = makeOffset();
        }

        if(burstTicksRemaining <= 0)
            return {0.f, 0.f, 0.f};

        burstTicksRemaining--;
        return cachedJitter;
    }

    if(nowMs - lastJitterMs >= delayMs) {
        lastJitterMs = nowMs;
        cachedJitter = makeOffset();
    }

    return cachedJitter;
}

Vec3<float> AntiKA::computeGhostOffset(uint64_t nowMs) {
    if(!ghostOffset || (ghostRadius <= 0.f && std::abs(ghostY) <= 0.0001f))
        return {0.f, 0.f, 0.f};

    uint64_t delayMs = static_cast<uint64_t>(maxf(1.f, ghostDelayMs));

    if(nowMs - lastGhostMs >= delayMs) {
        lastGhostMs = nowMs;
        float radius = ghostRandom ? Math::randomFloat(0.f, ghostRadius) : ghostRadius;
        float angle = ghostRandom ? Math::randomFloat(0.f, 2.f * PI) : 0.f;
        cachedGhost = {std::cos(angle) * radius, ghostY, std::sin(angle) * radius};
        ghostActive = true;
        ghostActiveUntil = nowMs + static_cast<uint64_t>(ghostResetMs);
    }

    if(ghostResetMs > 0.f && ghostActive && nowMs >= ghostActiveUntil) {
        ghostActive = false;
        return {0.f, 0.f, 0.f};
    }

    return ghostActive ? cachedGhost : Vec3<float>(0.f, 0.f, 0.f);
}

void AntiKA::sendSpoofPackets(const PlayerAuthInputPacket& basePkt, const Vec3<float>& offset) {
    if(spoofCount <= 0)
        return;

    PacketSender* sender = GI::getPacketSender();
    if(!sender)
        return;

    sendingSpoof = true;
    for(int i = 0; i < spoofCount; i++) {
        auto packet = MinecraftPacket::createPacket<PlayerAuthInputPacket>();
        if(!packet)
            continue;

        auto* newPkt = packet.get();
        *newPkt = basePkt;

        Vec3<float> extra = offset;
        if(randomJitter || ghostRandom) {
            extra.x += Math::randomFloat(-jitterAmount * 0.25f, jitterAmount * 0.25f);
            extra.z += Math::randomFloat(-jitterAmount * 0.25f, jitterAmount * 0.25f);
        }

        newPkt->mPos = newPkt->mPos + extra;
        newPkt->mPosDelta = newPkt->mPosDelta + extra;

        sender->sendToServer(newPkt);
    }
    sendingSpoof = false;
}

void AntiKA::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return;

    updateThreat(localPlayer);

    bool applyHB = shouldApplyHitbox(localPlayer);
    applyHitbox(localPlayer, applyHB);

    if(strafeEvasion && cachedThreat && shouldEvade(localPlayer)) {
        applyStrafe(localPlayer, cachedThreat, TimerUtil::getCurrentMs());
    }
}

void AntiKA::onReceivePacket(Packet* packet, bool* cancel) {
    if(!packet)
        return;

    if(packet->getId() != PacketID::SetActorMotion)
        return;

    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return;

    auto runtimeComponent = localPlayer->getRuntimeIDComponent();
    if(!runtimeComponent)
        return;

    auto* setMotion = reinterpret_cast<SetActorMotionPacket*>(packet);
    if(!setMotion)
        return;

    if(setMotion->mRuntimeID != runtimeComponent->mRuntimeID)
        return;

    if(!shouldEvade(localPlayer))
        return;

    float hScale = clampf(horizontalKB, 0.f, 100.f) / 100.f;
    float vScale = clampf(verticalKB, 0.f, 100.f) / 100.f;

    setMotion->mMotion.x *= hScale;
    setMotion->mMotion.z *= hScale;
    setMotion->mMotion.y *= vScale;
}

void AntiKA::onSendPacket(Packet* packet) {
    if(!packet || sendingSpoof)
        return;

    PacketID id = packet->getId();
    if(id != PacketID::PlayerAuthInput && id != PacketID::MovePlayer)
        return;

    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return;

    if(!shouldEvade(localPlayer))
        return;

    uint64_t nowMs = TimerUtil::getCurrentMs();
    Vec3<float> offset = computeJitterOffset(nowMs);
    Vec3<float> ghost = computeGhostOffset(nowMs);
    Vec3<float> totalOffset = offset + ghost;

    Vec3<float> zero(0.f, 0.f, 0.f);
    if(totalOffset == zero)
        return;

    if(id == PacketID::PlayerAuthInput) {
        auto* paip = static_cast<PlayerAuthInputPacket*>(packet);
        if(!paip)
            return;

        PlayerAuthInputPacket basePkt = *paip;
        paip->mPos = paip->mPos + totalOffset;
        paip->mPosDelta = paip->mPosDelta + totalOffset;

        sendSpoofPackets(basePkt, totalOffset);
        return;
    }

    if(id == PacketID::MovePlayer) {
        auto* movePkt = static_cast<MovePlayerPacket*>(packet);
        if(!movePkt)
            return;
        movePkt->mPos = movePkt->mPos + totalOffset;
    }
}