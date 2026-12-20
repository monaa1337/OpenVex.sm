#pragma once
#include "../FuncHook.h"

class KeyMouseHook : public FuncHook {
private:
	using func_t = void(__fastcall*)(__int64, char, char, __int16, __int16, __int16, __int16, char);
	static inline func_t oFunc;

	static void mouseInputCallback(__int64 a1, char mouseButton, char isDown, __int16 mouseX, __int16 mouseY, __int16 relativeMovementX, __int16 relativeMovementY, char a8) {

		GC::keyMousePtr = (void*)(a1 + 0x10);
        // Scroll (mouseButton == 4) eventinde koordinatlar 0,0 gelir; mpos'u ezme.
        if(mouseButton != 4 && (mouseX != 0 || mouseY != 0))
            RenderUtil::mpos = Vec2<float>((float)mouseX, (float)mouseY);

		
       
		static ClickGUI* clickGuiMod = ModuleManager::getModule<ClickGUI>();
        static Editor* EditorMod = ModuleManager::getModule<Editor>();
    
        
        if(clickGuiMod->isEnabled()) {
			clickGuiMod->onMouseUpdate(Vec2<float>((float)mouseX, (float)mouseY), mouseButton, isDown);
			return;
		}
        
        else if(EditorMod->isEnabled()) {
            EditorMod->onMouseUpdate(Vec2<float>((float)mouseX, (float)mouseY), mouseButton, isDown);
            return;
        }
		oFunc(a1, mouseButton, isDown, mouseX, mouseY, relativeMovementX, relativeMovementY, a8);
	}
public:
	KeyMouseHook() {
		OriginFunc = (void*)&oFunc;
		func = (void*)&mouseInputCallback;
	}
};