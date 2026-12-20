#include "ClickGUI.h"

#include <algorithm>

#include "../../../../../../Libs/json.hpp"
#include "../../../../../../Utils/TimerUtil.h"
#include "../../../ModuleManager.h"
#include "../../ModuleBase/Settings/PageSetting.h"

namespace {
// Aksan (mainColor) rengine gore uzerine cizilen metnin rengini secer.
// Acik renkli aksanlarda siyah, koyu aksanlarda beyaz metin kullanilir.
UIColor textColorOnAccent(const UIColor& accent) {
    float alpha = accent.a / 255.f;
    float luminance = (0.299f * (float)accent.r + 0.587f * (float)accent.g +
                       0.114f * (float)accent.b) *
                          alpha +
                      25.f * (1.f - alpha);
    return luminance > 180.f ? UIColor(0, 0, 0) : UIColor(255, 255, 255);
}

// Satirin [fillStart, fillEnd] araligi aksanla dolduruluyorsa, metnin buyuk
// kismi dolu bolgede kaliyorsa aksana gore, degilse beyaz metin dondurur.
UIColor textColorOnFill(const UIColor& accent, float fillStart, float fillEnd, float textStart,
                        float textEnd) {
    float textLength = textEnd - textStart;
    if(textLength <= 0.f)
        return textColorOnAccent(accent);

    float overlap = std::min(textEnd, fillEnd) - std::max(textStart, fillStart);
    return overlap > textLength * 0.5f ? textColorOnAccent(accent) : UIColor(255, 255, 255);
}

// Kategori basliginda gosterilecek ad (config anahtari window->name olarak kalir).
std::string categoryDisplayName(const std::string& windowName) {
    if(windowName == "Render")
        return "Visual";
    return windowName;
}

// Kategori basligi icin aksandan turetilen gradyan duraklari:
// solda koyu ton, ortada aksanin kendisi, sagda acik ton.
std::vector<ColorUtil::GradientStop> accentGradientStops(const UIColor& accent) {
    auto clamp255 = [](float v) { return (uint8_t)std::clamp(v, 0.f, 255.f); };

    UIColor dark = UIColor(clamp255((float)accent.r * 0.62f),
                           clamp255((float)accent.g * 0.62f),
                           clamp255((float)accent.b * 0.62f), accent.a);
    UIColor light = UIColor(clamp255((float)accent.r + (255.f - (float)accent.r) * 0.35f),
                            clamp255((float)accent.g + (255.f - (float)accent.g) * 0.35f),
                            clamp255((float)accent.b + (255.f - (float)accent.b) * 0.35f),
                            accent.a);

    return {{0.f, dark}, {0.5f, accent}, {1.f, light}};
}
}  // namespace

ClickGUI::ClickGUI() : Module("ClickGUI", "Display all modules", Category::CLIENT, VK_INSERT) {
    registerSetting(new SliderSetting<float>("Blur", "Background blur intensity", &blurStrength,
                                             4.f, 0.f, 20.f));
    registerSetting(new BoolSetting("Description", "Show Description", &showDescription, true));
}

ClickGUI::~ClickGUI() {
    for(auto& window : windowList) {
        delete window;
    }
    windowList.clear();
}

ClickGUI::ClickWindow::ClickWindow(std::string windowName, Vec2<float> startPos, Category c) {
    this->name = windowName;
    this->category = c;
    this->pos = startPos;
    this->extended = true;

    for(auto& mod : ModuleManager::moduleList) {
        if(mod->getCategory() == c) {
            this->moduleList.push_back(mod);
        }
    }

    std::sort(this->moduleList.begin(), this->moduleList.end(),
              [](Module* lhs, Module* rhs) { return lhs->getModuleName() < rhs->getModuleName(); });
}

void ClickGUI::onDisable() {
    GI::getClientInstance()->grabVMouse();

    isLeftClickDown = false;
    isRightClickDown = false;
    isHoldingLeftClick = false;
    isHoldingRightClick = false;

    draggingWindowPtr = nullptr;

    capturingKbSettingPtr = nullptr;
    draggingSliderSettingPtr = nullptr;

    openAnim = 0.0f;
}

void ClickGUI::onEnable() {
    GI::getClientInstance()->releaseVMouse();
    openAnim = 0.0f;
}

bool ClickGUI::isVisible() {
    return false;
}

void ClickGUI::onKeyUpdate(int key, bool isDown) {
    if(!isEnabled()) {
        if(key == getKeybind() && isDown) {
            setEnabled(true);
        }
    } else {
        if(isDown) {
            if(key < 192) {
                if(capturingKbSettingPtr != nullptr) {
                    if(key != VK_ESCAPE)
                        *capturingKbSettingPtr->value = key;
                    capturingKbSettingPtr = nullptr;
                    return;
                }
            }
            if(key == getKeybind() || key == VK_ESCAPE) {
                setEnabled(false);
            }
        }
    }
}

