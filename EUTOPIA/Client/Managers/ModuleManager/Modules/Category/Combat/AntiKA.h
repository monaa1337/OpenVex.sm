#pragma once
#include "../../../../../../SDK/NetWork/Packets/PlayerAuthInputPacket.h"
#include "../../ModuleBase/Module.h"

class AntiKA : public Module {
   private:
    float horizontalKB = 100.f;
    float verticalKB = 100.f;
    bool onlyHurt = false;
    bool onlyNearEnemy = false;

    bool hitboxEvasion = false;
    bool hitboxOnlyThreat = false;
    float hitboxScale = 1.f;
    float minHitbox = 0.30f;
    float triggerRange = 6.f;

    bool burstJitter = false;
    bool randomJitter = false;
    bool verticalJitter = false;
    float jitterAmount = 0.12f;
    float jitterDelayMs = 45.f;
    float verticalAmount = 0.03f;

    int spoofCount = 3;

    bool ghostOffset = false;
    bool ghostRandom = false;
    float ghostRadius = 0.45f;
    float ghostY = 0.04f;
    float ghostDelayMs = 80.f;
    float ghostResetMs = 50.f;

    bool strafeEvasion = false;
    float strafeStrength = 0.12f;

    bool hitboxApplied = false;
    bool hasSavedAABB = false;
    AABB savedAABB{};

    uint64_t lastThreatUpdateMs = 0;
    bool cachedHasThreat = false;
    Actor* cachedThreat = nullptr;

    uint64_t lastJitterMs = 0;
    int burstTicksRemaining = 0;
    Vec3<float> cachedJitter{};
    bool jitterSign = false;

    uint64_t lastGhostMs = 0;
    Vec3<float> cachedGhost{};
    bool ghostActive = false;
    uint64_t ghostActiveUntil = 0;

    uint64_t lastStrafeSwitchMs = 0;
    int strafeDir = 1;

    bool sendingSpoof = false;

    void updateThreat(LocalPlayer* localPlayer);
    Actor* findThreat(LocalPlayer* localPlayer, float range);
    bool shouldEvade(LocalPlayer* localPlayer);
    bool shouldApplyHitbox(LocalPlayer* localPlayer);
    void applyHitbox(LocalPlayer* localPlayer, bool apply);
    void applyStrafe(LocalPlayer* localPlayer, Actor* threat, uint64_t nowMs);
    Vec3<float> computeJitterOffset(uint64_t nowMs);
    Vec3<float> computeGhostOffset(uint64_t nowMs);
    void sendSpoofPackets(const PlayerAuthInputPacket& basePkt, const Vec3<float>& offset);

   public:
    AntiKA();

    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onReceivePacket(Packet* packet, bool* cancel) override;
    void onSendPacket(Packet* packet) override;
};