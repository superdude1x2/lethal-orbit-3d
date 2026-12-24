#pragma once
#include <cstdint>

namespace ns {

enum class MusicTrack : int {
    NONE = 0,
    MENU = 1,
    LEVEL = 2
};

class Audio3DS {
public:
    bool init();
    void shutdown();
    void playEvents(uint32_t sfxEvents);
    void updateMusic(MusicTrack track, bool paused, bool slowed, bool fastForward);

private:
    bool ready = false;
    int16_t* sfxBuf = nullptr;
    int16_t* musicBuf[2] = {nullptr, nullptr};
    int nextMusicBuf = 0;
    MusicTrack activeTrack = MusicTrack::NONE;
    bool musicMuted = false;
    bool musicSlowed = false;
    bool musicFast = false;
    uint32_t musicSampleCursor = 0;
    float musicPhaseBass = 0.0f;
    float musicPhaseLead = 0.0f;

    void playTone(float freqHz, float durSec, float vol);
    void fillMusicBuffer(int bufIdx);
    void queueMusicBuffer(int bufIdx);
};

} // namespace ns
