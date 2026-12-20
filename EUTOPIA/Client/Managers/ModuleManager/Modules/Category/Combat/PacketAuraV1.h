#pragma once
#include "../../ModuleBase/Module.h"
#include <cstdint>
#include <vector>

class PacketAuraV1 final : public Module {
    float range = 5.f, cps = 15.f;
    int delay = 0, hitBurst = 1, packetAmount = 1, switchMode = 0, mode = 0;
    bool strafe = false, usePacket = true, hurttime = false, includeMobs = false;
    int delayCounter = 0;
    std::uint64_t lastAttackTime = 0;
    struct Candidate { Actor* actor; float distance; };
    std::vector<Candidate> targets;
    Vec2<float> look{}, bodyLook{};
    enum Rotation { NoneMode, StrafeMode, PredictMode };
    int rotationMode = StrafeMode;
    bool rotate = false, steering = false;
    Vec2<float> previousInput{}, writtenInput{};
    void releaseInput(LocalPlayer*);
    static int getBestWeaponSlot(Actor*) noexcept;
    static bool sendAttackPacket(Actor*, LocalPlayer*);
    void updateAim(LocalPlayer*, Actor*);
    bool ready(std::uint64_t now);
public:
    PacketAuraV1();
    std::string getModeText() override;
    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer*) override;
    void onUpdateRotation(LocalPlayer*) override;
};