void ClickGUI::onMouseUpdate(Vec2<float> mousePosA, char mouseButton, char isDown) {
    switch(mouseButton) {
        case 0:
            mousePos = mousePosA;
            break;
        case 1:
            isLeftClickDown = isDown;
            isHoldingLeftClick = isDown;
            break;
        case 2:
            isRightClickDown = isDown;
            isHoldingRightClick = isDown;
            break;
        case 4:
            float moveVec = (isDown < 0) ? -15.f : 15.f;
            for(auto& window : windowList) {
                if(window == draggingWindowPtr)
                    continue;
                window->pos.y += moveVec;
            }
            break;
    }

    if(draggingWindowPtr != nullptr) {
        if(!isHoldingLeftClick)
            draggingWindowPtr = nullptr;
    }

    if(capturingKbSettingPtr != nullptr) {
        if(isRightClickDown) {
            *capturingKbSettingPtr->value = 0;
            capturingKbSettingPtr = nullptr;
            isRightClickDown = false;
        }
    }

    if(draggingSliderSettingPtr != nullptr) {
        if(!isHoldingLeftClick)
            draggingSliderSettingPtr = nullptr;
    }
}

inline float fremate() {
    return 61.f;  //+1 for a reaosn owo ok
}

inline float lerpSync(const float& a, const float& b, const float& duration) {
    const float result = (float)(a + (b - a) * duration * (60.f / fremate()));
    if(a < b && result > b)
        return b;
    else if(a > b && result < b)
        return b;
    return result;
}

inline float RandomFloat(float a, float b) {
    float random = ((float)rand()) / (float)RAND_MAX;
    float diff = b - a;
    float r = random * diff;
    return a + r;
}
void ClickGUI::InitClickGUI() {
    setEnabled(false);

    Vec2<float> startPos = Vec2<float>(25.f, 35.f);
    windowList.push_back(new ClickWindow("Combat", startPos, Category::COMBAT));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("Movement", startPos, Category::MOVEMENT));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("Render", startPos, Category::RENDER));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("Player", startPos, Category::PLAYER));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("World", startPos, Category::WORLD));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("Misc", startPos, Category::MISC));
    startPos.x += 237.f;
    windowList.push_back(new ClickWindow("Client", startPos, Category::CLIENT));

    initialized = true;
}

