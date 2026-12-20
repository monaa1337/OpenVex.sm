#include "PacketCounter.h"

#include <string>

#include "../../../ModuleManager.h"
#include "../Client/ColorsMod.h"
#include "../../../../../../Utils/DrawUtil.h"

PacketCounter::PacketCounter()
    : Module("PacketCounter", "Counts incoming and outgoing packets", Category::MISC) {
    registerSetting(
        new EnumSetting("Mode", "Render mode", {"Mojangles", "Custom"}, &rendermode, 0));
    registerSetting(new EnumSetting("Counter", "Which packets to count",
                                    {"Ingoing", "Outgoing", "Both"}, &counterMode, 0));
    registerSetting(new BoolSetting("Per Second", "Show packets processed per second", &perSecond,
                                    false));
}

void PacketCounter::updateRateWindow() {
    auto now = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastRateReset).count();

    if(elapsedMs >= 1000) {
        incomingPerSecond += incomingCurrentSecond;
        outgoingPerSecond += outgoingCurrentSecond;

        if(incomingLastSecond > 0) {
            incomingPerSecond -= incomingLastSecond;
        }
        if(outgoingLastSecond > 0) {
            outgoingPerSecond -= outgoingLastSecond;
        }

        incomingLastSecond = incomingCurrentSecond;
        outgoingLastSecond = outgoingCurrentSecond;
        incomingCurrentSecond = 0;
        outgoingCurrentSecond = 0;
        lastRateReset = now;
    }
}

std::string PacketCounter::getDisplayText() const {
    if(perSecond) {
        if(counterMode == 2) {
            return "Packets/s In: " + std::to_string(incomingPerSecond) +
                   " | Out: " + std::to_string(outgoingPerSecond);
        }
        if(counterMode == 1) {
            return "Packets/s Out: " + std::to_string(outgoingPerSecond);
        }
        return "Packets/s In: " + std::to_string(incomingPerSecond);
    }

    if(counterMode == 2) {
        return "Packets In: " + std::to_string(incomingCount) +
               " | Out: " + std::to_string(outgoingCount);
    }
    if(counterMode == 1) {
        return "Packets Out: " + std::to_string(outgoingCount);
    }
    return "Packets In: " + std::to_string(incomingCount);
}

void PacketCounter::onSendPacket(Packet* packet) {
    updateRateWindow();

    if(counterMode == 1 || counterMode == 2) {
        outgoingCount++;
        outgoingCurrentSecond++;
    }
}

void PacketCounter::onReceivePacket(Packet* packet, bool* cancel) {
    updateRateWindow();

    if(counterMode == 0 || counterMode == 2) {
        incomingCount++;
        incomingCurrentSecond++;
    }
}

void PacketCounter::onMCRender(MinecraftUIRenderContext* ctx) {
    if(rendermode != 0)
        return;

    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return;

    updateRateWindow();

    Vec2<float> screen = GI::getClientInstance()->guiData->windowSizeScaled;
    Colors* colorsModule = ModuleManager::getModule<Colors>();
    if(!colorsModule)
        return;

    UIColor color = colorsModule->getColor();
    std::string text = getDisplayText();

    float textWidth = DrawUtil::getTextWidth(text, 1.f);
    float x = (screen.x / 2.f) - (textWidth / 2.f);
    float y = 10.f;

    DrawUtil::drawText({x, y}, text, color, 1.f);
}

void PacketCounter::onDisable() {
    incomingCount = 0;
    outgoingCount = 0;
    incomingPerSecond = 0;
    outgoingPerSecond = 0;
    incomingCurrentSecond = 0;
    outgoingCurrentSecond = 0;
    incomingLastSecond = 0;
    outgoingLastSecond = 0;
    lastRateReset = std::chrono::steady_clock::now();
}

void PacketCounter::onD2DRender() {
    if(rendermode != 1 || !isEnabled())
        return;

    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer)
        return;

    updateRateWindow();

    Colors* colorsModule = ModuleManager::getModule<Colors>();
    if(!colorsModule)
        return;

    UIColor accent = colorsModule->getColor();
    UIColor textColor(255, 255, 255, 255);

    Vec2<float> screen = GI::getClientInstance()->guiData->windowSizeReal;
    std::string text = getDisplayText();

    float scale = 1.f;
    float lineHeight = RenderUtil::getTextHeight(text, scale);
    float padding = 6.f;

    float panelWidth = RenderUtil::getTextWidth(text, scale) + padding * 2.f;
    float panelHeight = lineHeight + padding * 2.f;

    float x = (screen.x - panelWidth) * 0.5f;
    float y = screen.y * 0.03f;

    Vec4<float> bg(x, y, x + panelWidth, y + panelHeight);
    RenderUtil::fillRoundedRectangle(bg, UIColor(0, 0, 0, 170), 8.f);
    RenderUtil::drawRoundedRectangle(bg, accent, 8.f, 1.f);

    Vec2<float> textPos(x + padding, y + padding);
    RenderUtil::drawText(textPos, text, textColor, scale);
}
