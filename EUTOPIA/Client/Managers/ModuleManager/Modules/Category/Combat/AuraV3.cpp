#include "AuraV3.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../../../../../Utils/DrawUtil.h"
#include "../../../ModuleManager.h"

namespace {
constexpr float kTau = 6.2831853f;
constexpr float kPlayerStep = 0.32f;

float normaliseAngle(float angle) {
    angle = std::fmod(angle + kTau, kTau);
    if(angle < 0.f)
        angle += kTau;
    return angle;
}
}  // namespace

AuraV3::AuraV3() : Module("AuraV3", "Practice module with local dummies.", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Practice reach in blocks", &range, 5.f, 1.f,
                                            500.f));
    registerSetting(new SliderSetting<int>("Interval", "Delay", &interval, 1, 0, 20));
    registerSetting(new EnumSetting("Rotation Mode", "rot mode", {"Strafe", "Predict", "None"},
                                   &rotation, 0));
    registerSetting(new SliderSetting<float>("Strafe Distance", "x axis", &radius, 2.5f, 0.5f, 10.f));
    registerSetting(new SliderSetting<float>("Predict Distance", "predict dist", &prediction, 3.f,
                                            0.f, 15.f));
    registerSetting(new BoolSetting("Counter", "antihit", &counter, false));
    registerSetting(new BoolSetting("Hurttime", "Respect dummy recovery time", &hurt, false));
    registerSetting(new BoolSetting("AutoChase", "Move the marker toward distant dummies", &chase,
                                   false));
    registerSetting(new BoolSetting("Mobs", "Add three orange practice targets", &mobs, false));
    registerSetting(new SliderSetting<int>("HitChance", "Success probability per practice attempt",
                                          &chance, 100, 0, 100));
    registerSetting(new BoolSetting("Boost", "boostboost", &boost, false));
    registerSetting(new BoolSetting("Damage Boost", "dmg boost", &damage, false));
    registerSetting(
        new SliderSetting<int>("Hit Attempts", "Attempts per dummy per round", &attempts, 1, 1, 20));
    registerSetting(new SliderSetting<int>("Max Targets", "Dummies per round", &limit, 1, 1, 6));
}

std::string AuraV3::getModeText() {
    return "Practice";
}

void AuraV3::resetBots() {
    bots.fill(Dummy{});
    for(int i = 0; i < kDummyCount; ++i) {
        auto& b = bots[i];
        b.phase = i * 2.39996f;
        b.x = (kSpawnRadius + i * kSpawnStep) * std::cos(b.phase);
        b.y = (kSpawnRadius + i * kSpawnStep) * std::sin(b.phase);
    }
}

void AuraV3::onEnable() {
    resetBots();
    primary = -1;
    px = py = heading = 0.f;
    waitTicks = hits = points = 0;
    elapsed = 0;
    last = std::chrono::steady_clock::now();
}

void AuraV3::onDisable() {
    hits = points = 0;
    primary = -1;
}

