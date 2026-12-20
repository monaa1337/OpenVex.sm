#pragma once
#include <chrono>

#include "../../ModuleBase/Module.h"

class UserInfo : public Module {
   public:
    UserInfo();
    ~UserInfo();

    bool showTime = true;
    int opacity = 130;
    int offset = 10;
    bool showUsername = true;
    bool showServer = true;
    bool showPing = true;
    bool showPlaytime = true;
    void onD2DRender() override;

   private:
    UIColor textColor = UIColor(255, 255, 255);
};