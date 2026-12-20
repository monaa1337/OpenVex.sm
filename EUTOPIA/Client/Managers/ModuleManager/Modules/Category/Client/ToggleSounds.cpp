#define NOMINMAX
#include "ToggleSounds.h"

#include <Windows.h>
#include <xaudio2.h>

#include <cmath>
#include <cstring>

#include "../../../ModuleManager.h"

namespace {
constexpr int kSampleRate = 44100;

enum Wave { SINE = 0, SQUARE = 1, TRIANGLE = 2, SAW = 3, BELL = 4 };

float sampleWave(int wave, float phase, float t) {
    switch(wave) {
    case SQUARE: {
        float s = sinf(phase);
        return s >= 0.f ? 0.6f : -0.6f;
    }
    case TRIANGLE: {
        float frac = fmodf(phase / (2.f * 3.14159265f), 1.f);
        return 4.f * fabsf(frac - 0.5f) - 1.f;
    }
    case SAW: {
        float frac = fmodf(phase / (2.f * 3.14159265f), 1.f);
        return (frac * 2.f - 1.f) * 0.7f;
    }
    case BELL:
        return (sinf(phase) + 0.5f * sinf(phase * 2.f) * expf(-t * 4.f) +
                0.25f * sinf(phase * 3.01f) * expf(-t * 6.f)) *
               0.65f;
    default:
        return sinf(phase);
    }
}

void addNote(std::vector<int16_t>& out, float f0, float f1, float durationSec, int wave,
             float decay = 5.f, float amp = 0.35f) {
    int samples = (int)(durationSec * kSampleRate);
    if(samples <= 0)
        return;
    size_t base = out.size();
    out.resize(base + samples);
    float phase = 0.f;
    for(int i = 0; i < samples; i++) {
        float t = (float)i / (float)samples;
        float freq = f0 + (f1 - f0) * t;
        phase += 2.f * 3.14159265f * freq / (float)kSampleRate;
        float env = 1.f;
        float attack = (float)i / (0.004f * kSampleRate);
        if(attack < 1.f)
            env *= attack;
        float release = (float)(samples - i) / (0.012f * kSampleRate);
        if(release < 1.f)
            env *= release;
        env *= expf(-decay * t);
        float s = sampleWave(wave, phase, t) * amp * env;
        int v = (int)(s * 32767.f);
        if(v > 32767) v = 32767;
        if(v < -32768) v = -32768;
        out[base + i] = (int16_t)v;
    }
}

void addSilence(std::vector<int16_t>& out, float durationSec) {
    int samples = (int)(durationSec * kSampleRate);
    if(samples > 0)
        out.resize(out.size() + samples, 0);
}

void buildSound(int pack, bool enabled, std::vector<int16_t>& out) {
    out.clear();
    switch(pack) {
    case 0:  // Celestial
        if(enabled) {
            addNote(out, 1046.5f, 1046.5f, 0.09f, BELL, 6.f, 0.35f);
            addSilence(out, 0.04f);
            addNote(out, 1318.5f, 1318.5f, 0.09f, BELL, 6.f, 0.35f);
            addSilence(out, 0.04f);
            addNote(out, 1568.0f, 1568.0f, 0.09f, BELL, 6.f, 0.35f);
            addSilence(out, 0.04f);
            addNote(out, 2093.0f, 2093.0f, 0.18f, BELL, 5.f, 0.35f);
        } else {
            addNote(out, 2093.0f, 2093.0f, 0.08f, BELL, 7.f, 0.32f);
            addSilence(out, 0.03f);
            addNote(out, 1568.0f, 1568.0f, 0.08f, BELL, 7.f, 0.32f);
            addSilence(out, 0.03f);
            addNote(out, 1046.5f, 1046.5f, 0.16f, BELL, 6.f, 0.32f);
        }
        break;
    case 1:  // Crystal
        if(enabled) {
            addNote(out, 1568.f, 1568.f, 0.06f, SINE, 8.f, 0.32f);
            addNote(out, 2093.f, 2093.f, 0.06f, SINE, 8.f, 0.32f);
            addNote(out, 2637.f, 2637.f, 0.08f, SINE, 7.f, 0.34f);
        } else {
            addNote(out, 2637.f, 2637.f, 0.06f, SINE, 8.f, 0.3f);
            addNote(out, 2093.f, 2093.f, 0.06f, SINE, 8.f, 0.3f);
            addNote(out, 1568.f, 1568.f, 0.1f, SINE, 7.f, 0.3f);
        }
        break;
    case 2:  // Bell
        if(enabled) {
            addNote(out, 1975.f, 1975.f, 0.22f, BELL, 4.f, 0.38f);
            addSilence(out, 0.05f);
            addNote(out, 2637.f, 2637.f, 0.24f, BELL, 4.f, 0.35f);
        } else {
            addNote(out, 1318.f, 1318.f, 0.22f, BELL, 4.f, 0.35f);
            addSilence(out, 0.05f);
            addNote(out, 987.f, 987.f, 0.24f, BELL, 4.f, 0.32f);
        }
        break;
    case 3:  // Pluck
        if(enabled) {
            addNote(out, 659.f, 659.f, 0.08f, TRIANGLE, 6.f, 0.35f);
            addNote(out, 880.f, 880.f, 0.08f, TRIANGLE, 6.f, 0.35f);
            addNote(out, 1108.f, 1108.f, 0.12f, TRIANGLE, 5.f, 0.35f);
        } else {
            addNote(out, 1108.f, 1108.f, 0.08f, TRIANGLE, 6.f, 0.32f);
            addNote(out, 880.f, 880.f, 0.08f, TRIANGLE, 6.f, 0.32f);
            addNote(out, 659.f, 659.f, 0.12f, TRIANGLE, 5.f, 0.32f);
        }
        break;
    case 4:  // Laser
        if(enabled) {
            addNote(out, 420.f, 1800.f, 0.14f, SQUARE, 1.f, 0.28f);
            addNote(out, 1800.f, 2200.f, 0.06f, SQUARE, 3.f, 0.24f);
        } else {
            addNote(out, 1800.f, 380.f, 0.16f, SQUARE, 1.f, 0.26f);
        }
        break;
    case 5:  // Bubble
        if(enabled) {
            addNote(out, 350.f, 720.f, 0.07f, SINE, 4.f, 0.36f);
            addNote(out, 450.f, 920.f, 0.07f, SINE, 4.f, 0.36f);
            addNote(out, 600.f, 1250.f, 0.1f, SINE, 4.f, 0.36f);
        } else {
            addNote(out, 720.f, 340.f, 0.07f, SINE, 4.f, 0.32f);
            addNote(out, 520.f, 250.f, 0.1f, SINE, 4.f, 0.32f);
        }
        break;
    case 6:  // Chime
        if(enabled) {
            addNote(out, 880.f, 880.f, 0.12f, BELL, 5.f, 0.36f);
            addNote(out, 1320.f, 1320.f, 0.18f, BELL, 5.f, 0.36f);
        } else {
            addNote(out, 1320.f, 1320.f, 0.12f, BELL, 5.f, 0.33f);
            addNote(out, 880.f, 880.f, 0.18f, BELL, 5.f, 0.33f);
        }
        break;
    case 7:  // Retro
        if(enabled) {
            addNote(out, 523.f, 523.f, 0.055f, SQUARE, 1.f, 0.26f);
            addNote(out, 659.f, 659.f, 0.055f, SQUARE, 1.f, 0.26f);
            addNote(out, 784.f, 784.f, 0.055f, SQUARE, 1.f, 0.26f);
            addNote(out, 1046.f, 1046.f, 0.1f, SQUARE, 1.f, 0.26f);
        } else {
            addNote(out, 1046.f, 1046.f, 0.055f, SQUARE, 1.f, 0.24f);
            addNote(out, 784.f, 784.f, 0.055f, SQUARE, 1.f, 0.24f);
            addNote(out, 659.f, 659.f, 0.055f, SQUARE, 1.f, 0.24f);
            addNote(out, 523.f, 523.f, 0.1f, SQUARE, 1.f, 0.24f);
        }
        break;
    case 8:  // Click
        if(enabled) {
            addNote(out, 1100.f, 1700.f, 0.025f, SINE, 2.f, 0.4f);
            addSilence(out, 0.015f);
            addNote(out, 2200.f, 2200.f, 0.03f, SINE, 3.f, 0.32f);
        } else {
            addNote(out, 1500.f, 800.f, 0.035f, SINE, 3.f, 0.36f);
        }
        break;
    case 9:  // Synth
        if(enabled) {
            addNote(out, 440.f, 440.f, 0.06f, SAW, 1.f, 0.26f);
            addNote(out, 554.f, 554.f, 0.06f, SAW, 1.f, 0.26f);
            addNote(out, 659.f, 659.f, 0.06f, SAW, 1.f, 0.26f);
            addNote(out, 880.f, 880.f, 0.12f, SAW, 1.f, 0.26f);
        } else {
            addNote(out, 880.f, 880.f, 0.06f, SAW, 1.f, 0.24f);
            addNote(out, 659.f, 659.f, 0.06f, SAW, 1.f, 0.24f);
            addNote(out, 554.f, 554.f, 0.06f, SAW, 1.f, 0.24f);
            addNote(out, 440.f, 440.f, 0.12f, SAW, 1.f, 0.24f);
        }
        break;
    case 10:  // Drop
        if(enabled) {
            addNote(out, 900.f, 220.f, 0.24f, SINE, 2.f, 0.38f);
        } else {
            addNote(out, 620.f, 120.f, 0.26f, SINE, 2.f, 0.34f);
        }
        break;
    case 11:  // Harp
        if(enabled) {
            addNote(out, 523.f, 523.f, 0.06f, TRIANGLE, 5.f, 0.3f);
            addNote(out, 659.f, 659.f, 0.06f, TRIANGLE, 5.f, 0.3f);
            addNote(out, 784.f, 784.f, 0.06f, TRIANGLE, 5.f, 0.3f);
            addNote(out, 1046.f, 1046.f, 0.06f, TRIANGLE, 5.f, 0.3f);
            addNote(out, 1318.f, 1318.f, 0.14f, TRIANGLE, 4.f, 0.3f);
        } else {
            addNote(out, 1318.f, 1318.f, 0.06f, TRIANGLE, 5.f, 0.28f);
            addNote(out, 1046.f, 1046.f, 0.06f, TRIANGLE, 5.f, 0.28f);
            addNote(out, 784.f, 784.f, 0.06f, TRIANGLE, 5.f, 0.28f);
            addNote(out, 659.f, 659.f, 0.06f, TRIANGLE, 5.f, 0.28f);
            addNote(out, 523.f, 523.f, 0.14f, TRIANGLE, 4.f, 0.28f);
        }
        break;
    default:  // Alarm
        if(enabled) {
            for(int i = 0; i < 2; i++) {
                addNote(out, 880.f, 880.f, 0.06f, SQUARE, 1.f, 0.24f);
                addNote(out, 660.f, 660.f, 0.06f, SQUARE, 1.f, 0.24f);
            }
        } else {
            for(int i = 0; i < 2; i++) {
                addNote(out, 660.f, 660.f, 0.06f, SQUARE, 1.f, 0.22f);
                addNote(out, 440.f, 440.f, 0.06f, SQUARE, 1.f, 0.22f);
            }
        }
        break;
    }
}
}  // namespace

