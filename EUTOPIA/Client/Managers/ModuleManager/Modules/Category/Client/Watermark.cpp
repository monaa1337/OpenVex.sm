#include "Watermark.h"

#include "../../../ModuleManager.h"
#include "ColorsMod.h"

Watermark::Watermark() : Module("Watermark", "Draws Vex.sm watermark", Category::CLIENT) {}

void Watermark::onD2DRender() {
    ClientInstance* ci = GI::getClientInstance();
    if(!ci || !ci->guiData)
        return;
    Vec2<float> windowSize = ci->guiData->windowSizeReal;

    const std::string text = "Vex.sm";
    const std::string subText = "1.21.9x";

    float scale = 2.f;
    float stretchX = 1.28f;
    float compressY = 0.72f;

    float textSize = 1.0f * scale;

    float paddingX = 10.f * scale;
    float paddingY = 4.f * scale * compressY;

    float border = 3.f;

    float textW = RenderUtil::getTextWidth(text, textSize);
    float textH = RenderUtil::getTextHeight(text, textSize);

    float boxW = (textW * stretchX) + paddingX * 2.f;
    float boxH = (textH * compressY) + paddingY * 2.f;

    float offsetX = windowSize.x * 0.005f;
    float offsetY = windowSize.y * 0.02f;

    float x = offsetX;
    float y = offsetY;

    Vec4<float> rect(x, y, x + boxW, y + boxH);

    UIColor mainColor(255, 255, 255);
    Colors* colorsModule = ModuleManager::getModule<Colors>();
    if(colorsModule && colorsModule->isEnabled())
        mainColor = colorsModule->getColor(0);

    float subScale = scale * 0.45f;
    float subTextSize = 1.0f * subScale;

    UIColor subColor = mainColor;
    subColor.a = 160;
    float subTextW = RenderUtil::getTextWidth(subText, subTextSize);
    float subTextH = RenderUtil::getTextHeight(subText, subTextSize);
    float fixedOffset = 1.f / scale;
    float fixedOffset2 = 16.f / scale;

    Vec2<float> subTextPos(rect.z - subTextW - fixedOffset2, rect.w - subTextH - fixedOffset);

    RenderUtil::fillRectangle(rect, UIColor(17, 17, 17, 255));

    RenderUtil::fillRectangle(
        Vec4<float>(rect.x - border, rect.y - border, rect.z + border, rect.y), mainColor);
    RenderUtil::fillRectangle(
        Vec4<float>(rect.x - border, rect.w, rect.z + border, rect.w + border), mainColor);
    RenderUtil::fillRectangle(Vec4<float>(rect.x - border, rect.y, rect.x, rect.w), mainColor);
    RenderUtil::fillRectangle(Vec4<float>(rect.z, rect.y, rect.z + border, rect.w), mainColor);

    float textVisualOffsetY = textH * 0.23f;
    float leftAdjust = 8.f * scale;

    Vec2<float> textPos(rect.x + paddingX - leftAdjust,
                        rect.y + (boxH - textH * compressY) * 0.5f - textVisualOffsetY);

    RenderUtil::drawText(textPos, text, mainColor, textSize, true);
    RenderUtil::drawText(subTextPos, subText, subColor, subTextSize, true);
}