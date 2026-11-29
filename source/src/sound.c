#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "miso.h"

#define SAMPLE_RATE     44100
#define BLOCK_SAMPLES   192
#define NUM_BLOCKS      4
#define MAX_VOICES      16
#define MAX_WAV_SAMPLES 22050
#define TWO_PI          6.2831853f

typedef struct {
    int16_t *samples;
    int length;
} SoundClip;

typedef struct {
    const SoundClip *clip;
    int pos;
    float gain;
} ActiveVoice;

static struct {
    CRITICAL_SECTION lock;
    HANDLE thread;
    HANDLE wake_event;
    HWAVEOUT wave_out;
    WAVEHDR headers[NUM_BLOCKS];
    int16_t buffers[NUM_BLOCKS][BLOCK_SAMPLES];
    SoundClip down_alpha[6];
    SoundClip down_wide[3];
    SoundClip up_key[3];
    SoundClip mouse_click[2];
    ActiveVoice voices[MAX_VOICES];
    int initialized;
    volatile LONG enabled;
    volatile LONG stopping;
    uint32_t rng;
} snd;

static uint32_t next_rand(void) {
    snd.rng = snd.rng * 1664525u + 1013904223u;
    return snd.rng;
}

static float rand_float(float lo, float hi) {
    float u = (float)((next_rand() >> 8) & 0xFFFFFFu) / (float)0x1000000u;
    return lo + u * (hi - lo);
}

/*
 * Crisp tactile click synthesis matching the clean mouse-switch profile:
 * tight sub-3 ms switch snap + fast-decaying micro-housing click, DC-balanced.
 */
static void make_key_clip(SoundClip *clip, int duration_ms, float body_hz, float tap_hz,
                          float tap_amp, float body_amp, float decay_body, float decay_tap,
                          float micro_dust_amp) {
    int n = (SAMPLE_RATE * duration_ms) / 1000;
    clip->samples = (int16_t *)malloc((size_t)n * sizeof(int16_t));
    clip->length = n;
    if (!clip->samples) { clip->length = 0; return; }

    float lp1 = 0.0f;
    float lp2 = 0.0f;
    float dc_x1 = 0.0f;
    float dc_y1 = 0.0f;
    float dur = (float)n / (float)SAMPLE_RATE;
    float fade_start = dur > 0.006f ? dur - 0.006f : dur * 0.6f;

    for (int i = 0; i < n; ++i) {
        float t = (float)i / (float)SAMPLE_RATE;

        float tap_env = expf(-t * decay_tap);
        float tap = (sinf(TWO_PI * tap_hz * t) + 0.30f * sinf(TWO_PI * (tap_hz * 1.48f) * t)) * tap_amp * tap_env;

        float white = rand_float(-1.0f, 1.0f);
        lp1 += 0.24f * (white - lp1);
        lp2 += 0.24f * (lp1 - lp2);
        float dust = lp2 * micro_dust_amp * expf(-t * 1150.0f);

        float body = sinf(TWO_PI * body_hz * t) * expf(-t * decay_body)
                   + 0.28f * sinf(TWO_PI * (body_hz * 1.62f) * t) * expf(-t * (decay_body * 1.55f));
        body *= body_amp;

        float raw = tap + dust + body;
        float clean = raw - dc_x1 + 0.992f * dc_y1;
        dc_x1 = raw;
        dc_y1 = clean;

        float attack = t < 0.00035f ? (0.5f - 0.5f * cosf(3.1415926f * t / 0.00035f)) : 1.0f;
        float release = t > fade_start ? (0.5f + 0.5f * cosf(3.1415926f * (t - fade_start) / (dur - fade_start))) : 1.0f;

        float s = clean * attack * release;
        if (s > 0.92f) s = 0.92f;
        if (s < -0.92f) s = -0.92f;
        clip->samples[i] = (int16_t)(s * 24500.0f);
    }
}

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static float read_pcm_sample(const uint8_t *p, int bits) {
    if (bits == 8) return ((float)p[0] - 128.0f) / 128.0f;
    if (bits == 16) {
        int16_t v = (int16_t)rd_u16(p);
        return (float)v / 32768.0f;
    }
    if (bits == 24) {
        int32_t v = ((int32_t)p[0]) | ((int32_t)p[1] << 8) | ((int32_t)(int8_t)p[2] << 16);
        return (float)v / 8388608.0f;
    }
    return 0.0f;
}

