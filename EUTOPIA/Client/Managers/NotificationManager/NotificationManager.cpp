#include "NotificationManager.h"

#include <cmath>

#include "../../SDK/GlobalInstance.h"
#include "../../Utils/RenderUtil.h"
#include "../../Utils/TimerUtil.h"
#include "../ModuleManager/ModuleManager.h"
#include "../ModuleManager/Modules/Category/Client/Notifications.h"

void NotificationManager::Render() {
    auto* notifMod = ModuleManager::getModule<Notifications>();
    if(notifMod && notifMod->isEnabled())
        return;
    Render(1.f, 0.86f, UIColor(35, 190, 200, 255), UIColor(255, 255, 255, 255), 0,
           NotificationType::ROUNDED, 0, false);
}

void NotificationManager::Render(float textSize, float bgOpacity, UIColor barColor,
                                 UIColor textColor, int progressBarStyle, NotificationType globalStyle,
                                 int position, bool barGlow) {
    if(!GI::getGuiData())
        return;

    Vec2<float> windowSize = GI::getGuiData()->windowSizeReal;
    float textPaddingX = 4.f;
    float textPaddingY = 2.f;
    float cornerRadius = 6.f;
    float shadowOffset = 2.f;
    float offsetX = 12.f;
    float offsetY = 35.f;

    float currentY;
    if(position == 0)
        currentY = windowSize.y - offsetY;
    else
        currentY = offsetY;

    float dt = RenderUtil::deltaTime;

    for(int i = 0; i < (int)notifList.size(); i++) {
        auto& notif = notifList[i];
        if(!notif)
            continue;

        std::string message = notif->message;
        float textWidth = RenderUtil::getTextWidth(message, textSize);
        float textHeight = RenderUtil::getTextHeight("", textSize);
        float notifHeight = textHeight + (textPaddingY * 2.f);

        const float inTime = 0.35f;
        const float outTime = 0.2f;
        const float stayTime = notif->duration;

        notif->elapsedTime += dt;

        float startX = windowSize.x + 50.f;
        float targetX = windowSize.x - offsetX - textWidth - (textPaddingX * 2.f);

        float anim = 0.f;
        if(notif->elapsedTime < inTime) {
            float t = notif->elapsedTime / inTime;
            float easedT = 1.f - powf(1.f - t, 3.f);
            notif->pos.x = Math::lerp(startX, targetX, easedT);
            anim = easedT;
        } else if(notif->elapsedTime < inTime + stayTime) {
            notif->pos.x = targetX;
            anim = 1.f;
        } else {
            float outT = (notif->elapsedTime - (inTime + stayTime)) / outTime;
            if(outT >= 1.f) {
                delete notif;
                notifList.erase(notifList.begin() + i);
                i--;
                continue;
            }
            float easedOutT = powf(outT, 3.f);
            notif->pos.x = Math::lerp(targetX, startX, easedOutT);
            anim = 1.f - easedOutT;
        }

        float targetY;
        if(position == 0)
            targetY = currentY - notifHeight;
        else
            targetY = currentY;

        if(notif->elapsedTime <= dt * 2.f)
            notif->pos.y = targetY;
        notif->pos.y = Math::lerp(notif->pos.y, targetY, dt * 10.f);

        float spacing = 2.f + (2.f * textSize);
        float spaceOccupied = (notifHeight + spacing) * anim;
        if(position == 0)
            currentY -= spaceOccupied;
        else
            currentY += spaceOccupied;

        float alpha = anim;
        if(alpha > 1.f) alpha = 1.f;
        if(alpha < 0.f) alpha = 0.f;

        Vec4<float> rectPos = Vec4<float>(notif->pos.x, notif->pos.y,
                                          notif->pos.x + textWidth + (textPaddingX * 2.f),
                                          notif->pos.y + textHeight + (textPaddingY * 2.f));

        float progress = 0.f;
        if(notif->elapsedTime > inTime && notif->elapsedTime < inTime + stayTime)
            progress = 1.f - ((notif->elapsedTime - inTime) / stayTime);
        else if(notif->elapsedTime <= inTime)
            progress = 1.f;

        if(globalStyle == NotificationType::ROUNDED) {
            Vec4<float> shadowRect = Vec4<float>(rectPos.x + shadowOffset, rectPos.y + shadowOffset,
                                                 rectPos.z + shadowOffset, rectPos.w + shadowOffset);
            RenderUtil::fillRoundedRectangle(shadowRect, UIColor(0, 0, 0, (int)(50 * alpha)),
                                             cornerRadius);
            RenderUtil::fillRoundedRectangle(rectPos,
                                             UIColor(30, 30, 35, (int)(255 * bgOpacity * alpha)),
                                             cornerRadius);
            Vec4<float> gradientRect =
                Vec4<float>(rectPos.x, rectPos.y, rectPos.z, rectPos.y + 2.f);
            RenderUtil::fillRoundedRectangle(gradientRect,
                                             UIColor(50, 50, 55, (int)(100 * alpha)), cornerRadius);

            if(progress > 0.f) {
                Vec4<float> progressRect;
                if(progressBarStyle == 0) {
                    progressRect = Vec4<float>(rectPos.x, rectPos.w - 2.f,
                                               rectPos.x + (rectPos.z - rectPos.x) * progress,
                                               rectPos.w);
                } else if(progressBarStyle == 1) {
                    float width = (rectPos.z - rectPos.x) * progress;
                    float centerX = (rectPos.x + rectPos.z) / 2.f;
                    progressRect = Vec4<float>(centerX - width / 2.f, rectPos.w - 2.f,
                                               centerX + width / 2.f, rectPos.w);
                } else {
                    float width = (rectPos.z - rectPos.x) * progress;
                    progressRect = Vec4<float>(rectPos.z - width, rectPos.w - 2.f, rectPos.z,
                                               rectPos.w);
                }
                if(barGlow) {
                    Vec4<float> glowRect = Vec4<float>(progressRect.x - 2.f, progressRect.y - 2.f,
                                                       progressRect.z + 2.f, progressRect.w + 2.f);
                    RenderUtil::fillRoundedRectangle(
                        glowRect,
                        UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha * 0.4f)),
                        3.f);
                }
                RenderUtil::fillRoundedRectangle(
                    progressRect,
                    UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha)), 1.f);
            }
        } else if(globalStyle == NotificationType::RECTANGLE) {
            RenderUtil::fillRectangle(rectPos,
                                      UIColor(20, 20, 20, (int)(255 * bgOpacity * alpha)));
            if(progress > 0.f) {
                Vec4<float> progressRect;
                if(progressBarStyle == 0) {
                    progressRect = Vec4<float>(rectPos.x, rectPos.w - 2.f,
                                               rectPos.x + (rectPos.z - rectPos.x) * progress,
                                               rectPos.w);
                } else if(progressBarStyle == 1) {
                    float width = (rectPos.z - rectPos.x) * progress;
                    float centerX = (rectPos.x + rectPos.z) / 2.f;
                    progressRect = Vec4<float>(centerX - width / 2.f, rectPos.w - 2.f,
                                               centerX + width / 2.f, rectPos.w);
                } else {
                    float width = (rectPos.z - rectPos.x) * progress;
                    progressRect = Vec4<float>(rectPos.z - width, rectPos.w - 2.f, rectPos.z,
                                               rectPos.w);
                }
                if(barGlow) {
                    Vec4<float> glowRect = Vec4<float>(progressRect.x - 2.f, progressRect.y - 2.f,
                                                       progressRect.z + 2.f, progressRect.w + 2.f);
                    RenderUtil::fillRectangle(
                        glowRect,
                        UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha * 0.4f)));
                }
                RenderUtil::fillRectangle(
                    progressRect,
                    UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha)));
            }
        } else if(globalStyle == NotificationType::BORDERED) {
            float borderSize = 1.5f;
            RenderUtil::fillRoundedRectangle(
                Vec4<float>(rectPos.x - borderSize, rectPos.y - borderSize, rectPos.z + borderSize,
                            rectPos.w + borderSize),
                UIColor(textColor.r, textColor.g, textColor.b, (int)(textColor.a * alpha)),
                cornerRadius);
            RenderUtil::fillRoundedRectangle(rectPos,
                                             UIColor(20, 20, 20, (int)(255 * bgOpacity * alpha)),
                                             cornerRadius);
            if(progress > 0.f) {
                float barHeight = 2.f;
                float barPadding = 5.f;
                float availableWidth = (rectPos.z - rectPos.x) - (barPadding * 2.f);
                float currentWidth = availableWidth * progress;
                float centerX = (rectPos.x + rectPos.z) / 2.f;
                Vec4<float> progressRect;
                if(progressBarStyle == 0) {
                    float startX = rectPos.x + barPadding;
                    progressRect = Vec4<float>(startX, rectPos.w - barHeight - 2.f,
                                               startX + currentWidth, rectPos.w - 2.f);
                } else if(progressBarStyle == 1) {
                    progressRect = Vec4<float>(centerX - (currentWidth / 2.f),
                                               rectPos.w - barHeight - 2.f,
                                               centerX + (currentWidth / 2.f), rectPos.w - 2.f);
                } else {
                    float endX = rectPos.z - barPadding;
                    progressRect = Vec4<float>(endX - currentWidth, rectPos.w - barHeight - 2.f,
                                               endX, rectPos.w - 2.f);
                }
                if(barGlow) {
                    Vec4<float> glowRect = Vec4<float>(progressRect.x - 2.f, progressRect.y - 2.f,
                                                       progressRect.z + 2.f, progressRect.w + 2.f);
                    RenderUtil::fillRectangle(
                        glowRect,
                        UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha * 0.4f)));
                }
                RenderUtil::fillRectangle(
                    progressRect,
                    UIColor(barColor.r, barColor.g, barColor.b, (int)(barColor.a * alpha)));
            }
        }

        Vec2<float> textPos = Vec2<float>(rectPos.x + textPaddingX, rectPos.y + textPaddingY);
        RenderUtil::drawText(
            textPos, message,
            UIColor(textColor.r, textColor.g, textColor.b, (int)(textColor.a * alpha)), textSize);
    }
}