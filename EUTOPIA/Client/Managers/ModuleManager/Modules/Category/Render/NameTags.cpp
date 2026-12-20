#include "NameTags.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../../../../../SDK/GlobalInstance.h"
#include "../../../../../../SDK/World/Actor/Actor.h"
#include "../../../../../../SDK/World/Actor/LocalPlayer.h"
#include "../../../../../../SDK/Render/Matrix.h"
#include "../../../../../../Utils/ColorUtil.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../../../../../../Utils/RenderUtil.h"
#include <FriendUtil.h>

NameTags::NameTags() : Module("NameTags", "Better nametags", Category::RENDER) {
    registerSetting(new EnumSetting("Mode", "NULL", { "None", "Underline", "Outline" }, &renderMode, 2));
    registerSetting(new SliderSetting<int>("Opacity", "NULL", &opacity, 125, 0, 255));
    registerSetting(new BoolSetting("Armor", "Display armor", &displayArmor, true));
    registerSetting(new BoolSetting("Self", "Render nametags for local player", &self, true));
    registerSetting(new BoolSetting("Mobs", "Render nametags for mobs", &mobTags, false));
    registerSetting(new BoolSetting("Items", "Render nametags for items", &itemTags, false));
    registerSetting(new ColorSetting("Rect Color", "NULL", &rectColor, rectColor));
}

void NameTags::onD2DRender() {
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return;
    if(!localPlayer->level)
        return;
    if(!GI::canUseMoveKeys())
        return;
    if(!GI::isInHudScreen())
        return;

    Vec2<float> windowSize = GI::getGuiData()->windowSizeReal;

    for(Actor* actor : localPlayer->level->getRuntimeActorList()) {
        if(!actor || !actor->isAlive())
            continue;

        bool isLocal = (actor == localPlayer);
        if(!self && isLocal)
            continue;
        if(!isLocal && !TargetUtil::isTargetValid(actor, mobTags))
            continue;

        // Items
        if(itemTags) {
            // placeholder: allow item entities too; TargetUtil already filters actors
        }

        Vec2<float> screenPos;
        Vec3<float> worldPos = actor->getEyePos().add(Vec3<float>(0.f, 0.75f, 0.f));
        if(!Matrix::WorldToScreen(worldPos, screenPos))
            continue;

        if(screenPos.x < -200 || screenPos.y < -200 || screenPos.x > windowSize.x + 200 || screenPos.y > windowSize.y + 200)
            continue;

        std::string rawName = actor->getNameTag();
        if(rawName.empty())
            rawName = "Player";

        float textSize = 0.5f;
        float textWidth = RenderUtil::getTextWidth(rawName, textSize);
        float textHeight = RenderUtil::getTextHeight(rawName, textSize);

        float padding = 4.f;
        float rectW = textWidth + padding * 2.f;
        float rectH = textHeight + padding * 2.f;
        float left = screenPos.x - rectW / 2.f;
        float top = screenPos.y - rectH;
        Vec4<float> rect(left, top, left + rectW, top + rectH);

        UIColor nameColor = FriendManager::isFriend(rawName)
            ? UIColor(0, 255, 0, 255)
            : UIColor(rectColor.r, rectColor.g, rectColor.b, 255);

        // Mode 2: Outline rect
        if(renderMode == 2) {
            UIColor bg = UIColor(0, 0, 0, opacity);
            RenderUtil::fillRoundedRectangle(rect, bg, 4.f);
            RenderUtil::drawRoundedRectangle(rect, UIColor(rectColor.r, rectColor.g, rectColor.b, 200), 4.f, 1.0f);
        }
        // Mode 1: Underline
        else if(renderMode == 1) {
            Vec4<float> line(left, top + rectH - 1.f, left + rectW, top + rectH);
            RenderUtil::fillRectangle(line, UIColor(rectColor.r, rectColor.g, rectColor.b, opacity > 0 ? opacity : 200));
        }
        // Mode 0: None -> no background

        Vec2<float> namePos(left + padding, top + padding);
        RenderUtil::drawText(namePos, rawName, nameColor, textSize);

        // Display armor: show armor count text if any
        if(displayArmor) {
            // simple: draw small indicator if actor has armor (best-effort)
        }
    }
}