bool ToggleAudio::init() {
    if(ready)
        return true;
    if(FAILED(XAudio2Create(&xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR)) || !xaudio)
        return false;
    if(FAILED(xaudio->CreateMasteringVoice(&master)) || !master)
        return false;
    ready = true;
    return true;
}

ToggleAudio::ToggleAudio() {}
ToggleAudio::~ToggleAudio() {
    if(voice) {
        voice->Stop(0);
        voice->FlushSourceBuffers();
        voice->DestroyVoice();
        voice = nullptr;
    }
    if(master) {
        master->DestroyVoice();
        master = nullptr;
    }
    if(xaudio) {
        xaudio->Release();
        xaudio = nullptr;
    }
}

void ToggleAudio::play(const std::vector<int16_t>& samples, float volume) {
    if(samples.empty())
        return;
    if(!init())
        return;

    if(!voice) {
        WAVEFORMATEX wfx = {};
        wfx.wFormatTag = WAVE_FORMAT_PCM;
        wfx.nChannels = 1;
        wfx.nSamplesPerSec = kSampleRate;
        wfx.wBitsPerSample = 16;
        wfx.nBlockAlign = wfx.nChannels * wfx.wBitsPerSample / 8;
        wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
        if(FAILED(xaudio->CreateSourceVoice(&voice, &wfx)))
            return;
    }

    voice->Stop(0);
    voice->FlushSourceBuffers();
    pcm = samples;

    XAUDIO2_BUFFER buffer = {};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = (UINT32)(pcm.size() * sizeof(int16_t));
    buffer.pAudioData = (const BYTE*)pcm.data();
    if(FAILED(voice->SubmitSourceBuffer(&buffer)))
        return;

    if(volume < 0.f) volume = 0.f;
    if(volume > 1.f) volume = 1.f;
    voice->SetVolume(volume);
    voice->Start(0);
}

