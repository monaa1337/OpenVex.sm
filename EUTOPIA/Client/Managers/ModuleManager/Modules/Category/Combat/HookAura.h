#pragma once
#include "../../ModuleBase/Module.h"
#include <mutex>
#include <cstdint>

class HookAura final : public Module {
    float range{};
    int delay{};
    float aps{};
    int hitAttempts{};
    bool useHook{};
    float hookSpeed{};
    int rotMode{};
    int rotationSpeed{};
    int rotationAngle{};
    float axis{};
    float predict{};
    bool smooth{};
    float smoothSpeed{};
    bool boost{};
    float boostAmount{};
    float boostDelay{};
    bool flick{};
    bool forceCrit{};
    bool shouldCriticals{};
    float criticalVelocity{};
    bool strikeMode{};
    int maxTargets{};
    int hitChance{};
    bool randomize{};
    bool sprintReset{};
    bool autoSprint{};
    bool hurt{};
    int weapon{};
    bool rainMode = false, isRaining = false;
    bool eatStop{};
    bool noSwing{};
    bool visual{};
    int hitType{};
    int aim{};
    bool mobs{};

    struct Candidate { Actor* actor; float distance; };
    std::vector<Candidate> targets;
    Actor* locked = nullptr;
    Vec2<float> currentRot{}, rotAngle{}, previousInput{}, writtenInput{};
    Vec3<float> center{}, lockPoint{};
    float halfHeight = 0;
    bool active = false, shouldRot = false, didSprintReset = false;
    bool steering = false, sprintOwned = false, ring = false;
    int delayCounter = 0, hookCounter = 0;
    double lastAttack = 0, boostStart = 0;
    std::mutex renderMutex;
    static float wrapAngle(float);
    static Vec2<float> getRotationsTo(Vec3<float>, Vec3<float>);
    static Vec2<float> smoothRotations(Vec2<float>, Vec2<float>, float);
    bool isUnderRain(LocalPlayer*);
    int getTridentSlot();
    int getBestWeaponSlot(Actor*);
    void releaseInput(LocalPlayer*, bool movementOnly = false);
    void clearTarget();
    void track(LocalPlayer*, Actor*);
public:
    HookAura();
    std::string getModeText() override;
    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer*) override;
    void onUpdateRotation(LocalPlayer*) override;
    void onSendPacket(Packet*) override;
    void onReceivePacket(Packet*, bool*) override;
    void onLevelRender() override;
};
