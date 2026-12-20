#include "Client.h"
#include "../Utils/DiscordRPC.h"

#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Notifications.h>

#include "../SDK/Core/MinecraftGame.h"
#include "../SDK/GlobalInstance.h"
#include "../SDK/MCTextFormat.h"
#include "Managers/CommandManager/CommandManager.h"
#include "Managers/ConfigManager/ConfigManager.h"
#include "Managers/HooksManager/HookManager.h"
#include "Managers/ModuleManager/ModuleManager.h"
#include "Managers/NotificationManager/NotificationManager.h"

using namespace winrt::Windows::UI::Notifications;

void Client::DisplayClientMessage(const char* fmt, ...) {
    LocalPlayer* localPlayer = GI::getLocalPlayer();
    auto GuiData = GI::getGuiData();
    if(localPlayer == nullptr)
        return;

    va_list arg;
    va_start(arg, fmt);
    char message[300];
    vsprintf_s(message, 300, fmt, arg);
    va_end(arg);

    static std::string headerMessage;
    if(headerMessage.empty()) {
        char headerCStr[50];
        sprintf_s(headerCStr, 50, "%s[%sVex.sm%s] %s", MCTF::GRAY, MCTF::BLUE, MCTF::GRAY,
                  MCTF::WHITE);
        headerMessage = std::string(headerCStr);
    }

    std::string messageStr = headerMessage + std::string(message);
    GuiData->displayMessage(messageStr);
}

void AddFont(const std::string& fontPath) {
    std::wstring temp = std::wstring(fontPath.begin(), fontPath.end());
    AddFontResource(temp.c_str());
}

// Loads every *.ttf / *.otf / *.ttc placed in <clientPath>\Fonts so custom
// fonts (e.g. Comfortaa) can be used without installing them system wide.
void LoadClientFonts() {
    std::string fontsPath = FileUtil::getClientPath() + "Fonts\\";
    if(!FileUtil::doesFilePathExist(fontsPath))
        FileUtil::createPath(fontsPath);

    std::error_code ec;
    std::filesystem::directory_iterator it(fontsPath, ec);
    if(ec)
        return;

    for(const auto& entry : it) {
        std::error_code entryEc;
        if(!entry.is_regular_file(entryEc) || entryEc)
            continue;

        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if(ext == ".ttf" || ext == ".otf" || ext == ".ttc")
            AddFont(entry.path().string());
    }

    // Let DirectWrite notice the newly registered fonts.
    SendMessage(HWND_BROADCAST, WM_FONTCHANGE, 0, 0);
}

void RenameWindow(const char* newTitle) {
    HWND hWnd = GetForegroundWindow();
    if(hWnd) {
        SetWindowTextA(hWnd, newTitle);
    }
}

void ShowNotification(const std::wstring& title, const std::wstring& message, int duration = 5) {
    winrt::Windows::Data::Xml::Dom::XmlDocument toastXml;
    toastXml.LoadXml(L"<toast duration='short'><visual><binding template='ToastGeneric'><text>" +
                     title + L"</text><text>" + message + L"</text></binding></visual></toast>");
    ToastNotification toast(toastXml);
    toast.ExpirationTime(winrt::Windows::Foundation::DateTime::clock::now() +
                         std::chrono::seconds(duration));
    auto notifier = ToastNotificationManager::CreateToastNotifier();
    notifier.Show(toast);
}

void Client::init() {
    std::string ClientPath = FileUtil::getClientPath();
    if(!FileUtil::doesFilePathExist(ClientPath)) {
        FileUtil::createPath(ClientPath);
    }

    LoadClientFonts();

    if(GI::getClientInstance() && GI::getClientInstance()->minecraftGame) {
        GI::getClientInstance()->minecraftGame->playUI("random.levelup", 1.0f, 1.0f);
    }

    if(GI::getClientInstance() && GI::getClientInstance()->minecraftGame) {
        GI::getClientInstance()->minecraftGame->playUI("levelup", 1.0f, 1.0f);
    }

    RenameWindow("Vex.sm 1.21.9X");

    Logger::init();
    ConfigManager::init();
    MCTF::initMCTF();
    ModuleManager::init();
    CommandManager::init();
    HookManager::init();

    DiscordRPC::init("");
    DiscordRPC::update("Playing Minecraft", "Vex.sm Client");

    if(GI::getClientInstance() == nullptr)
        return;

    initialized = true;

    NotificationManager::addNotification("Successfully injected Vex.sm!", 5.f);
    ShowNotification(L"Vex.sm Client", L"Injection successful!", 5);

    if(!ConfigManager::doesConfigExist("default"))
        ConfigManager::createNewConfig("default");

    ConfigManager::loadConfig("default");
}

void Client::shutdown() {
    DiscordRPC::shutdown();
    ConfigManager::saveConfig();
    initialized = false;
}
