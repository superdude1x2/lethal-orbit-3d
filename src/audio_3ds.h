#pragma once
#include <cstdint>

namespace ns {

class Audio3DS {
public:
    bool init();
    void shutdown();
    void playEvents(uint32_t sfxEvents);

private:
    bool ready = false;
    int16_t* toneBuf = nullptr;
    void playTone(float freqHz, float durSec, float vol);
};

} // namespace ns
