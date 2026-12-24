#include "audio_3ds.h"
#include "game_sim.h"
#include <3ds.h>
#include <cmath>
#include <cstring>

namespace ns {

static constexpr int kSampleRate = 22050;
static constexpr int kMaxSamples = 4096;

bool Audio3DS::init() {
    Result rc = ndspInit();
    if (R_FAILED(rc)) {
        ready = false;
        return false;
    }
    toneBuf = static_cast<int16_t*>(linearAlloc(kMaxSamples * sizeof(int16_t)));
    if (!toneBuf) {
        ndspExit();
        ready = false;
        return false;
    }
    ndspSetOutputMode(NDSP_OUTPUT_MONO);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, static_cast<float>(kSampleRate));
    ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
    float mix[12] = {0};
    mix[0] = 1.0f;
    mix[1] = 1.0f;
    ndspChnSetMix(0, mix);
    ready = true;
    return true;
}

void Audio3DS::shutdown() {
    if (ready) {
        ndspChnWaveBufClear(0);
        if (toneBuf) {
            linearFree(toneBuf);
            toneBuf = nullptr;
        }
        ndspExit();
        ready = false;
    }
}

void Audio3DS::playTone(float freqHz, float durSec, float vol) {
    if (!ready || !toneBuf) return;
    int count = static_cast<int>(durSec * kSampleRate);
    if (count > kMaxSamples) count = kMaxSamples;
    if (count < 64) count = 64;

    const float twoPi = 6.283185307f;
    for (int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        float env = 1.0f - (static_cast<float>(i) / static_cast<float>(count));
        float wave = std::sin(twoPi * freqHz * t);
        toneBuf[i] = static_cast<int16_t>(wave * env * vol * 32767.0f);
    }
    DSP_FlushDataCache(toneBuf, static_cast<u32>(count * sizeof(int16_t)));

    static ndspWaveBuf wb;
    std::memset(&wb, 0, sizeof(wb));
    wb.data_vaddr = toneBuf;
    wb.nsamples = static_cast<u32>(count);
    wb.looping = false;
    ndspChnWaveBufClear(0);
    ndspChnWaveBufAdd(0, &wb);
}

void Audio3DS::playEvents(uint32_t ev) {
    if (!ready || ev == SFX_NONE) return;
    if (ev & SFX_EMP)             playTone(180.0f, 0.18f, 0.25f);
    else if (ev & SFX_BOSS)       playTone(110.0f, 0.18f, 0.25f);
    else if (ev & SFX_LEVELUP)    playTone(880.0f, 0.14f, 0.20f);
    else if (ev & SFX_PLAYER_HIT) playTone(150.0f, 0.12f, 0.22f);
    else if (ev & SFX_TELEPORT)   playTone(720.0f, 0.10f, 0.16f);
    else if (ev & SFX_DASH)       playTone(540.0f, 0.08f, 0.14f);
    else if (ev & SFX_SLOW)       playTone(300.0f, 0.14f, 0.16f);
    else if (ev & SFX_KILL)       playTone(260.0f, 0.06f, 0.12f);
    else if (ev & SFX_GEM)        playTone(980.0f, 0.04f, 0.08f);
    else if (ev & SFX_UI_OK)      playTone(660.0f, 0.05f, 0.12f);
    else if (ev & SFX_UI_ERR)     playTone(170.0f, 0.09f, 0.14f);
    else if (ev & SFX_SHOOT)      playTone(520.0f, 0.03f, 0.05f);
}

} // namespace ns
