#include "MouseTrails.h"

#include <algorithm>

MouseTrails::MouseTrails() : Module("MouseTrails", "Draws a trail behind the mouse cursor",
                                    Category::CLIENT) {
    registerSetting(
        new SliderSetting<float>("Length", "How long the trail stays on screen", &length, 0.6f,
                                 0.1f, 3.f));
    registerSetting(
        new SliderSetting<float>("Thickness", "Trail line thickness", &thickness, 3.f, 1.f, 12.f));
    registerSetting(new SliderSetting<int>("Opacity", "NULL", &opacity, 200, 0, 255));
    registerSetting(new BoolSetting("Fade", "Older points fade out", &fade, true));
    registerSetting(new ColorSetting("Color", "NULL", &color, UIColor(255, 255, 255, 255)));
}

void MouseTrails::onDisable() {
    points.clear();
}

void MouseTrails::Render() {
    float now = RenderUtil::getTime();  // ms
    float maxAge = length * 1000.f;
    if(maxAge < 1.f)
        maxAge = 1.f;

    Vec2<float> mousePos = RenderUtil::mpos;

    Vec2<float> winSize(1920.f, 1080.f);
    if(GI::getGuiData() != nullptr) {
        winSize = GI::getGuiData()->windowSizeReal;
    }

    // Scroll sirasinda mpos (0,0)'a sifirlanabiliyor; bu durumda yeni nokta ekleme.
    bool isBogusOrigin = (mousePos.x == 0.f && mousePos.y == 0.f);
    if(isBogusOrigin && !points.empty()) {
        Vec2<float> lastReal = points.back().pos;
        if(lastReal.x * lastReal.x + lastReal.y * lastReal.y <= 100.f)
            isBogusOrigin = false;
    }
    if(mousePos.x < 0.f || mousePos.y < 0.f || mousePos.x > winSize.x ||
       mousePos.y > winSize.y) {
        isBogusOrigin = true;
    }

    // Fare hareket ettiyse yeni nokta ekle (durağan farede iz birikmesin).
    if(isBogusOrigin) {
        // Gecersiz/sifirlanmis konum: yeni nokta ekleme, mevcut iz normal sekilde solsun.
    } else if(points.empty()) {
        points.push_back({mousePos, now});
    } else {
        Vec2<float> last = points.back().pos;
        float dx = mousePos.x - last.x;
        float dy = mousePos.y - last.y;
        float distSq = dx * dx + dy * dy;
        float maxJump = std::max(winSize.x, winSize.y) * 0.35f;
        if(distSq > maxJump * maxJump) {
            // Ani isinlanmada eski izi kir ki arada uzun cizgi olusmasin.
            points.clear();
            points.push_back({mousePos, now});
        } else if(distSq >= 0.25f) {  // ~0.5px
            points.push_back({mousePos, now});
        }
    }

    // Süresi dolan noktaları at.
    while(!points.empty() && now - points.front().time > maxAge)
        points.erase(points.begin());

    // Güvenlik sınırı (fps dip'lerinde tasmayı önler).
    if(points.size() > 512)
        points.erase(points.begin(), points.end() - 512);

    if(points.size() < 2)
        return;

    for(size_t i = 1; i < points.size(); i++) {
        float age = now - points[i].time;
        if(age < 0.f)
            age = 0.f;

        float life = 1.f;
        if(fade) {
            life = 1.f - age / maxAge;
            if(life <= 0.f)
                continue;
        }

        UIColor segmentColor = color;
        int a = (int)((float)opacity * life);
        if(a > 255)
            a = 255;
        segmentColor.a = (uint8_t)a;

        RenderUtil::drawLine(points[i - 1].pos, points[i].pos, segmentColor, thickness);
    }
}