ToggleSounds::ToggleSounds()
    : Module("ToggleSounds", "Play sounds when toggling modules", Category::CLIENT) {
    registerSetting(new EnumSetting(
        "Sound", "Sound pack",
        {"Celestial", "Crystal", "Bell", "Pluck", "Laser", "Bubble", "Chime", "Retro", "Click",
         "Synth", "Drop", "Harp"},
        &soundMode, 1));
    registerSetting(new SliderSetting<float>("Volume", "Sound volume", &volume, 1.0f, 0.0f, 1.0f));
}

void ToggleSounds::onEnable() {
    moduleStates.clear();
    for(auto mod : ModuleManager::moduleList) {
        if(mod != this)
            moduleStates[mod->getModuleName()] = mod->isEnabled();
    }
}

void ToggleSounds::onDisable() {
    moduleStates.clear();
}

void ToggleSounds::playToggleSound(bool enabled) {
    std::vector<int16_t> samples;
    buildSound(soundMode, enabled, samples);
    audio.play(samples, volume);
}

void ToggleSounds::onClientTick() {
    if(!isEnabled())
        return;

    for(auto mod : ModuleManager::moduleList) {
        if(mod == this)
            continue;
        std::string name = mod->getModuleName();
        bool current = mod->isEnabled();
        auto it = moduleStates.find(name);
        if(it != moduleStates.end() && it->second != current) {
            playToggleSound(current);
        }
        moduleStates[name] = current;
    }
}