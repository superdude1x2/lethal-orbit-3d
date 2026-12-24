#include "audio_3ds.h"
#include "game_sim.h"
#include <3ds.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ns {

static constexpr int kSampleRate = 22050;
static constexpr int kMaxSfxSamples = 4096;
static constexpr int kMusicChunkSamples = 4096; // ~185ms per double-buffer chunk
static constexpr float kTwoPi = 6.283185307f;

static ndspWaveBuf s_sfxWb;
static ndspWaveBuf s_musicWb[2];

// Upbeat rhythmic "ba, ba, ba, bada" synth pattern (NO droning low notes!)
static constexpr float kLevelLeadNotes[8] = {329.63f, 329.63f, 329.63f, 392.00f, 329.63f, 293.66f, 392.00f, 440.00f};
static constexpr bool  kLevelDoubleHit[8] = {false,   false,   false,   true,    false,   false,   true,    false};

// Clean upbeat menu arpeggio (no low drone pad)
static constexpr float kMenuArpNotes[8] = {329.63f, 392.00f, 493.88f, 392.00f, 293.66f, 369.99f, 440.00f, 369.99f};

bool Audio3DS::init() {
    Result rc = ndspInit();
    if (R_FAILED(rc)) {
        ready = false;
        return false;
    }
    sfxBuf = static_cast<int16_t*>(linearAlloc(kMaxSfxSamples * sizeof(int16_t)));
    musicBuf[0] = static_cast<int16_t*>(linearAlloc(kMusicChunkSamples * sizeof(int16_t)));
    musicBuf[1] = static_cast<int16_t*>(linearAlloc(kMusicChunkSamples * sizeof(int16_t)));
    if (!sfxBuf || !musicBuf[0] || !musicBuf[1]) {
        if (sfxBuf) linearFree(sfxBuf);
        if (musicBuf[0]) linearFree(musicBuf[0]);
        if (musicBuf[1]) linearFree(musicBuf[1]);
        sfxBuf = nullptr;
        musicBuf[0] = musicBuf[1] = nullptr;
        ndspExit();
        ready = false;
        return false;
    }

    ndspSetOutputMode(NDSP_OUTPUT_MONO);
    float mix[12] = {0};
    mix[0] = 1.0f;
    mix[1] = 1.0f;

    // Channel 0: SFX
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, static_cast<float>(kSampleRate));
    ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(0, mix);

    // Channel 1: Background Music (double-buffered stream)
    ndspChnSetInterp(1, NDSP_INTERP_LINEAR);
    ndspChnSetRate(1, static_cast<float>(kSampleRate));
    ndspChnSetFormat(1, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(1, mix);

    std::memset(&s_sfxWb, 0, sizeof(s_sfxWb));
    std::memset(&s_musicWb[0], 0, sizeof(s_musicWb[0]));
    std::memset(&s_musicWb[1], 0, sizeof(s_musicWb[1]));
    s_musicWb[0].status = NDSP_WBUF_FREE;
    s_musicWb[1].status = NDSP_WBUF_FREE;

    ready = true;
    return true;
}

void Audio3DS::shutdown() {
    if (ready) {
        ndspChnWaveBufClear(0);
        ndspChnWaveBufClear(1);
        if (sfxBuf) linearFree(sfxBuf);
        if (musicBuf[0]) linearFree(musicBuf[0]);
        if (musicBuf[1]) linearFree(musicBuf[1]);
        sfxBuf = nullptr;
        musicBuf[0] = musicBuf[1] = nullptr;
        ndspExit();
        ready = false;
    }
}

