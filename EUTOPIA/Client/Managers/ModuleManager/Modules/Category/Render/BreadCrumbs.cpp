#include "BreadCrumbs.h"

#include <DrawUtil.h>
#include <cmath>

BreadCrumbs::BreadCrumbs() : Module("BreadCrumbs", "Leaves a trail behind you", Category::RENDER) {
    registerSetting(new ColorSetting("Color", "Trail color", &color, UIColor(255, 255, 255, 200)));
    registerSetting(new SliderSetting<float>("Size", "Dot size", &size, 0.15f, 0.05f, 1.0f));
    registerSetting(new SliderSetting<int>("Length", "Trail length", &length, 50, 5, 200));
    registerSetting(new EnumSetting("Style", "Trail style", {"Line", "Dots", "Stars", "Cross"}, &style, 0));
}

void BreadCrumbs::onEnable() {
    trail.clear();
}

void BreadCrumbs::onDisable() {
    trail.clear();
}

void BreadCrumbs::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer || !localPlayer->getStateVectorComponent())
        return;

    Vec3<float> pos = localPlayer->getPos();
    if(trail.empty() || pos.dist(trail.back()) > 0.05f)
        trail.push_back(pos);

    while(static_cast<int>(trail.size()) > length)
        trail.pop_front();
}

static void drawStar3d(const Vec3<float>& c, float r, const UIColor& col) {
    // 5-point star in horizontal plane
    const int pts = 5;
    for(int i = 0; i < pts; ++i) {
        float a1 = (2.f * PI * i) / pts;
        float a2 = (2.f * PI * (i + 2)) / pts;
        Vec3<float> p1(c.x + r * cosf(a1), c.y, c.z + r * sinf(a1));
        Vec3<float> p2(c.x + r * 0.4f * cosf(a1 + PI / pts), c.y, c.z + r * 0.4f * sinf(a1 + PI / pts));
        Vec3<float> p3(c.x + r * cosf(a2), c.y, c.z + r * sinf(a2));
        DrawUtil::drawLine3d(p1, p2, col);
        DrawUtil::drawLine3d(p2, p3, col);
    }
}

void BreadCrumbs::onLevelRender() {
    LocalPlayer* lp = Game.getLocalPlayer();
    if(!lp || trail.size() < 2)
        return;

    if(style == 0) {
        for(size_t i = 1; i < trail.size(); ++i)
            DrawUtil::drawLine3d(trail[i - 1], trail[i], color);
    } else if(style == 1) {
        for(auto& p : trail)
            DrawUtil::drawCircle3d(p, size, color, 8);
    } else if(style == 2) {
        for(auto& p : trail)
            drawStar3d(p, size * 2.f, color);
    } else {
        for(auto& p : trail) {
            Vec3<float> a = p.add(Vec3<float>(-size, 0.f, 0.f));
            Vec3<float> b = p.add(Vec3<float>(size, 0.f, 0.f));
            Vec3<float> c = p.add(Vec3<float>(0.f, 0.f, -size));
            Vec3<float> d = p.add(Vec3<float>(0.f, 0.f, size));
            DrawUtil::drawLine3d(a, b, color);
            DrawUtil::drawLine3d(c, d, color);
        }
    }
}