static int try_load_wav_file(const wchar_t *path, SoundClip *dst) {
    HANDLE hf = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return 0;

    DWORD fsize = GetFileSize(hf, NULL);
    if (fsize == INVALID_FILE_SIZE || fsize < 44 || fsize > 4u * 1024u * 1024u) {
        CloseHandle(hf);
        return 0;
    }
    uint8_t *raw = (uint8_t *)malloc(fsize);
    if (!raw) { CloseHandle(hf); return 0; }

    DWORD read_bytes = 0;
    BOOL ok = ReadFile(hf, raw, fsize, &read_bytes, NULL);
    CloseHandle(hf);
    if (!ok || read_bytes != fsize || memcmp(raw, "RIFF", 4) != 0 || memcmp(raw + 8, "WAVE", 4) != 0) {
        free(raw);
        return 0;
    }

    uint16_t fmt = 0, ch = 0, bits = 0;
    uint32_t src_rate = 0, data_off = 0, data_sz = 0;
    DWORD pos = 12;
    while (pos + 8 <= fsize) {
        uint32_t csz = rd_u32(raw + pos + 4);
        if (pos + 8 + csz > fsize) break;
        if (memcmp(raw + pos, "fmt ", 4) == 0 && csz >= 16) {
            fmt = rd_u16(raw + pos + 8);
            ch = rd_u16(raw + pos + 10);
            src_rate = rd_u32(raw + pos + 12);
            bits = rd_u16(raw + pos + 22);
        } else if (memcmp(raw + pos, "data", 4) == 0) {
            data_off = pos + 8;
            data_sz = csz;
        }
        pos += 8 + ((csz + 1u) & ~1u);
    }

    if (fmt != 1 || (ch != 1 && ch != 2) || (bits != 8 && bits != 16 && bits != 24) ||
        src_rate < 8000 || src_rate > 192000 || !data_off || data_sz == 0) {
        free(raw);
        return 0;
    }

    int frame_bytes = (int)ch * ((int)bits / 8);
    int src_frames = (int)(data_sz / (uint32_t)frame_bytes);
    if (src_frames <= 0) { free(raw); return 0; }

    double ratio = (double)SAMPLE_RATE / (double)src_rate;
    int dst_frames = (int)(src_frames * ratio);
    if (dst_frames > MAX_WAV_SAMPLES) dst_frames = MAX_WAV_SAMPLES;
    if (dst_frames < 1) dst_frames = 1;

    int16_t *pcm = (int16_t *)malloc((size_t)dst_frames * sizeof(int16_t));
    if (!pcm) { free(raw); return 0; }

    for (int i = 0; i < dst_frames; ++i) {
        double src_idx = (double)i / ratio;
        int i0 = (int)src_idx;
        if (i0 >= src_frames) i0 = src_frames - 1;
        int i1 = (i0 + 1 < src_frames) ? i0 + 1 : i0;
        float frac = (float)(src_idx - (double)i0);

        float s0 = 0.0f, s1 = 0.0f;
        const uint8_t *p0 = raw + data_off + (size_t)i0 * (size_t)frame_bytes;
        const uint8_t *p1 = raw + data_off + (size_t)i1 * (size_t)frame_bytes;
        int stride = (int)bits / 8;
        for (int c = 0; c < ch; ++c) {
            s0 += read_pcm_sample(p0 + (size_t)c * (size_t)stride, bits);
            s1 += read_pcm_sample(p1 + (size_t)c * (size_t)stride, bits);
        }
        s0 /= (float)ch;
        s1 /= (float)ch;
        float s = s0 + (s1 - s0) * frac;
        if (dst_frames - i <= 24) {
            s *= (float)(dst_frames - 1 - i) / 24.0f;
        }
        if (s > 0.98f) s = 0.98f;
        if (s < -0.98f) s = -0.98f;
        pcm[i] = (int16_t)(s * 32000.0f);
    }

    free(raw);
    free(dst->samples);
    dst->samples = pcm;
    dst->length = dst_frames;
    return 1;
}

