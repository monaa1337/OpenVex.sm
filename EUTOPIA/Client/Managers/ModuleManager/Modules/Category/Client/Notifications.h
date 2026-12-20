#pragma once
#include "../../ModuleBase/Module.h"

class Notifications : public Module {
   private:
    int outputMode = 0;  // 0: Notif, 1: Chat, 2: Both
    bool notifyToggles = true;
    bool ifVisible = false;

    int position = 0;
    int style = 0;
    float textSize = 1.0f;
    float bgOpacity = 0.86f;
    float durationSec = 3.f;

    int progressBarStyle = 0;
    bool barGlow = false;
    UIColor barColor = UIColor(35, 190, 200, 255);

    UIColor textColor = UIColor(255, 255, 255, 255);

   public:
    Notifications();

    bool runOnBackground() override;
    void onD2DRender() override;

    void addNotification(std::string message);

    inline bool notifyOnToggle() const { return notifyToggles; }
    inline bool showIfVisible() const { return ifVisible; }
    inline float getDurationSeconds() const { return durationSec; }
    inline int getOutputMode() const { return outputMode; }
};