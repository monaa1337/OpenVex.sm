#pragma once
#include "../../ModuleBase/Module.h"

class CustomFont : public Module {
public:
	EnumSetting* fontEnumSetting = nullptr;
	int fontMode = 6;
	int fontSize = 22;
	bool italic = false;
	bool shadow = false;
	std::string getSelectedFont();
public:

	CustomFont();

	bool isEnabled() override;
	bool isVisible() override;
};
