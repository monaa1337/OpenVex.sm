#pragma once
#include <array>
#include <chrono>
#include <random>
#include <string>

#include "../../ModuleBase/Module.h"

class AuraV3 : public Module {
   private:
    struct Dummy {
        float x = 0.f, y = 0.f, phase = 0.f;
        int health = 20, cooldown = 0, respawn = 0;
    };

    static constexpr int kDummyCount = 6;
    static constexpr float kSpawnRadius = 3.f;
    static constexpr float kSpawnStep = 0.7f;

    std::array<Dummy, kDummyCount> bots{};
    float range = 5.f;
    float radius = 2.5f;
    float prediction = 3.f;
    int interval = 1;
    int rotation = 0;
    int chance = 100;
    int attempts = 1;
    int limit = 1;
    bool counter = false;
    bool hurt = false;
    bool chase = false;
    bool mobs = false;
    bool boost = false;
    bool damage = false;
    int primary = -1;
    int waitTicks = 0;
    int hits = 0;
    int points = 0;
    float px = 0.f;
    float py = 0.f;
    float heading = 0.f;
    double elapsed = 0;
    std::mt19937 rng{ std::random_device{}() };
    std::chrono::steady_clock::time_point last{};

    void step();
    void resetBots();

   public:
    AuraV3();
    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onD2DRender() override;
    std::string getModeText() override;
};