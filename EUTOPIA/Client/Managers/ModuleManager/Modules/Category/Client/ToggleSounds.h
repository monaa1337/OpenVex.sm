#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../ModuleBase/Module.h"

struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;

class ToggleAudio {
   private:
    IXAudio2* xaudio = nullptr;
    IXAudio2MasteringVoice* master = nullptr;
    IXAudio2SourceVoice* voice = nullptr;
    std::vector<int16_t> pcm;
    bool ready = false;
    bool init();

   public:
    ToggleAudio();
    ~ToggleAudio();
    void play(const std::vector<int16_t>& samples, float volume);
};

class ToggleSounds : public Module {
   private:
    ToggleAudio audio;
    int soundMode = 1;
    float volume = 1.0f;
    std::unordered_map<std::string, bool> moduleStates;

    void playToggleSound(bool enabled);

   public:
    ToggleSounds();
    void onEnable() override;
    void onDisable() override;
    void onClientTick() override;
};