void Audio3DS::fillMusicBuffer(int bufIdx) {
    int16_t* dst = musicBuf[bufIdx];
    if (!dst) return;

    const bool isLevel = (activeTrack == MusicTrack::LEVEL);
    const float tempoMul = isLevel ? (musicSlowed ? 0.52f : (musicFast ? 1.45f : 1.0f)) : 1.0f;
    const float pitchMul = isLevel ? (musicSlowed ? 0.65f : (musicFast ? 1.25f : 1.0f)) : 1.0f;
    const uint32_t stepSamples = static_cast<uint32_t>((isLevel ? 5512.0f : 8820.0f) / tempoMul); // ~0.25s / ~0.4s per step

    for (int i = 0; i < kMusicChunkSamples; ++i) {
        if (musicMuted || activeTrack == MusicTrack::NONE) {
            dst[i] = 0;
            continue;
        }
        uint32_t pos = musicSampleCursor++;
        uint32_t stepIdx = (pos / stepSamples) & 7u;
        float stepFrac = static_cast<float>(pos % stepSamples) / static_cast<float>(stepSamples);
        float sample = 0.0f;

        if (activeTrack == MusicTrack::MENU) {
            // Crisp upbeat synth arpeggio (no low drone pad!)
            float arpFreq = kMenuArpNotes[stepIdx];
            musicPhaseLead += kTwoPi * arpFreq / static_cast<float>(kSampleRate);
            if (musicPhaseLead > kTwoPi) musicPhaseLead -= kTwoPi;
            float localF = stepFrac;
            float env = (localF < 0.05f) ? (localF / 0.05f) : ((1.0f - localF) * (1.0f - localF));
            sample = std::sin(musicPhaseLead) * env * 0.14f;
        } else {
            // Upbeat rhythmic "ba, ba, ba, bada" melody + crisp hi-hat (no droning low notes!)
            float leadFreq = kLevelLeadNotes[stepIdx] * pitchMul;
            bool dbl = kLevelDoubleHit[stepIdx];
            float hitFrac = dbl ? ((stepFrac < 0.5f) ? (stepFrac * 2.0f) : ((stepFrac - 0.5f) * 2.0f)) : stepFrac;
            float noteFreq = (dbl && stepFrac >= 0.5f) ? (leadFreq * 1.122f) : leadFreq;

            musicPhaseLead += kTwoPi * noteFreq / static_cast<float>(kSampleRate);
            if (musicPhaseLead > kTwoPi) musicPhaseLead -= kTwoPi;

            // Punchy short pluck envelope
            float env = (hitFrac < 0.04f) ? (hitFrac / 0.04f) : std::max(0.0f, 1.0f - hitFrac * 1.65f);
            float tone = std::sin(musicPhaseLead) * 0.7f + ((musicPhaseLead < kTwoPi * 0.5f) ? 0.3f : -0.3f);
            float lead = tone * env * 0.15f;

            // Crisp hi-hat tick
            float hat = 0.0f;
            if (stepFrac < 0.07f) {
                uint32_t noise = (pos * 1103515245u + 12345u) >> 16;
                float n = (static_cast<float>(noise & 0xFFu) / 127.5f) - 1.0f;
                hat = n * (1.0f - stepFrac / 0.07f) * 0.055f;
            }
            sample = lead + hat;
        }

        if (sample > 0.95f) sample = 0.95f;
        if (sample < -0.95f) sample = -0.95f;
        dst[i] = static_cast<int16_t>(sample * 32767.0f);
    }

    DSP_FlushDataCache(dst, static_cast<u32>(kMusicChunkSamples * sizeof(int16_t)));
}

void Audio3DS::queueMusicBuffer(int bufIdx) {
    if (!ready || !musicBuf[bufIdx]) return;
    fillMusicBuffer(bufIdx);
    std::memset(&s_musicWb[bufIdx], 0, sizeof(ndspWaveBuf));
    s_musicWb[bufIdx].data_vaddr = musicBuf[bufIdx];
    s_musicWb[bufIdx].nsamples = static_cast<u32>(kMusicChunkSamples);
    s_musicWb[bufIdx].looping = false;
    ndspChnWaveBufAdd(1, &s_musicWb[bufIdx]);
}

void Audio3DS::updateMusic(MusicTrack track, bool paused, bool slowed, bool fastForward) {
    if (!ready) return;

    musicMuted = paused;
    musicSlowed = slowed;
    musicFast = fastForward;

    if (track != activeTrack) {
        activeTrack = track;
        musicSampleCursor = 0;
        musicPhaseBass = 0.0f;
        musicPhaseLead = 0.0f;
        ndspChnWaveBufClear(1);
        s_musicWb[0].status = NDSP_WBUF_FREE;
        s_musicWb[1].status = NDSP_WBUF_FREE;
        nextMusicBuf = 0;
    }

    if (activeTrack == MusicTrack::NONE) return;

    // Keep both double-buffers queued
    for (int k = 0; k < 2; ++k) {
        int idx = (nextMusicBuf + k) & 1;
        if (s_musicWb[idx].status == NDSP_WBUF_DONE || s_musicWb[idx].status == NDSP_WBUF_FREE) {
            queueMusicBuffer(idx);
            nextMusicBuf = (idx + 1) & 1;
        }
    }
}

void Audio3DS::playTone(float freqHz, float durSec, float vol) {
    if (!ready || !sfxBuf) return;
    int count = static_cast<int>(durSec * kSampleRate);
    if (count > kMaxSfxSamples) count = kMaxSfxSamples;
    if (count < 64) count = 64;

    for (int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        float env = 1.0f - (static_cast<float>(i) / static_cast<float>(count));
        float wave = std::sin(kTwoPi * freqHz * t);
        sfxBuf[i] = static_cast<int16_t>(wave * env * vol * 32767.0f);
    }
    DSP_FlushDataCache(sfxBuf, static_cast<u32>(count * sizeof(int16_t)));

    std::memset(&s_sfxWb, 0, sizeof(s_sfxWb));
    s_sfxWb.data_vaddr = sfxBuf;
    s_sfxWb.nsamples = static_cast<u32>(count);
    s_sfxWb.looping = false;
    ndspChnWaveBufClear(0);
    ndspChnWaveBufAdd(0, &s_sfxWb);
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