void ClickGUI::Render() {
    if(!initialized)
        return;
    static std::unordered_map<void*, float> displayValueMap;

    mainColor = ModuleManager::getModule<Colors>()->getColor();
    if(GI::canUseMoveKeys())
        GI::getClientInstance()->releaseVMouse();

    openAnim = lerpSync(openAnim, this->isEnabled() ? 1.f : 0.f, 0.1f);

    static Vec2<float> oldMousePos = mousePos;
    mouseDelta = mousePos.sub(oldMousePos);
    oldMousePos = mousePos;
    std::string descriptionText = "NULL";

    Vec2<float> screenSize = GI::getClientInstance()->guiData->windowSizeReal;
    float deltaTime = RenderUtil::deltaTime;
    if(yourBoolVariable) {
        static float hue = 0.f;
        hue += deltaTime * 0.1f;
        if(hue > 1.f)
            hue = 0.f;

        float rF, gF, bF;
        ColorUtil::ColorConvertHSVtoRGB(hue, 1.f, 1.f, rF, gF, bF);
        mainColor = UIColor((int)(rF * 255.f), (int)(gF * 255.f), (int)(bF * 255.f), 255);
    } else {
        mainColor = mainColor;
    }

    static float opacity = 0.f;
    opacity = lerpSync(opacity, this->isEnabled() ? 1.f : 0.f, 0.15f);
    float textSize = 1.f;
    float textPaddingX = 3.f * textSize;
    float textPaddingY = 0.f * textSize;
    float textHeight = RenderUtil::getTextHeight("", textSize);

    if(blurStrength > 0.1f)
        RenderUtil::addBlur(Vec4<float>(0.f, 0.f, screenSize.x, screenSize.y),
                            blurStrength * openAnim);
    RenderUtil::fillRectangle(Vec4<float>(0.f, 0.f, screenSize.x, screenSize.y),
                              UIColor(0, 0, 0, (int)(110 * openAnim)));

    int steps = 100;
    float stepHeight = screenSize.y / steps;

    for(int i = 0; i < steps; i++) {
        float t = (float)i / (steps - 1);

        UIColor currentColor = ColorUtil::lerp(
            UIColor(0, 0, 0, 100), UIColor(mainColor.r, mainColor.g, mainColor.b, 100), t);

        float top = i * stepHeight;
        float bottom = top + stepHeight;

        RenderUtil::fillRectangle(Vec4<float>(0.f, top, screenSize.x, bottom), currentColor);
    }

    for(auto& window : windowList) {
        if(window == draggingWindowPtr) {
            window->pos = window->pos.add(mouseDelta);
        }

        static CustomFont* customFontMod = ModuleManager::getModule<CustomFont>();
        float fontPercent = (float)customFontMod->fontSize / 25.f;
        Vec4<float> hRectPos =
            Vec4<float>(window->pos.x, window->pos.y,
                        window->pos.x + (int)(250.f * fontPercent) + (textPaddingX * 2.f),
                        window->pos.y + textHeight + (textPaddingY * 2.f));

        int enabledCount = 0;
        for(auto& mod : window->moduleList) {
            if(mod->isEnabled())
                enabledCount++;
        }
        // Kategori basligi: "Ad (acik/toplam)".
        std::string headerText = categoryDisplayName(window->name) + "" +
                                 std::to_string(enabledCount) + "/" +
                                 std::to_string((int)window->moduleList.size()) + "";

        Vec2<float> hTextPos = Vec2<float>(
            hRectPos.x +
                (hRectPos.z - hRectPos.x - RenderUtil::getTextWidth(headerText, textSize)) / 2.f,
            hRectPos.y + textPaddingY);

        if(hRectPos.contains(mousePos)) {
            if(isLeftClickDown) {
                draggingWindowPtr = window;
                isLeftClickDown = false;
            } else if(isRightClickDown) {
                window->extended = !window->extended;
                isRightClickDown = false;
            }
        }

        updateSelectedAnimRect(hRectPos, window->selectedAnim);
        // Kategori basligi: aksandan turetilen yatay gradyanla doldurulur.
        RenderUtil::fillRectangleWithLinearGradient(
            hRectPos, accentGradientStops(mainColor), Vec2<float>(hRectPos.x, hRectPos.y),
            Vec2<float>(hRectPos.z, hRectPos.y));

        RenderUtil::drawText(hTextPos, headerText, textColorOnAccent(mainColor), textSize);

        RenderUtil::fillRectangle(hRectPos,
                                  UIColor(255, 255, 255, (int)(25 * window->selectedAnim)));

        if(window->extended) {
            float moduleSpace = 2.f * textSize * fontPercent;
            float settingSpace = 2.f * textSize * fontPercent;
            float yHeight = 0.f;
            yHeight += moduleSpace;

            for(auto& mod : window->moduleList) {
                yHeight += textHeight + (textPaddingY * 2.f);
                if(mod->extended) {
                    yHeight += settingSpace;
                    for(auto& setting : mod->getSettingList()) {
                        int currentPage =
                            (mod->modulePagePtr != nullptr) ? *mod->modulePagePtr : -1;

                        if(setting->type != SettingType::PAGE_S && setting->name != "Visible" &&
                           setting->name != "Keybind" && setting->name != "Toggle" &&
                           (mod->modulePagePtr != nullptr && setting->settingPage != currentPage))
                            continue;
                        if(setting->type != SettingType::COLOR_S) {
                            yHeight += textHeight + (textPaddingY * 2.f);
                        } else {
                            ColorSetting* colorSetting = static_cast<ColorSetting*>(setting);
                            yHeight += textHeight + (textPaddingY * 2.f);

                            if(colorSetting->extended) {
                                yHeight += settingSpace;

                                yHeight += 120.f;
                            }
                        }

                        yHeight += settingSpace;
                    }
                }
                yHeight += moduleSpace;
            }

            float wbgPaddingX = 2.f * textSize * fontPercent;
            Vec4<float> wbgRectPos = Vec4<float>(hRectPos.x + wbgPaddingX, hRectPos.w,
                                                 hRectPos.z - wbgPaddingX, hRectPos.w + yHeight);
            RenderUtil::fillRectangle(wbgRectPos, UIColor(0, 0, 0, 75));

            float yOffset = hRectPos.w + moduleSpace;
            for(auto& mod : window->moduleList) {
                float modPaddingX = wbgPaddingX + (2.f * textSize * fontPercent);
                Vec4<float> mRectPos =
                    Vec4<float>(hRectPos.x + modPaddingX, yOffset, hRectPos.z - modPaddingX,
                                yOffset + textHeight + (textPaddingY * 2.f));
                Vec2<float> mTextPos =
                    Vec2<float>(mRectPos.x + textPaddingX, mRectPos.y + textPaddingY);

                if(mRectPos.contains(mousePos)) {
                    descriptionText = mod->getDescription();
                    if(isLeftClickDown) {
                        mod->toggle();
                        isLeftClickDown = false;
                    } else if(isRightClickDown) {
                        mod->extended = !mod->extended;
                        isRightClickDown = false;
                    }
                }

                updateSelectedAnimRect(mRectPos, mod->selectedAnim);
                RenderUtil::fillRectangle(mRectPos,
                                          mod->isEnabled() ? mainColor : UIColor(0, 0, 0, 35));
                RenderUtil::drawText(
                    mTextPos, mod->getModuleName(),
                    mod->isEnabled() ? textColorOnAccent(mainColor)
                                     : ColorUtil::lerp(UIColor(175, 175, 175),
                                                       UIColor(255, 255, 255), mod->selectedAnim),
                    textSize);
                RenderUtil::fillRectangle(mRectPos,
                                          UIColor(255, 255, 255, (int)(25 * mod->selectedAnim)));
                yOffset += textHeight + (textPaddingY * 2.f);
                float borderWidth = 2.0f;
                if(&mod == &window->moduleList.front()) {
                    topY = mRectPos.y;
                }

                if(&mod == &window->moduleList.back()) {
                    bottomY = mRectPos.w + moduleSpace;

                    RenderUtil::fillRectangle(
                        Vec4<float>(mRectPos.x, topY, mRectPos.x + borderWidth, bottomY),
                        mainColor);

                    RenderUtil::fillRectangle(
                        Vec4<float>(mRectPos.z - borderWidth, topY, mRectPos.z, bottomY),
                        mainColor);
                }

                if(mod->extended) {
                    yOffset += settingSpace;
                    float startY = yOffset;

                    float settingPaddingX = 7.5f * textSize * fontPercent;
                    float settingPaddingZ = 3.5f * textSize * fontPercent;

                    for(auto& setting : mod->getSettingList()) {
                        std::string settingName = setting->name;

                        Vec4<float> sRectPos = Vec4<float>(
                            mRectPos.x + settingPaddingX, yOffset, mRectPos.z - settingPaddingZ,
                            yOffset + textHeight + (textPaddingY * 2.f));

                        Vec2<float> sTextPos =
                            Vec2<float>(sRectPos.x + textPaddingX, sRectPos.y + textPaddingY);

                        int currentPage = -1;
                        if(mod->modulePagePtr != nullptr) {
                            currentPage = *mod->modulePagePtr;
                        }

                        if(setting->type != SettingType::PAGE_S && setting->name != "Visible" &&
                           setting->name != "Keybind" && setting->name != "Toggle" &&
                           (mod->modulePagePtr != nullptr && setting->settingPage != currentPage))
                            continue;

                        if(sRectPos.contains(mousePos)) {
                            descriptionText = setting->description;
                        }

                        updateSelectedAnimRect(sRectPos, setting->selectedAnim);

                        switch(setting->type) {
                            case SettingType::BOOL_S: {
                                BoolSetting* boolSetting = static_cast<BoolSetting*>(setting);
                                bool& boolValue = (*boolSetting->value);

                                if(sRectPos.contains(mousePos)) {
                                    if(isLeftClickDown) {
                                        boolValue = !boolValue;
                                        isLeftClickDown = false;
                                    }
                                }

                                if(boolValue)
                                    RenderUtil::fillRectangle(sRectPos, mainColor);

                                RenderUtil::drawText(
                                    sTextPos, settingName,
                                    boolValue ? textColorOnAccent(mainColor)
                                              : UIColor(255, 255, 255),
                                    textSize);

                                yOffset += textHeight + (textPaddingY * 2.f);
                                break;
                            }
                            case SettingType::KEYBIND_S: {
                                KeybindSetting* keybindSetting =
                                    static_cast<KeybindSetting*>(setting);
                                int& keyValue = (*keybindSetting->value);

                                if(sRectPos.contains(mousePos)) {
                                    if(isLeftClickDown) {
                                        if(capturingKbSettingPtr == keybindSetting)
                                            capturingKbSettingPtr = nullptr;
                                        else
                                            capturingKbSettingPtr = keybindSetting;

                                        isLeftClickDown = false;
                                    }
                                }

                                std::string keybindName;
                                if(setting == capturingKbSettingPtr) {
                                    keybindName = "...";
                                } else {
                                    if(keyValue != 0)
                                        keybindName = KeyNames[keyValue];
                                    else
                                        keybindName = "None";
                                }

                                Vec2<float> keybindTextPos =
                                    Vec2<float>(sRectPos.z - textPaddingX -
                                                    RenderUtil::getTextWidth(keybindName, textSize),
                                                sTextPos.y);

                                RenderUtil::drawText(sTextPos, settingName + ":",
                                                     UIColor(255, 255, 255), textSize);
                                RenderUtil::drawText(keybindTextPos, keybindName,
                                                     UIColor(255, 255, 255), textSize);

                                yOffset += textHeight + (textPaddingY * 2.f);
                                break;
                            }
                            case SettingType::ENUM_S: {
                                EnumSetting* enumSetting = static_cast<EnumSetting*>(setting);
                                int& enumValue = (*enumSetting->value);

                                if(sRectPos.contains(mousePos)) {
                                    if(isLeftClickDown) {
                                        enumValue++;
                                        if(enumValue > enumSetting->enumList.size() - 1)
                                            enumValue = 0;
                                        isLeftClickDown = false;
                                    } else if(isRightClickDown) {
                                        enumValue--;
                                        if(enumValue < 0)
                                            enumValue = (int)enumSetting->enumList.size() - 1;
                                        isRightClickDown = false;
                                    }
                                }

                                std::string modeName = enumSetting->enumList[enumValue];
                                Vec2<float> modeTextPos =
                                    Vec2<float>(sRectPos.z - textPaddingX -
                                                    RenderUtil::getTextWidth(modeName, textSize),
                                                sTextPos.y);

                                RenderUtil::drawText(sTextPos, settingName + ":",
                                                     UIColor(255, 255, 255), textSize);
                                RenderUtil::drawText(modeTextPos, modeName, UIColor(255, 255, 255),
                                                     textSize);

                                yOffset += textHeight + (textPaddingY * 2.f);
                                break;
                            }
                            case SettingType::COLOR_S: {
                                ColorSetting* colorSetting = static_cast<ColorSetting*>(setting);

                                if(sRectPos.contains(mousePos)) {
                                    if(isRightClickDown) {
                                        colorSetting->extended = !colorSetting->extended;
                                        isRightClickDown = false;
                                    }
                                }

                                float colorBoxSize = std::round(textHeight / 1.5f);
                                float colorBoxPaddingX = textPaddingX + (2.f * textSize);
                                Vec4<float> colorBoxRect =
                                    Vec4<float>(sRectPos.z - colorBoxPaddingX - colorBoxSize,
                                                (sRectPos.y + sRectPos.w - colorBoxSize) / 2.f,
                                                sRectPos.z - colorBoxPaddingX,
                                                (sRectPos.y + sRectPos.w + colorBoxSize) / 2.f);

                                RenderUtil::drawText(sTextPos, settingName + ":",
                                                     UIColor(255, 255, 255), textSize);
                                RenderUtil::fillRectangle(colorBoxRect, (*colorSetting->colorPtr));

                                yOffset += textHeight + (textPaddingY * 2.f);

                                if(colorSetting->extended) {
                                    yOffset += settingSpace;

                                    float colorStartX = sRectPos.x;
                                    float colorStartY = yOffset;

                                    for(auto& slider : colorSetting->colorSliders) {
                                        Vec4<float> colorSliderRect = Vec4<float>(
                                            sRectPos.x + settingPaddingX, yOffset,
                                            sRectPos.z - settingPaddingZ,
                                            yOffset + textHeight + (textPaddingY * 2.f));

                                        Vec2<float> colorSliderTextPos =
                                            Vec2<float>(colorSliderRect.x + textPaddingX,
                                                        colorSliderRect.y + textPaddingY);

                                        updateSelectedAnimRect(colorSliderRect,
                                                               slider->selectedAnim);

                                        if(colorSliderRect.contains(mousePos)) {
                                            if(isLeftClickDown) {
                                                draggingSliderSettingPtr = slider;
                                                isLeftClickDown = false;
                                            }
                                        }

                                        uint8_t& value = (*slider->valuePtr);
                                        float minValue = (float)slider->minValue;
                                        float maxValue = (float)slider->maxValue;

                                        if(draggingSliderSettingPtr == slider) {
                                            float draggingPercent =
                                                (mousePos.x - colorSliderRect.x) /
                                                (colorSliderRect.z - colorSliderRect.x);

                                            if(draggingPercent > 1.f)
                                                draggingPercent = 1.f;
                                            if(draggingPercent < 0.f)
                                                draggingPercent = 0.f;

                                            value = (int)minValue +
                                                    (int)std::round((maxValue - minValue) *
                                                                    draggingPercent);
                                        }

                                        float valuePercent =
                                            (value - minValue) / (maxValue - minValue);

                                        if(valuePercent > 1.f)
                                            valuePercent = 1.f;
                                        if(valuePercent < 0.f)
                                            valuePercent = 0.f;

                                        Vec4<float> valueRectPos = Vec4<float>(
                                            colorSliderRect.x, colorSliderRect.y,
                                            colorSliderRect.x +
                                                (colorSliderRect.z - colorSliderRect.x) *
                                                    valuePercent,
                                            colorSliderRect.w);

                                        char valueText[10];
                                        sprintf_s(valueText, 10, "%i", (int)value);
                                        std::string valueTextStr(valueText);

                                        Vec2<float> valueTextPos = Vec2<float>(
                                            colorSliderRect.z - textPaddingX -
                                                RenderUtil::getTextWidth(
                                                    valueTextStr, textSize,
                                                    (draggingSliderSettingPtr != slider)),
                                            colorSliderTextPos.y);

                                        RenderUtil::fillRectangle(valueRectPos, mainColor);

                                        std::string sliderLabel = slider->name + ":";
                                        float labelWidth =
                                            RenderUtil::getTextWidth(sliderLabel, textSize);
                                        float valueWidth = RenderUtil::getTextWidth(
                                            valueTextStr, textSize,
                                            (draggingSliderSettingPtr != slider));
                                        UIColor labelColor = textColorOnFill(
                                            mainColor, colorSliderRect.x, valueRectPos.z,
                                            colorSliderTextPos.x,
                                            colorSliderTextPos.x + labelWidth);
                                        UIColor valueColor = textColorOnFill(
                                            mainColor, colorSliderRect.x, valueRectPos.z,
                                            valueTextPos.x, valueTextPos.x + valueWidth);

                                        RenderUtil::drawText(colorSliderTextPos, sliderLabel,
                                                             labelColor, textSize);
                                        RenderUtil::drawText(valueTextPos, valueTextStr,
                                                             valueColor, textSize,
                                                             (draggingSliderSettingPtr != slider));

                                        RenderUtil::fillRectangle(
                                            colorSliderRect,
                                            UIColor(255, 255, 255,
                                                    (int)(25 * slider->selectedAnim)));

                                        yOffset += textHeight + (textPaddingY * 2.f) + settingSpace;
                                    }

                                    yOffset -= settingSpace;

                                    float colorEndY = yOffset;
                                    float colorSLineWidth = 4.f * textSize * fontPercent;
                                    float colorSLinePaddingX = 1.f * textSize;
                                    Vec4<float> colorSLineRect = Vec4<float>(
                                        colorStartX + colorSLinePaddingX, colorStartY,
                                        colorStartX + colorSLinePaddingX + colorSLineWidth,
                                        colorEndY);

                                    RenderUtil::fillRectangle(colorSLineRect, mainColor);
                                }
                                break;
                            }
                            case SettingType::PAGE_S: {
                                PageSetting* pageSetting = static_cast<PageSetting*>(setting);
                                int& pageValue = (*pageSetting->valuePtr);

                                if(sRectPos.contains(mousePos)) {
                                    if(isLeftClickDown) {
                                        pageValue++;
                                        if(pageValue >= (int)pageSetting->pageNames.size())
                                            pageValue = 0;
                                        isLeftClickDown = false;
                                    } else if(isRightClickDown) {
                                        pageValue--;
                                        if(pageValue < 0)
                                            pageValue = (int)pageSetting->pageNames.size() - 1;
                                        isRightClickDown = false;
                                    }
                                }

                                std::string pageName = pageSetting->pageNames[pageValue];
                                Vec2<float> pageTextPos =
                                    Vec2<float>(sRectPos.z - textPaddingX -
                                                    RenderUtil::getTextWidth(pageName, textSize),
                                                sTextPos.y);

                                RenderUtil::drawText(sTextPos, settingName + ":",
                                                     UIColor(255, 255, 255), textSize);
                                RenderUtil::drawText(pageTextPos, pageName, UIColor(255, 255, 255),
                                                     textSize);

                                yOffset += textHeight + (textPaddingY * 2.f);
                                break;
                            }
                            case SettingType::SLIDER_S: {
                                SliderSettingBase* sliderSettingBase =
                                    static_cast<SliderSettingBase*>(setting);

                                if(sRectPos.contains(mousePos)) {
                                    if(isLeftClickDown) {
                                        draggingSliderSettingPtr = sliderSettingBase;
                                        isLeftClickDown = false;
                                    }
                                }

                                float minValue = 0.f, maxValue = 1.f, rawValue = 0.f;

                                // Unique animated value per slider
                                static std::unordered_map<void*, float> animatedMap;

                                if(sliderSettingBase->valueType == ValueType::INT_T) {
                                    SliderSetting<int>* intSlider =
                                        static_cast<SliderSetting<int>*>(sliderSettingBase);
                                    int& value = (*intSlider->valuePtr);

                                    minValue = (float)intSlider->minValue;
                                    maxValue = (float)intSlider->maxValue;

                                    if(draggingSliderSettingPtr == sliderSettingBase) {
                                        float draggingPercent = std::clamp(
                                            (mousePos.x - sRectPos.x) / (sRectPos.z - sRectPos.x),
                                            0.f, 1.f);
                                        value = (int)(minValue + std::round((maxValue - minValue) *
                                                                            draggingPercent));
                                    }

                                    rawValue = (float)value;
                                } else if(sliderSettingBase->valueType == ValueType::FLOAT_T) {
                                    SliderSetting<float>* floatSlider =
                                        static_cast<SliderSetting<float>*>(sliderSettingBase);
                                    float& value = (*floatSlider->valuePtr);

                                    minValue = floatSlider->minValue;
                                    maxValue = floatSlider->maxValue;

                                    if(draggingSliderSettingPtr == sliderSettingBase) {
                                        float draggingPercent = std::clamp(
                                            (mousePos.x - sRectPos.x) / (sRectPos.z - sRectPos.x),
                                            0.f, 1.f);
                                        value = minValue + (maxValue - minValue) * draggingPercent;
                                    }

                                    rawValue = value;
                                }

                                // Create if doesn't exist
                                if(!animatedMap.count(sliderSettingBase))
                                    animatedMap[sliderSettingBase] = rawValue;

                                float& animatedValue = animatedMap[sliderSettingBase];
                                animatedValue = lerpSync(animatedValue, rawValue, 0.08f);

                                if(std::abs(animatedValue - rawValue) < 0.01f)
                                    animatedValue = rawValue;

                                // Progress bar draw
                                float valuePercent = std::clamp(
                                    (animatedValue - minValue) / (maxValue - minValue), 0.f, 1.f);
                                Vec4<float> valueRectPos = Vec4<float>(
                                    sRectPos.x, sRectPos.y,
                                    sRectPos.x + (sRectPos.z - sRectPos.x) * valuePercent,
                                    sRectPos.w);

                                RenderUtil::fillRectangle(valueRectPos, mainColor);

                                // Value text draw
                                std::string valueTextStr;
                                if(sliderSettingBase->valueType == ValueType::INT_T)
                                    valueTextStr = std::to_string((int)rawValue);
                                else {
                                    char buf[10];
                                    sprintf_s(buf, "%.2f", rawValue);
                                    valueTextStr = buf;
                                }

                                Vec2<float> valueTextPos = Vec2<float>(
                                    sRectPos.z - textPaddingX -
                                        RenderUtil::getTextWidth(
                                            valueTextStr, textSize,
                                            (draggingSliderSettingPtr != sliderSettingBase)),
                                    sTextPos.y);

                                std::string settingLabel = settingName + ":";
                                float labelWidth = RenderUtil::getTextWidth(settingLabel, textSize);
                                float valueWidth = RenderUtil::getTextWidth(
                                    valueTextStr, textSize,
                                    (draggingSliderSettingPtr != sliderSettingBase));
                                UIColor labelColor =
                                    textColorOnFill(mainColor, sRectPos.x, valueRectPos.z, sTextPos.x,
                                                    sTextPos.x + labelWidth);
                                UIColor valueColor = textColorOnFill(
                                    mainColor, sRectPos.x, valueRectPos.z, valueTextPos.x,
                                    valueTextPos.x + valueWidth);

                                RenderUtil::drawText(sTextPos, settingLabel, labelColor, textSize);
                                RenderUtil::drawText(
                                    valueTextPos, valueTextStr, valueColor, textSize,
                                    (draggingSliderSettingPtr != sliderSettingBase));

                                yOffset += textHeight + (textPaddingY * 2.f);
                                break;
                            }
                        }
                        RenderUtil::fillRectangle(
                            sRectPos, UIColor(255, 255, 255, (int)(25 * setting->selectedAnim)));
                        yOffset += settingSpace;
                    }
                    float endY = yOffset - settingSpace;

                    float sLineWidth = borderWidth;
                    float sLinePaddingX = 1.f * textSize;
                    Vec4<float> sLineRect =
                        Vec4<float>(mRectPos.x + sLinePaddingX, startY,
                                    mRectPos.x + sLinePaddingX + sLineWidth, endY);

                    RenderUtil::fillRectangle(sLineRect, mainColor);

                    Vec4<float> sLineRectRight =
                        Vec4<float>(mRectPos.z - sLinePaddingX - sLineWidth, startY,
                                    mRectPos.z - sLinePaddingX, endY);

                    RenderUtil::fillRectangle(sLineRectRight, mainColor);
                }

                yOffset += moduleSpace;
                if(&mod == &window->moduleList.back()) {
                    float bottomLineHeight = 1.f;
                    Vec4<float> finalBottomLine =
                        Vec4<float>(mRectPos.x, yOffset, mRectPos.z, yOffset + bottomLineHeight);
                    RenderUtil::fillRectangle(finalBottomLine, mainColor);
                }
            }
        }
    }

    if(showDescription && descriptionText != "NULL" && draggingWindowPtr == nullptr &&
       draggingSliderSettingPtr == nullptr) {
        Vec2<float> mousePadding = Vec2<float>(15.f, 15.f);
        Vec4<float> rectPos = Vec4<float>(
            mousePos.x + mousePadding.x, mousePos.y + mousePadding.y,
            mousePos.x + mousePadding.x + RenderUtil::getTextWidth(descriptionText, 0.8f) +
                2.f * 2.f,
            mousePos.y + mousePadding.y + RenderUtil::getTextHeight(descriptionText, 0.8f));

        Vec2<float> textPos = Vec2<float>(rectPos.x, rectPos.y).add(Vec2<float>(2.f, 0.f));
        RenderUtil::fillRectangle(rectPos, UIColor(0, 0, 0, 125));
        RenderUtil::drawText(textPos, descriptionText, UIColor(255, 255, 255), 0.8f);
    }

    isLeftClickDown = false;
    isRightClickDown = false;
}
void ClickGUI::updateSelectedAnimRect(Vec4<float>& rect, float& anim) {
    bool shouldUp = rect.contains(mousePos);

    if(draggingWindowPtr != nullptr)
        shouldUp = false;

    if(draggingSliderSettingPtr != nullptr) {
        if(&draggingSliderSettingPtr->selectedAnim != &anim)
            shouldUp = false;
        else
            shouldUp = true;
    }

    // anim += RenderUtil::deltaTime * (shouldUp ? 5.f : -2.f);
    if(shouldUp)
        anim = 1.f;
    else
        anim -= RenderUtil::deltaTime * 2.f;

    if(anim > 1.f)
        anim = 1.f;
    if(anim < 0.f)
        anim = 0.f;
}

