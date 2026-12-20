#include "Welcomer.h"

#include <algorithm>
#include <string>

Welcomer::Welcomer() : Module("Welcomer", "Displays a welcome message on screen", Category::CLIENT) {
    registerSetting(new SliderSetting<float>("X", "Horizontal position", &posX, 850.f, 0.f, 3840.f));
    registerSetting(new SliderSetting<float>("Y", "Vertical position", &posY, 10.f, 0.f, 2160.f));
    registerSetting(new SliderSetting<float>("Scale", "Scale for text", &scale, 1.f, 0.5f, 3.f));
    registerSetting(new SliderSetting<int>("Opacity", "Background opacity", &opacity, 140, 0, 255));
    registerSetting(new BoolSetting("Border", "Draw border around background", &border, true));
    registerSetting(new SliderSetting<float>("Thickness", "Border thickness", &thickness, 1.f, 0.f, 3.f));
    registerSetting(new ColorSetting("Color", "Text color", &color, UIColor(255, 255, 255)));
}

void Welcomer::onD2DRender() {
    ClientInstance* ci = GI::getClientInstance();
    if(!ci || !ci->guiData)
        return;
    LocalPlayer* lp = GI::getLocalPlayer();
    if(!lp)
        return;

    std::string name = lp->getNameTag();
    size_t nl = name.find('\n');
    if(nl != std::string::npos)
        name = name.substr(0, nl);
    if(name.empty())
        name = "User";

    std::string fullText = "Welcome, " + name + "!";

    Vec2<float> windowSize = ci->guiData->windowSizeReal;
    float lastWidth = RenderUtil::getTextWidth(fullText, scale);
    float lastHeight = RenderUtil::getTextHeight(fullText, scale);

    float drawX = std::clamp(posX, 0.f, std::max(0.f, windowSize.x - lastWidth));
    float drawY = std::clamp(posY, 0.f, std::max(0.f, windowSize.y - lastHeight));

    if(opacity > 0) {
        Vec4<float> bgRect = {drawX - 4.f, drawY - 2.f, drawX + lastWidth + 4.f,
                              drawY + lastHeight + 2.f};
        RenderUtil::fillRectangle(bgRect, UIColor(0, 0, 0, opacity));
        if(border && thickness > 0.f)
            RenderUtil::drawRectangle(bgRect, color, thickness);
    }
    RenderUtil::drawText(Vec2<float>(drawX, drawY), fullText, color, scale, true);
}