static void apply_custom_wav_overrides(void) {
    wchar_t dir[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameW(NULL, dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (!slash) return;
    slash[1] = 0;

    static const wchar_t *const names[4] = { L"sounds\\key.wav", L"sounds\\space.wav", L"sounds\\up.wav", L"sounds\\mouse.wav" };
    SoundClip *groups[4] = { snd.down_alpha, snd.down_wide, snd.up_key, snd.mouse_click };
    int counts[4] = { 6, 3, 3, 2 };

    for (int g = 0; g < 4; ++g) {
        wchar_t path[MAX_PATH] = {0};
        if (wcslen(dir) + wcslen(names[g]) >= MAX_PATH) continue;
        wcscpy(path, dir);
        wcscat(path, names[g]);
        SoundClip loaded = {0};
        if (try_load_wav_file(path, &loaded)) {
            for (int k = 0; k < counts[g]; ++k) {
                if (k == 0) {
                    free(groups[g][k].samples);
                    groups[g][k] = loaded;
                } else {
                    int16_t *dup = (int16_t *)malloc((size_t)loaded.length * sizeof(int16_t));
                    if (dup) {
                        memcpy(dup, loaded.samples, (size_t)loaded.length * sizeof(int16_t));
                        free(groups[g][k].samples);
                        groups[g][k].samples = dup;
                        groups[g][k].length = loaded.length;
                    }
                }
            }
        }
    }
}

static void enqueue_clip(const SoundClip *clip, float gain) {
    if (!snd.initialized || !snd.enabled || !clip || !clip->samples || clip->length <= 0) return;
    EnterCriticalSection(&snd.lock);
    int slot = -1;
    int max_pos = -1;
    int oldest = 0;
    for (int i = 0; i < MAX_VOICES; ++i) {
        if (!snd.voices[i].clip) { slot = i; break; }
        if (snd.voices[i].pos > max_pos) { max_pos = snd.voices[i].pos; oldest = i; }
    }
    if (slot < 0) slot = oldest;
    snd.voices[slot] = (ActiveVoice){ clip, 0, gain };
    LeaveCriticalSection(&snd.lock);
    if (snd.wake_event) SetEvent(snd.wake_event);
}

static void mix_block(int16_t *out) {
    float mix[BLOCK_SAMPLES];
    memset(mix, 0, sizeof(mix));

    EnterCriticalSection(&snd.lock);
    for (int v = 0; v < MAX_VOICES; ++v) {
        ActiveVoice *av = &snd.voices[v];
        if (!av->clip) continue;
        int avail = av->clip->length - av->pos;
        int take = avail < BLOCK_SAMPLES ? avail : BLOCK_SAMPLES;
        const int16_t *src = av->clip->samples + av->pos;
        float g = av->gain;
        for (int i = 0; i < take; ++i) {
            mix[i] += (float)src[i] * g;
        }
        av->pos += take;
        if (av->pos >= av->clip->length) av->clip = NULL;
    }
    LeaveCriticalSection(&snd.lock);

    for (int i = 0; i < BLOCK_SAMPLES; ++i) {
        float s = mix[i];
        if (s > 28000.0f) s = 28000.0f + (s - 28000.0f) * 0.25f;
        if (s < -28000.0f) s = -28000.0f + (s + 28000.0f) * 0.25f;
        if (s > 32767.0f) s = 32767.0f;
        if (s < -32768.0f) s = -32768.0f;
        out[i] = (int16_t)s;
    }
}

static void CALLBACK wave_cb(HWAVEOUT hwo, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2) {
    (void)hwo; (void)inst; (void)p1; (void)p2;
    if (msg == WOM_DONE && snd.wake_event) {
        SetEvent(snd.wake_event);
    }
}

static void close_wave_device(void) {
    if (!snd.wave_out) return;
    waveOutReset(snd.wave_out);
    for (int i = 0; i < NUM_BLOCKS; ++i) {
        waveOutUnprepareHeader(snd.wave_out, &snd.headers[i], sizeof(WAVEHDR));
    }
    waveOutClose(snd.wave_out);
    snd.wave_out = NULL;
}

static DWORD WINAPI audio_thread_proc(LPVOID param) {
    (void)param;
    WAVEFORMATEX wfx = {0};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = SAMPLE_RATE;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = 2;
    wfx.nAvgBytesPerSec = SAMPLE_RATE * 2;

    int next_write = 0;

    while (!snd.stopping) {
        if (!snd.wave_out) {
            if (!InterlockedCompareExchange(&snd.enabled, 0, 0)) {
                WaitForSingleObject(snd.wake_event, INFINITE);
                continue;
            }
            if (waveOutOpen(&snd.wave_out, WAVE_MAPPER, &wfx, (DWORD_PTR)wave_cb, 0, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
                snd.wave_out = NULL;
                WaitForSingleObject(snd.wake_event, 1500);
                continue;
            }
            next_write = 0;
            for (int i = 0; i < NUM_BLOCKS; ++i) {
                memset(&snd.headers[i], 0, sizeof(WAVEHDR));
                snd.headers[i].lpData = (LPSTR)snd.buffers[i];
                snd.headers[i].dwBufferLength = sizeof(snd.buffers[i]);
                waveOutPrepareHeader(snd.wave_out, &snd.headers[i], sizeof(WAVEHDR));
                mix_block(snd.buffers[i]);
                waveOutWrite(snd.wave_out, &snd.headers[i], sizeof(WAVEHDR));
            }
            continue;
        }

        if (!InterlockedCompareExchange(&snd.enabled, 0, 0)) {
            EnterCriticalSection(&snd.lock);
            memset(snd.voices, 0, sizeof(snd.voices));
            LeaveCriticalSection(&snd.lock);
            close_wave_device();
            continue;
        }

        while ((snd.headers[next_write].dwFlags & WHDR_DONE) != 0) {
            mix_block(snd.buffers[next_write]);
            waveOutWrite(snd.wave_out, &snd.headers[next_write], sizeof(WAVEHDR));
            next_write = (next_write + 1) % NUM_BLOCKS;
        }

        WaitForSingleObject(snd.wake_event, INFINITE);
    }

    close_wave_device();
    return 0;
}

void miso_sound_init(void) {
    if (snd.initialized) return;
    InitializeCriticalSection(&snd.lock);
    snd.rng = (uint32_t)GetTickCount64() ^ 0x5A17D21Fu;
    /* Keyboard downstrokes match the crisp mouse-click character, slightly louder and fuller. */
    for (int i = 0; i < 6; ++i) {
        make_key_clip(&snd.down_alpha[i], 18, 250.0f + (float)i * 10.0f, 880.0f + (float)i * 38.0f,
                      0.34f, 0.24f, 215.0f, 1750.0f, 0.08f);
    }
    for (int i = 0; i < 3; ++i) {
        make_key_clip(&snd.down_wide[i], 21, 210.0f + (float)i * 8.0f, 790.0f + (float)i * 32.0f,
                      0.33f, 0.25f, 195.0f, 1650.0f, 0.08f);
        make_key_clip(&snd.up_key[i], 14, 290.0f + (float)i * 14.0f, 980.0f + (float)i * 45.0f,
                      0.24f, 0.14f, 260.0f, 2000.0f, 0.05f);
    }
    for (int i = 0; i < 2; ++i) {
        make_key_clip(&snd.mouse_click[i], 18, 255.0f + (float)i * 28.0f, 890.0f + (float)i * 90.0f,
                      0.30f, 0.22f, 210.0f, 1750.0f, 0.08f);
    }
    apply_custom_wav_overrides();
    snd.wake_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    snd.stopping = 0;
    snd.initialized = 1;
    snd.thread = CreateThread(NULL, 131072, audio_thread_proc, NULL, 0x00010000, NULL);
    if (snd.thread) SetThreadPriority(snd.thread, THREAD_PRIORITY_ABOVE_NORMAL);
}

void miso_sound_shutdown(void) {
    if (!snd.initialized) return;
    snd.stopping = 1;
    if (snd.wake_event) SetEvent(snd.wake_event);
    if (snd.thread) {
        WaitForSingleObject(snd.thread, 1500);
        CloseHandle(snd.thread);
        snd.thread = NULL;
    }
    if (snd.wake_event) {
        CloseHandle(snd.wake_event);
        snd.wake_event = NULL;
    }
    for (int i = 0; i < 6; ++i) free(snd.down_alpha[i].samples);
    for (int i = 0; i < 3; ++i) {
        free(snd.down_wide[i].samples);
        free(snd.up_key[i].samples);
    }
    for (int i = 0; i < 2; ++i) free(snd.mouse_click[i].samples);
    DeleteCriticalSection(&snd.lock);
    memset(&snd, 0, sizeof(snd));
}

void miso_sound_set_enabled(int enabled) {
    InterlockedExchange(&snd.enabled, enabled ? 1 : 0);
    if (snd.wake_event) SetEvent(snd.wake_event);
}

void miso_sound_key(int key_idx, int down, int wide) {
    if (!InterlockedCompareExchange(&snd.enabled, 0, 0) || !snd.initialized) return;
    if (down) {
        if (wide) {
            int i = (int)(next_rand() % 3u);
            enqueue_clip(&snd.down_wide[i], 1.00f);
        } else {
            int i = (int)(((unsigned)key_idx + (next_rand() % 3u)) % 6u);
            enqueue_clip(&snd.down_alpha[i], 0.92f);
        }
    } else {
        int i = (int)(next_rand() % 3u);
        enqueue_clip(&snd.up_key[i], 0.28f);
    }
}

void miso_sound_mouse(int down) {
    if (!InterlockedCompareExchange(&snd.enabled, 0, 0) || !snd.initialized) return;
    enqueue_clip(&snd.mouse_click[down ? 0 : 1], down ? 0.50f : 0.26f);
}