using json = nlohmann::json;

void ClickGUI::onLoadConfig(void* confVoid) {
    json* conf = reinterpret_cast<json*>(confVoid);
    std::string modName = this->getModuleName();

    if(conf->contains(modName)) {
        json obj = conf->at(modName);
        if(obj.is_null())
            return;

        if(obj.contains("enabled")) {
            this->setEnabled(obj.at("enabled").get<bool>());
        }

        for(auto& setting : getSettingList()) {
            std::string settingName = setting->name;

            if(obj.contains(settingName)) {
                json confValue = obj.at(settingName);
                if(confValue.is_null())
                    continue;

                switch(setting->type) {
                    case SettingType::BOOL_S: {
                        BoolSetting* boolSetting = static_cast<BoolSetting*>(setting);
                        (*boolSetting->value) = confValue.get<bool>();
                        break;
                    }
                    case SettingType::KEYBIND_S: {
                        KeybindSetting* keybindSetting = static_cast<KeybindSetting*>(setting);
                        (*keybindSetting->value) = confValue.get<int>();
                        break;
                    }
                    case SettingType::ENUM_S: {
                        EnumSetting* enumSetting = static_cast<EnumSetting*>(setting);
                        (*enumSetting->value) = confValue.get<int>();
                        break;
                    }
                    case SettingType::COLOR_S: {
                        ColorSetting* colorSetting = static_cast<ColorSetting*>(setting);
                        (*colorSetting->colorPtr) =
                            ColorUtil::HexStringToColor(confValue.get<std::string>());
                        break;
                    }
                    case SettingType::SLIDER_S: {
                        SliderSettingBase* sliderSettingBase =
                            static_cast<SliderSettingBase*>(setting);
                        if(sliderSettingBase->valueType == ValueType::INT_T) {
                            SliderSetting<int>* intSlider =
                                static_cast<SliderSetting<int>*>(sliderSettingBase);
                            (*intSlider->valuePtr) = confValue.get<int>();
                        } else if(sliderSettingBase->valueType == ValueType::FLOAT_T) {
                            SliderSetting<float>* floatSlider =
                                static_cast<SliderSetting<float>*>(sliderSettingBase);
                            (*floatSlider->valuePtr) = confValue.get<float>();
                        }
                        break;
                    }
                }
            }
        }

        for(auto& window : windowList) {
            std::string windowName = window->name;

            if(obj.contains(windowName)) {
                json confValue = obj.at(windowName);
                if(confValue.is_null())
                    continue;

                if(confValue.contains("isExtended")) {
                    window->extended = confValue["isExtended"].get<bool>();
                }

                if(confValue.contains("pos")) {
                    window->pos.x = confValue["pos"]["x"].get<float>();
                    window->pos.y = confValue["pos"]["y"].get<float>();
                }
            }
        }
    }
}

