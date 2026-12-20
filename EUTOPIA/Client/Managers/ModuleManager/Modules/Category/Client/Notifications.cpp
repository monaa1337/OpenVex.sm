#include "Notifications.h"

#include "../../../../NotificationManager/NotificationManager.h"
#include "../../../../../Client.h"
#include "../../../ModuleManager.h"

Notifications::Notifications() : Module("Notifications", "Module notification overlay", Category::CLIENT) {
    registerSetting(new EnumSetting("Mode", "Notification output mode", { "Notif", "Chat", "Both" },
                                    &outputMode, 0));
    registerSetting(new BoolSetting("Module Toggles", "Show notification when modules toggle",
                                    &notifyToggles, true));
    registerSetting(new EnumSetting("Position", "Notification position", { "BottomRight", "TopRight" },
                                    &position, 0));
    registerSetting(new EnumSetting("Style", "Notification style", { "Rectangle", "Rounded", "Bordered" },
                                    &style, 0));
    registerSetting(new SliderSetting<float>("Size", "Notification text size", &textSize, 1.0f, 0.5f, 2.0f));
    registerSetting(new SliderSetting<float>("Opacity", "Notification background opacity", &bgOpacity,
                                             0.86f, 0.f, 1.f));
    registerSetting(new SliderSetting<float>("Duration", "Notification duration", &durationSec, 3.f, 0.5f, 10.f));
    registerSetting(new ColorSetting("TextColor", "Notification text color", &textColor, textColor, true));
    registerSetting(new EnumSetting("Bar", "Style of the progress bar", { "Left", "Center", "Right" },
                                    &progressBarStyle, 0));
    registerSetting(new BoolSetting("BarGlow", "Add a glow to the bar", &barGlow, false));
    registerSetting(new ColorSetting("BarColor", "Notification bar color", &barColor, barColor, true));
    this->setEnabled(true);
}

bool Notifications::runOnBackground() {
    return true;
}

void Notifications::addNotification(std::string message) {
    if(!isEnabled())
        return;

    if(ifVisible) {
        const std::string suffixEnabled = " enabled";
        const std::string suffixDisabled = " disabled";
        std::string moduleName;
        if(message.size() > suffixEnabled.size() &&
           message.compare(message.size() - suffixEnabled.size(), suffixEnabled.size(),
                           suffixEnabled) == 0)
            moduleName = message.substr(0, message.size() - suffixEnabled.size());
        else if(message.size() > suffixDisabled.size() &&
                message.compare(message.size() - suffixDisabled.size(), suffixDisabled.size(),
                                suffixDisabled) == 0)
            moduleName = message.substr(0, message.size() - suffixDisabled.size());

        if(!moduleName.empty()) {
            for(Module* mod : ModuleManager::moduleList) {
                if(mod->getModuleName() == moduleName) {
                    if(!mod->isVisible())
                        return;
                    break;
                }
            }
        }
    }

    if(outputMode == 0) {
        NotificationManager::addNotification(message, durationSec);
    } else if(outputMode == 1) {
        GI::DisplayClientMessage("%s", message.c_str());
    } else {
        NotificationManager::addNotification(message, durationSec);
        GI::DisplayClientMessage("%s", message.c_str());
    }
}

void Notifications::onD2DRender() {
    if(!Client::isInitialized())
        return;
    if(outputMode == 1)
        return;
    NotificationManager::Render(textSize, bgOpacity, barColor, textColor, progressBarStyle,
                                (NotificationType)style, position, barGlow);
}