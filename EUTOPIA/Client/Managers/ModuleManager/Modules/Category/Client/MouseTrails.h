#pragma once
#include "../../ModuleBase/Module.h"
#include <vector>

class MouseTrails : public Module {
private:
    struct TrailPoint {
        Vec2<float> pos;
        float time;  // ms (TimerUtil::getTime)
    };

    std::vector<TrailPoint> points;

    float length = 0.6f;    // trail'in ekranda kalma süresi (saniye)
    float thickness = 3.f;  // çizgi kalınlığı (px)
    int opacity = 200;      // 0-255
    bool fade = true;       // eski noktalar soldursun mu
    UIColor color = UIColor(255, 255, 255, 255);

public:
    MouseTrails();

    // RenderUtil::Render() içinde ClickGUI blur'undan SONRA çağrılır ki iz,
    // blur'un altında kalmasin.
    void Render();

    void onDisable() override;
};
