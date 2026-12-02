#pragma once
// In-memory synthesized PCM audio for exploration, combat, loot, crafting, and quests.

#include "core/Types.hpp"
#include <random>

namespace hg {

enum class Cue {
    Step = 0,
    Click = 1,
    Blocked = 2,
    Talk = 3,
    Slash = 4,
    FireCast = 5,
    FrostCast = 6,
    Hit = 7,
    Crit = 8,
    Dodge = 9,
    Loot = 10,
    Craft = 11,
    QuestDone = 12
};

struct SynthAudio {
    static constexpr int COUNT = 13;
    std::array<std::array<Sound, 2>, COUNT> voices{};
    std::array<int, COUNT> nextVoice{};
    bool enabled = false;
    bool muted = false;

    void init() {
        InitAudioDevice();
        enabled = IsAudioDeviceReady();
        if (!enabled) return;

        std::mt19937 rng(8731);
        std::uniform_real_distribution<float> white(-1.0f, 1.0f);

        for (int k = 0; k < COUNT; ++k) {
            bool isChime = (k == int(Cue::Loot) || k == int(Cue::Craft) || k == int(Cue::QuestDone));
            float dur = isChime ? 0.34f : (k == int(Cue::FireCast) || k == int(Cue::FrostCast)) ? 0.22f : (k == int(Cue::Step)) ? 0.055f : 0.12f;
            std::vector<int16_t> pcm(size_t(44100 * dur));
            double phase = 0.0;
            float lp = 0.0f;

            for (size_t i = 0; i < pcm.size(); ++i) {
                float t = float(i) / 44100.0f;
                float u = t / dur;
                double s = 0.0;
                if (isChime) {
                    int notes = (k == int(Cue::QuestDone)) ? 4 : (k == int(Cue::Craft) ? 3 : 2);
                    for (int j = 0; j < notes; ++j) {
                        float age = t - j * 0.065f;
                        if (age < 0.0f) continue;
                        double baseF = (k == int(Cue::QuestDone)) ? 440.0 : (k == int(Cue::Craft) ? 390.0 : 580.0);
                        double mul = std::array{1.0, 1.25, 1.5, 2.0}[j];
                        s += std::sin(2.0 * PI * baseF * mul * age) * std::exp(-16.0 * age);
                    }
                    s *= 0.45;
                } else if (k == int(Cue::Step) || k == int(Cue::Dodge) || k == int(Cue::Slash)) {
                    lp += (k == int(Cue::Slash) ? 0.45f : 0.22f) * (white(rng) - lp);
                    double f0 = (k == int(Cue::Slash)) ? 760.0 : (k == int(Cue::Dodge)) ? 320.0 : 120.0;
                    phase += 2.0 * PI * f0 * std::pow(0.25, u) / 44100.0;
                    s = (0.45 * std::sin(phase) + 0.55 * lp) * std::exp(-6.5 * u);
                } else {
                    double f0 = 380.0;
                    if (k == int(Cue::Click)) f0 = 680.0;
                    if (k == int(Cue::Blocked)) f0 = 135.0;
                    if (k == int(Cue::FireCast)) f0 = 240.0;
                    if (k == int(Cue::FrostCast)) f0 = 960.0;
                    if (k == int(Cue::Hit)) f0 = 210.0;
                    if (k == int(Cue::Crit)) f0 = 540.0;
                    phase += 2.0 * PI * f0 * std::pow(k == int(Cue::FrostCast) ? 1.8 : 0.3, u) / 44100.0;
                    lp += 0.3f * (white(rng) - lp);
                    s = (0.65 * std::sin(phase) + (k == int(Cue::FireCast) || k == int(Cue::Hit) ? 0.45 * lp : 0.1 * lp)) * std::exp(-5.0 * u);
                }
                float env = std::min(1.0f, t / 0.002f) * std::min(1.0f, (dur - t) / 0.008f);
                float vol = (k == int(Cue::Step)) ? 0.20f : 0.36f;
                pcm[i] = int16_t(std::clamp(s * vol * env, -1.0, 1.0) * 32767.0);
            }

            Wave w{};
            w.frameCount = unsigned(pcm.size());
            w.sampleRate = 44100;
            w.sampleSize = 16;
            w.channels = 1;
            w.data = pcm.data();
            for (auto& snd : voices[k]) {
                snd = LoadSoundFromWave(w);
                if (snd.frameCount) SetSoundVolume(snd, 0.48f);
            }
        }
    }

    void play(Cue c) {
        if (!enabled || muted) return;
        int k = int(c);
        Sound s = voices[k][nextVoice[k]++ % 2];
        if (s.frameCount) {
            StopSound(s);
            SetSoundPitch(s, float(GetRandomValue(93, 107)) / 100.0f);
            PlaySound(s);
        }
    }

    void toggleMute() {
        muted = !muted;
        if (muted && enabled)
            for (auto& pair : voices)
                for (auto s : pair)
                    if (s.frameCount) StopSound(s);
    }

    void shutdown() {
        if (!enabled) return;
        for (auto& pair : voices)
            for (auto s : pair)
                if (s.frameCount) UnloadSound(s);
        CloseAudioDevice();
        enabled = false;
    }
};

} // namespace hg
