#include "ChinaHat.h"

#include <DrawUtil.h>
#include <cmath>

ChinaHat::ChinaHat() : Module("ChinaHat", "Draws a hat above your head", Category::RENDER) {
    registerSetting(new ColorSetting("Color", "Hat color", &color, UIColor(255, 255, 255, 200)));
    registerSetting(new SliderSetting<float>("Size", "Hat size", &size, 0.8f, 0.2f, 3.0f));
}

void ChinaHat::onLevelRender() {
    LocalPlayer* lp = Game.getLocalPlayer();
    if(!lp || !lp->getStateVectorComponent())
        return;

    Vec3<float> base = lp->getEyePos().add(Vec3<float>(0.f, 0.15f, 0.f));

    const int layers = 6;
    const int segs = 16;
    Vec3<float> apex = base.add(Vec3<float>(0.f, layers * 0.07f + 0.05f, 0.f));

    // layered circles, radius shrinks faster toward top (pointed)
    for(int i = 0; i < layers; ++i) {
        float t = (float)i / (float)(layers - 1);
        float r = size * (1.f - t);
        r *= (1.f - t * 0.4f); // extra taper
        if(r < 0.02f) r = 0.02f;
        Vec3<float> center = base.add(Vec3<float>(0.f, i * 0.07f, 0.f));
        DrawUtil::drawCircle3d(center, r, color, segs);
    }

    // vertical lines from base circle to apex for pointed cone look
    for(int i = 0; i < 8; ++i) {
        float ang = (2.f * PI * i) / 8.f;
        Vec3<float> bp(base.x + size * cosf(ang), base.y, base.z + size * sinf(ang));
        DrawUtil::drawLine3d(bp, apex, color);
    }
}