void ClickGUI::onSaveConfig(void* confVoid) {
    json* conf = reinterpret_cast<json*>(confVoid);
    std::string modName = this->getModuleName();
    json obj = (*conf)[modName];

    obj["enabled"] = this->isEnabled();

    for(auto& setting : getSettingList()) {
        std::string settingName = setting->name;

        switch(setting->type) {
            case SettingType::BOOL_S: {
                BoolSetting* boolSetting = static_cast<BoolSetting*>(setting);
                obj[settingName] = (*boolSetting->value);
                break;
            }
            case SettingType::KEYBIND_S: {
                KeybindSetting* keybindSetting = static_cast<KeybindSetting*>(setting);
                obj[settingName] = (*keybindSetting->value);
                break;
            }
            case SettingType::ENUM_S: {
                EnumSetting* enumSetting = static_cast<EnumSetting*>(setting);
                obj[settingName] = (*enumSetting->value);
                break;
            }
            case SettingType::COLOR_S: {
                ColorSetting* colorSetting = static_cast<ColorSetting*>(setting);
                obj[settingName] = ColorUtil::ColorToHexString((*colorSetting->colorPtr));
                break;
            }
            case SettingType::SLIDER_S: {
                SliderSettingBase* sliderSettingBase = static_cast<SliderSettingBase*>(setting);
                if(sliderSettingBase->valueType == ValueType::INT_T) {
                    SliderSetting<int>* intSlider =
                        static_cast<SliderSetting<int>*>(sliderSettingBase);
                    obj[settingName] = (*intSlider->valuePtr);
                } else if(sliderSettingBase->valueType == ValueType::FLOAT_T) {
                    SliderSetting<float>* floatSlider =
                        static_cast<SliderSetting<float>*>(sliderSettingBase);
                    obj[settingName] = (*floatSlider->valuePtr);
                }
                break;
            }
        }
    }

    for(auto& window : windowList) {
        obj[window->name]["isExtended"] = window->extended;
        obj[window->name]["pos"]["x"] = window->pos.x;
        obj[window->name]["pos"]["y"] = window->pos.y;
    }

    (*conf)[modName] = obj;
}