void AuraV3::step() {
    const int count = mobs ? kDummyCount : 3;
    std::array<int, kDummyCount> order{};
    int alive = 0;

    auto dist = [&](int i) { return std::hypot(bots[i].x - px, bots[i].y - py); };

    for(int i = 0; i < count; ++i) {
        auto& b = bots[i];
        if(b.respawn > 0 && --b.respawn == 0)
            b.health = 20;
        if(b.cooldown > 0)
            --b.cooldown;
        b.phase = normaliseAngle(b.phase + (i % 2 ? -0.071f : 0.054f));
        b.x = (kSpawnRadius + i * kSpawnStep) * std::cos(b.phase);
        b.y = (kSpawnRadius + i * kSpawnStep) * std::sin(b.phase);
        if(!b.respawn)
            order[alive++] = i;
    }

    if(alive == 0) {
        primary = -1;
        return;
    }

    std::sort(order.begin(), order.begin() + alive, [&](int a, int b) { return dist(a) < dist(b); });

    if(primary < 0 || primary >= count || bots[primary].respawn || dist(primary) > range)
        primary = order[0];

    auto it = std::find(order.begin(), order.begin() + alive, primary);
    if(it != order.begin())
        std::iter_swap(order.begin(), it);

    auto& b = bots[primary];
    const float d = dist(primary);
    const float angle = std::atan2(b.y - py, b.x - px);

    if(rotation == 0 && (d <= range || chase)) {
        float radial = std::clamp((d - radius) * 0.8f, -1.f, 1.f);
        float side = std::sqrt(std::max(0.f, 1.f - radial * radial));
        if(counter && primary % 2 == 0)
            side = -side;
        px += kPlayerStep * (radial * std::cos(angle) - side * std::sin(angle));
        py += kPlayerStep * (radial * std::sin(angle) + side * std::cos(angle));
    } else if(chase && d > range) {
        px += kPlayerStep * std::cos(angle);
        py += kPlayerStep * std::sin(angle);
    }

    float x = b.x - px;
    float y = b.y - py;
    if(rotation == 1 && dist(primary) < prediction) {
        float offset = b.phase - 1.04719755f;
        x -= 2.5f * std::cos(offset);
        y -= 2.5f * std::sin(offset);
    }
    if(rotation != 2 && std::hypot(x, y) > 0.001f)
        heading = std::atan2(y, x);

    if(waitTicks > 0) {
        --waitTicks;
        return;
    }
    waitTicks = interval;

    std::uniform_int_distribution<int> roll(0, 99);
    int used = 0;
    for(int n = 0; n < alive && used < limit; ++n) {
        auto& target = bots[order[n]];
        if(dist(order[n]) > range || (hurt && target.cooldown))
            continue;
        ++used;
        for(int j = 0; j < attempts; ++j) {
            if(roll(rng) >= chance)
                continue;
            int loss = std::min(target.health, damage ? 10 : 1);
            target.health -= loss;
            points += loss;
            ++hits;
            target.cooldown = 10;
            if(target.health == 0) {
                target.respawn = 40;
                break;
            }
            if(hurt)
                break;
        }
    }
}

void AuraV3::onNormalTick(LocalPlayer* localPlayer) {
    (void)localPlayer;
    // The panel keeps its own clock and advances in onD2DRender.
}

void AuraV3::onD2DRender() {
    auto now = std::chrono::steady_clock::now();
    elapsed += std::min(0.25, std::chrono::duration<double>(now - last).count()) * (boost ? 2 : 1);
    last = now;
    while(elapsed >= 0.05) {
        elapsed -= 0.05;
        step();
    }

    const UIColor ink(225, 238, 255, 255), teal(65, 230, 190, 255), amber(255, 177, 90, 255);
    RenderUtil::fillRoundedRectangle({ 20, 60, 340, 432 }, UIColor(12, 20, 36, 235), 12);
    RenderUtil::drawText({ 36, 75 }, "AuraV3   /   LOCAL PRACTICE", teal, 0.95f);

    const float scale = 132.f / std::max(range, 7.f + std::hypot(px, py));
    const Vec2<float> origin(180, 245);
    RenderUtil::drawCircle(origin, UIColor(75, 115, 158, 210), range * scale, 1.5f);

    const int count = mobs ? kDummyCount : 3;
    for(int i = 0; i < count; ++i) {
        const auto& b = bots[i];
        if(b.respawn)
            continue;
        Vec2<float> p(180 + (b.x - px) * scale, 245 + (b.y - py) * scale);
        RenderUtil::fillCircle(p, i < 3 ? ink : amber, 4);
        if(i == primary)
            RenderUtil::drawCircle(p, teal, 8, 1.5f);
        RenderUtil::drawLine({ p.x - 10, p.y - 12 }, { p.x + 10, p.y - 12 }, UIColor(67, 76, 94, 255), 3);
        RenderUtil::drawLine({ p.x - 10, p.y - 12 }, { p.x - 10 + b.health, p.y - 12 }, teal, 3);
    }

    RenderUtil::fillCircle(origin, teal, 5);
    if(rotation != 2)
        RenderUtil::drawLine(origin, { 180 + 22 * std::cos(heading), 245 + 22 * std::sin(heading) },
                             teal, 2);

    RenderUtil::drawText({ 36, 398 }, "Hits " + std::to_string(hits) + "    Hearts " +
                                          std::to_string(points / 2) +
                                          (points % 2 ? ".5" : ".0") + (boost ? "    2x" : "    1x"),
                             ink, 0.85f, false);
}