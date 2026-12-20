#pragma once
#include "../../ModuleBase/Module.h"

class KillauraReachY : public Module {
   private:
    int mode = 0;
    int modeNH = 0;
    int modeNZ = 0;
    int lastMoveTime = 30;
    int reverseTrick = 0;
    int canMove = 0;
    int timedd = 1700;
    int sleeped = 20;
    int mode2 = 1;
    float speed = 3.1f;
    float rangeLERP = 1.0f;
    float HorizontalSpeed = 1.f;
    float valuePaipy = 1.f;
    float maxTPDistance = 1.0f;
    int tpDelay = 1;
    int speedX = 14.0f;        
    int slowSpeedX = 14.0f;    
    int maxMoveSpeed = 14.0f;  
    int attackdelay = 600.0f;  
    int moveDistance = 14.0f;  
    int delayVariable = 0;     
    int Mode = 0;              
    int tickCount;

    float startY = 0.f;       
    float stepY = 1.7f;       
    bool reachedTop = false;  

    float moveDirection = 1.0f;  
    std::chrono::steady_clock::time_point lastTeleportTime;  
    const std::chrono::milliseconds minDelay = std::chrono::milliseconds(510);  

    std::chrono::steady_clock::time_point lastFKeyPressTime;
    bool canTeleport = true;
    int lastFPressTime = 0;
    bool drawBox = false;
    bool isTeleportAllowed();

    std::chrono::steady_clock::time_point fCooldownStart;
    std::chrono::steady_clock::time_point fPressStart;
    int fCooldown = 500;       
    int fPressDuration = 200;  

    void handleFKeyCooldown();

   public:
    KillauraReachY();
    std::string getModeText() override;
    void onEnable();

    float baseY = 0.f;  
    void onDisable();
    void onLevelRender();
};