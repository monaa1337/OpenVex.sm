#pragma once
#include <string>
#include <vector>

#include "../../Utils/Maths.h"
#include "../../Utils/ColorUtil.h"

enum class NotificationType {
    RECTANGLE,
    ROUNDED,
    BORDERED
};

struct NotificationBase {
    std::string message;
    float duration;
    float elapsedTime;
    Vec2<float> pos;

    NotificationBase(std::string Message, float Duration = 3.f) {
        this->message = Message;
        this->duration = Duration;
        this->elapsedTime = 0.f;
        this->pos = Vec2<float>(0.f, 0.f);
    }
};

class NotificationManager {
   private:
    static inline std::vector<NotificationBase*> notifList;

   public:
    static inline void addNotification(std::string message, float duration) {
        notifList.push_back(new NotificationBase(message, duration));
    }
    static void Render();
    static void Render(float textSize, float bgOpacity, UIColor barColor, UIColor textColor,
                       int progressBarStyle, NotificationType globalStyle, int position,
                       bool barGlow = false);
};