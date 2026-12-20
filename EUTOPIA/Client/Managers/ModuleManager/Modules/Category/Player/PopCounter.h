#pragma once
#include <AnimationUtil.h>
#include <ColorUtil.h>
#include <DrawUtil.h>

#include <chrono>
#include <vector>

#include "../../ModuleBase/Module.h"

struct PopAnimationData {
    Vec3<float> startPos;    
    Vec3<float> currentPos;  
    float startTime;         
    float duration;          
    UIColor color;           
    UIColor lineColor;       
    float pitch;             
    float yaw;               
    bool isFinished;         

    PopAnimationData(Vec3<float> pos, float p, float y) {
        startPos = pos;
        currentPos = pos;
        startTime = GetTickCount64() / 1000.0f;
        duration = 3.0f;  
        pitch = p;
        yaw = y;
        isFinished = false;

        generateRandomColor();
    }

   private:
    void generateRandomColor() {
        int colorType = rand() % 6;
        switch(colorType) {
            case 0:
                color = UIColor(255, rand() % 128 + 127, rand() % 128, 200);
                break;  
            case 1:
                color = UIColor(rand() % 128, 255, rand() % 128 + 127, 200);
                break;  
            case 2:
                color = UIColor(rand() % 128, rand() % 128 + 127, 255, 200);
                break;  
            case 3:
                color = UIColor(255, 255, rand() % 128, 200);
                break;  
            case 4:
                color = UIColor(255, rand() % 128, 255, 200);
                break;  
            case 5:
                color = UIColor(rand() % 128 + 127, 255, 255, 200);
                break;  
        }
        lineColor = UIColor(color.r, color.g, color.b, 255);  
    }
};

class PopCounter : public Module {
   private:
    bool sendchat = false;
    bool popcham = true;
    std::string names = "PopCounter";

    std::vector<PopAnimationData> popAnimations;

   public:
    PopCounter();
    void onNormalTick(LocalPlayer* localPlayer) override;
    void onLevelRender() override;
};