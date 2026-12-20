#pragma once
#include "../../ModuleBase/Module.h"

class FixDesync : public Module {
   private:
    bool autoSm = false;
    int delay = 0;
    std::string autoSmName = "";
    int smFirst = 1;   
    int smSecond = 1;  

    int phase = 0;       
    int phaseTimer = 0;  
    bool hasRun = false;

    static constexpr int SERVER_WAIT = 30;         
    static constexpr int SERVER_LOBBY_DELAY = 8;   
    static constexpr int LOBBY_WAIT = 25;          
    static constexpr int TRANSFER_WAIT = 10;       

    void sendCommand(const std::string& cmd);
    std::string buildSMName() const;

   public:
    FixDesync();

    std::string getModeText() override;
    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onReceivePacket(Packet* packet, bool* cancel) override;
};
