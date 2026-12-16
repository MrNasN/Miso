#include "miso.h"
#include <math.h>
#include <string.h>
#include <wchar.h>

#define KEY_UNIT 0.18f
#define KEY_Z0   0.92f
#define BOARD_X  0.2825f
#define TAP_UP_MS   30
#define TAP_DOWN_MS 46
#define TAP_TOTAL_MS (TAP_UP_MS + TAP_DOWN_MS)

static const wchar_t *const COAT_NAMES[COAT_COUNT] = {
    L"Tuxedo",
    L"Black (Green eyes)",
    L"Black (Blue eyes)",
    L"Black (Gold eyes)",
    L"Orange tabby",
    L"Brown tabby",
    L"Calico",
    L"White",
    L"Blue-gray",
    L"Gray & white",
    L"Orange & white",
    L"Tortoiseshell",
    L"Cream",
    L"Silver",
    L"Siamese",
    L"Tuxedo (White chest)",
    L"Ginger & white tabby",
    L"Brown & white tabby",
    L"Chocolate",
    L"Cinnamon",
    L"Lilac",
    L"Russian blue",
    L"Seal bicolor Ragdoll",
    L"Spotted Bengal",
    L"Pink (Sakura)",
    L"Pink & white"
};

static const wchar_t *const EYE_NAMES[EYE_COUNT] = {
    L"Coat default",
    L"Amber / Gold",
    L"Copper / Orange",
    L"Emerald green",
    L"Olive green",
    L"Forest green",
    L"Sky blue",
    L"Sapphire blue",
    L"Aqua / Mint",
    L"Violet",
    L"Ruby / Rose",
    L"Sakura pink",
    L"Odd-eyed (Blue & Gold)",
    L"Odd-eyed (Green & Blue)"
};

static const wchar_t *const GLASSES_STYLE_NAMES[GLASSES_STYLE_COUNT] = {
    L"None (No glasses)",
    L"Classic full-rim",
    L"Top half-rim",
    L"Under-rim (Bottom)",
    L"Rimless (Clear)",
    L"Round wire",
    L"Sunglasses",
    L"Browline (Clubmaster)"
};

static const wchar_t *const GLASSES_COLOR_NAMES[GCOL_COUNT] = {
    L"Matte black",
    L"Gunmetal gray",
    L"Silver",
    L"Gold",
    L"Rose gold",
    L"Tortoiseshell",
    L"Espresso brown",
    L"Navy blue",
    L"Sky blue",
    L"Sakura pink",
    L"Crimson red",
    L"Mint teal",
    L"Pearl white"
};

static const wchar_t *const HAT_NAMES[HAT_COUNT] = {
    L"None (No hat)",
    L"Santa hat",
    L"Elf hat",
    L"Reindeer antlers",
    L"Frosty winter beanie"
};

static const wchar_t *const SCARF_NAMES[SCARF_COUNT] = {
    L"None (No scarf)",
    L"Santa (Red & white)",
    L"Elf (Green & red)",
    L"Reindeer (Green, red & white)",
    L"Frosty (Ice blue & white)"
};

/* 60% ANSI layout matching the cat's perspective (col 0 is +X screen-right). */
static const MisoKeyDef KEY_DEFS[MISO_KEY_COUNT] = {
    /* Row 0 (indices 0..13) */
    { (7.5f -  0.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_ACCENT, HAND_R, 0x29, 0, 1, L"`" },
    { (7.5f -  1.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_R, 0x02, 0, 1, L"1" },
    { (7.5f -  2.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_R, 0x03, 0, 1, L"2" },
    { (7.5f -  3.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_R, 0x04, 0, 1, L"3" },
    { (7.5f -  4.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_R, 0x05, 0, 1, L"4" },
    { (7.5f -  5.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_R, 0x06, 0, 1, L"5" },
    { (7.5f -  6.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x07, 0, 1, L"6" },
    { (7.5f -  7.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x08, 0, 1, L"7" },
    { (7.5f -  8.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x09, 0, 1, L"8" },
    { (7.5f -  9.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x0a, 0, 1, L"9" },
    { (7.5f - 10.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x0b, 0, 1, L"0" },
    { (7.5f - 11.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x0c, 0, 1, L"-" },
    { (7.5f - 12.5f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 1.0f, KEY_PLAIN,  HAND_L, 0x0d, 0, 1, L"=" },
    { (7.5f - 14.0f) * KEY_UNIT, KEY_Z0 + 4.5f * KEY_UNIT, 2.0f, KEY_MOD,    HAND_L, 0x0e, 0, 0, L"\x232b" },

    /* Row 1 (indices 14..27) */
    { (7.5f -  0.75f) * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.5f, KEY_MOD,   HAND_R, 0x0f, 0, 0, L"\x21e5" },
    { (7.5f -  2.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_R, 0x10, 0, 1, L"Q" },
    { (7.5f -  3.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_R, 0x11, 0, 1, L"W" },
    { (7.5f -  4.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_R, 0x12, 0, 1, L"E" },
    { (7.5f -  5.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_R, 0x13, 0, 1, L"R" },
    { (7.5f -  6.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_R, 0x14, 0, 1, L"T" },
    { (7.5f -  7.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x15, 0, 1, L"Y" },
    { (7.5f -  8.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x16, 0, 1, L"U" },
    { (7.5f -  9.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x17, 0, 1, L"I" },
    { (7.5f - 10.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x18, 0, 1, L"O" },
    { (7.5f - 11.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x19, 0, 1, L"P" },
    { (7.5f - 12.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x1a, 0, 1, L"[" },
    { (7.5f - 13.0f)  * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.0f, KEY_PLAIN, HAND_L, 0x1b, 0, 1, L"]" },
    { (7.5f - 14.25f) * KEY_UNIT, KEY_Z0 + 3.5f * KEY_UNIT, 1.5f, KEY_MOD,   HAND_L, 0x2b, 0, 1, L"\\" },

    /* Row 2 (indices 28..40) */
    { (7.5f -  0.875f) * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.75f, KEY_MOD,   HAND_R, 0x3a, 0, 0, L"\x21ea" },
    { (7.5f -  2.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x1e, 0, 1, L"A" },
    { (7.5f -  3.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x1f, 0, 1, L"S" },
    { (7.5f -  4.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x20, 0, 1, L"D" },
    { (7.5f -  5.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x21, 0, 1, L"F" },
    { (7.5f -  6.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x22, 0, 1, L"G" },
    { (7.5f -  7.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x23, 0, 1, L"H" },
    { (7.5f -  8.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x24, 0, 1, L"J" },
    { (7.5f -  9.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x25, 0, 1, L"K" },
    { (7.5f - 10.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x26, 0, 1, L"L" },
    { (7.5f - 11.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x27, 0, 1, L";" },
    { (7.5f - 12.25f)  * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x28, 0, 1, L"'" },
    { (7.5f - 13.875f) * KEY_UNIT, KEY_Z0 + 2.5f * KEY_UNIT, 2.25f, KEY_ACCENT,HAND_L, 0x1c, 0, 0, L"\x23ce" },

    /* Row 3 (indices 41..52) */
    { (7.5f -  1.125f) * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 2.25f, KEY_MOD,   HAND_R, 0x2a, 0, 0, L"\x21e7" },
    { (7.5f -  2.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x2c, 0, 1, L"Z" },
    { (7.5f -  3.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x2d, 0, 1, L"X" },
    { (7.5f -  4.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x2e, 0, 1, L"C" },
    { (7.5f -  5.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x2f, 0, 1, L"V" },
    { (7.5f -  6.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_R, 0x30, 0, 1, L"B" },
    { (7.5f -  7.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x31, 0, 1, L"N" },
    { (7.5f -  8.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x32, 0, 1, L"M" },
    { (7.5f -  9.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x33, 0, 1, L"," },
    { (7.5f - 10.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x34, 0, 1, L"." },
    { (7.5f - 11.75f)  * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 1.0f,  KEY_PLAIN, HAND_L, 0x35, 0, 1, L"/" },
    { (7.5f - 13.625f) * KEY_UNIT, KEY_Z0 + 1.5f * KEY_UNIT, 2.75f, KEY_MOD,   HAND_L, 0x36, 0, 0, L"\x21e7" },

    /* Row 4 (indices 53..59) */
    { (7.5f -  0.625f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_R, 0x1d, 0, 0, L"ctrl" },
    { (7.5f -  1.875f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_R, 0x5b, 1, 0, L"win" },
    { (7.5f -  3.125f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_R, 0x38, 0, 0, L"alt" },
    { (7.5f -  7.500f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 7.50f, KEY_PLAIN, HAND_L, 0x39, 0, 0, L"space" },
    { (7.5f - 11.875f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_L, 0x38, 1, 0, L"alt" },
    { (7.5f - 13.125f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_L, 0x5c, 1, 0, L"win" },
    { (7.5f - 14.375f) * KEY_UNIT, KEY_Z0 + 0.5f * KEY_UNIT, 1.25f, KEY_MOD,   HAND_L, 0x1d, 1, 0, L"ctrl" }
};

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static float smoothstepf(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static uint64_t elapsed_ms(uint64_t now, uint64_t since) {
    return (since && now > since) ? (now - since) : 0;
}

static float randf(MisoState *s, float lo, float hi) {
    s->rng = s->rng * 1664525u + 1013904223u;
    float u = (float)((s->rng >> 8) & 0xFFFFFFu) / (float)0x1000000u;
    return lo + u * (hi - lo);
}

const MisoKeyDef *miso_key_defs(void) {
    return KEY_DEFS;
}

const wchar_t *miso_coat_name(int coat) {
    if (coat < 0 || coat >= COAT_COUNT) return COAT_NAMES[0];
    return COAT_NAMES[coat];
}

const wchar_t *miso_eye_name(int eye_color) {
    if (eye_color < 0 || eye_color >= EYE_COUNT) return EYE_NAMES[0];
    return EYE_NAMES[eye_color];
}

const wchar_t *miso_glasses_style_name(int style) {
    if (style < 0 || style >= GLASSES_STYLE_COUNT) return GLASSES_STYLE_NAMES[0];
    return GLASSES_STYLE_NAMES[style];
}

const wchar_t *miso_glasses_color_name(int color) {
    if (color < 0 || color >= GCOL_COUNT) return GLASSES_COLOR_NAMES[0];
    return GLASSES_COLOR_NAMES[color];
}

const wchar_t *miso_hat_name(int style) {
    if (style < 0 || style >= HAT_COUNT) return HAT_NAMES[0];
    return HAT_NAMES[style];
}

const wchar_t *miso_scarf_name(int style) {
    if (style < 0 || style >= SCARF_COUNT) return SCARF_NAMES[0];
    return SCARF_NAMES[style];
}

void miso_default_options(MisoOptions *opts) {
    memset(opts, 0, sizeof(*opts));
    opts->coat = COAT_TUXEDO;
    opts->eye_color = EYE_DEFAULT;
    opts->glasses_style = GLASSES_NONE;
    opts->glasses_color = GCOL_BLACK;
    opts->hat_style = HAT_NONE;
    opts->scarf_style = SCARF_NONE;
    opts->reindeer_nose = 0;
    opts->show_keyboard = 1;
    opts->show_mouse = 1;
    opts->left_mouse = 1;
    opts->show_chips = 1;
    opts->show_cap_letters = 0;
    opts->follow_cursor = 1;
    opts->sound_enabled = 1;
    opts->auto_password = 1;
    opts->manual_privacy = 0;
    opts->privacy_style = PRIVACY_GLASSES;
    opts->show_name = 1;
    opts->show_sayings = 1;
    wcscpy(opts->cat_name, L"Miso");
    opts->sleep_ms = 20000;
}

static const wchar_t *const SPEECH_IDLE[] = {
    L"Hello!! (=^\x2022\x03c9\x2022^=)",
    L"Meow~ (=^\x2022\x03c9\x2022^=)",
    L"You got this! (=^\x03c9^=)",
    L"Keep going! (^._.^)/",
    L"Stay hydrated~ \x2661",
    L"Snack time? (^.\x03c9.^)",
    L"Hehe~ :3 (=^-\x03c9-^=)",
    L"Take a break! (^ \x03c9 ^)",
    L"Focus mode (=^\x2022_\x2022^=)",
    L"Ooh? (=^\x25e6\x03c9\x25e6^=)"
};

static const wchar_t *const SPEECH_PET[] = {
    L"Purr~ \x2661 (=^-\x03c9-^=)",
    L"More pets pls! \x2665 (^._.^)",
    L"Hehe~ \x2665 (=^\x2022\x03c9\x2022^=)"
};

static const wchar_t *const SPEECH_WAKE[] = {
    L"Good morning! (=\x2010\x03c9\x2010=)",
    L"*stretch* Ready! (=^-\x03c9-^=)"
};

static void trigger_speech_pool(MisoState *s, uint64_t now, const wchar_t *const *pool, int count, uint64_t duration_ms) {
    if (count <= 0) return;
    int idx = (int)randf(s, 0.0f, (float)count - 0.01f);
    if (count > 1 && wcscmp(pool[idx], s->speech) == 0) {
        idx = (idx + 1) % count;
    }
    miso_say(s, now, pool[idx], duration_ms);
}

void miso_say(MisoState *state, uint64_t now, const wchar_t *text, uint64_t duration_ms) {
    if (!text || !text[0] || duration_ms == 0) {
        state->speech[0] = 0;
        state->speech_until_ms = 0;
        return;
    }
    wcsncpy(state->speech, text, MISO_SPEECH_MAX - 1);
    state->speech[MISO_SPEECH_MAX - 1] = 0;
    state->speech_at_ms = now;
    state->speech_until_ms = now + duration_ms;
    state->next_speech_ms = now + (uint64_t)randf(state, 28000.0f, 52000.0f);
    if (state->ear_tw_until < now + 340) state->ear_tw_until = now + 340;
    if (!state->bounce_at_ms || elapsed_ms(now, state->bounce_at_ms) > 500) {
        state->bounce_at_ms = now;
    }
}

void miso_say_random(MisoState *state, uint64_t now, int greet_first) {
    int count = (int)(sizeof(SPEECH_IDLE) / sizeof(SPEECH_IDLE[0]));
    if (greet_first || state->speech_idx == 0) {
        state->speech_idx = 1;
        miso_say(state, now, SPEECH_IDLE[0], 4000);
        return;
    }
    trigger_speech_pool(state, now, SPEECH_IDLE, count, 3800);
}

int miso_privacy_active(const MisoState *state) {
    return (state->opts.auto_password && state->password_detected) || state->opts.manual_privacy;
}

void miso_reset_key_labels(MisoState *state) {
    for (int i = 0; i < MISO_KEY_COUNT; ++i) {
        wcsncpy(state->key_labels[i], KEY_DEFS[i].label, 11);
        state->key_labels[i][11] = 0;
    }
}

void miso_set_key_label(MisoState *state, int idx, const wchar_t *label) {
    if (idx < 0 || idx >= MISO_KEY_COUNT) return;
    if (label && label[0]) {
        wcsncpy(state->key_labels[idx], label, 11);
        state->key_labels[idx][11] = 0;
    } else {
        wcsncpy(state->key_labels[idx], KEY_DEFS[idx].label, 11);
        state->key_labels[idx][11] = 0;
    }
}

void miso_set_password_detected(MisoState *state, int detected, uint64_t now) {
    int prev = miso_privacy_active(state);
    state->password_detected = detected ? 1 : 0;
    int next = miso_privacy_active(state);
    if (!prev && next) {
        for (int i = 0; i < MISO_MAX_CHIPS; ++i) state->chips[i].active = 0;
        for (int i = 0; i < MISO_KEY_COUNT; ++i) {
            state->keys[i].down = 0;
            state->keys[i].glow = 0.0f;
        }
        state->paws[0].pending_key = -1;
        state->paws[1].pending_key = -1;
        (void)now;
    }
}

static float board_x(const MisoState *s) {
    return s->opts.left_mouse ? BOARD_X : -BOARD_X;
}

static void rest_pos(int hand, float out[3]) {
    out[0] = (hand == HAND_L ? -1.0f : 1.0f) * 0.23f;
    out[1] = 0.11f;
    out[2] = 0.76f;
}

static void up_pos(int hand, float fwd, float out[3]) {
    out[0] = (hand == HAND_L ? -1.0f : 1.0f) * 0.46f;
    out[1] = 1.1f * 0.98f;
    out[2] = 0.9f + fwd * 0.6f;
}

static void wake_if_asleep(MisoState *s, uint64_t now) {
    int was_asleep = (s->sleep_at_ms && now > s->sleep_at_ms);
    if (was_asleep) {
        s->sleep_at_ms = 0;
        s->blink_until_ms = now + 320;
        s->blink_at_ms = now + 620;
        s->woke_at_ms = now;
        s->bounce_at_ms = now + 150;
        s->ear_tw_until = now + 380;
        if (s->opts.show_sayings && !miso_privacy_active(s)) {
            trigger_speech_pool(s, now, SPEECH_WAKE, (int)(sizeof(SPEECH_WAKE) / sizeof(SPEECH_WAKE[0])), 3200);
        }
    } else if (s->sleep_at_ms) {
        s->sleep_at_ms = 0;
    }
    s->last_input_ms = now;
}

static void spawn_chip(MisoState *s, int key_idx, const wchar_t *label, float wx, float wz, uint64_t now) {
    if (miso_privacy_active(s) || !s->opts.show_chips || !label || !label[0]) return;
    int slot = -1;
    uint64_t oldest = UINT64_MAX;
    int oldest_idx = 0;
    for (int i = 0; i < MISO_MAX_CHIPS; ++i) {
        if (!s->chips[i].active) {
            slot = i;
            break;
        }
        if (s->chips[i].born_ms < oldest) {
            oldest = s->chips[i].born_ms;
            oldest_idx = i;
        }
    }
    if (slot < 0) slot = oldest_idx;
    MisoChip *c = &s->chips[slot];
    c->active = 1;
    c->key_idx = key_idx;
    c->born_ms = now;
    c->gone_ms = 0;
    c->world_x = wx;
    c->world_z = wz;
    wcsncpy(c->label, label, 11);
    c->label[11] = 0;
}

static void land_paw(MisoState *s, MisoPawState *paw, int hand, uint64_t now) {
    paw->landed = 1;
    paw->landed_at = now;
    s->thump = 1.0f;
    s->thump_side = (hand == HAND_L) ? -1.0f : 1.0f;
    s->jolt_at_ms = now;
    int idx = paw->pending_key;
    paw->pending_key = -1;
    if (miso_privacy_active(s) || idx < 0 || idx >= MISO_KEY_COUNT) return;
    s->keys[idx].glow = 1.0f;
    int still_down = 0;
    for (int i = 0; i < s->held_count; ++i) {
        if (s->held[i].key_idx == idx) {
            still_down = 1;
            break;
        }
    }
    s->keys[idx].down = still_down;
    spawn_chip(s, idx, paw->pending_label, paw->pending_x, paw->pending_z, now);
    if (!still_down) {
        for (int i = MISO_MAX_CHIPS - 1; i >= 0; --i) {
            if (s->chips[i].active && s->chips[i].key_idx == idx && s->chips[i].gone_ms == 0) {
                s->chips[i].gone_ms = now + 160;
                break;
            }
        }
    }
}

static void start_tap(MisoState *s, int hand, float tx, float tz, int key_idx, const wchar_t *label, uint64_t now) {
    MisoPawState *paw = &s->paws[hand];
    if (!paw->landed) land_paw(s, paw, hand, now);
    if (paw->mode == PAW_UP) up_pos(hand, s->fwd, paw->pos);
    memcpy(paw->from, paw->pos, sizeof(paw->from));
    paw->to[0] = tx;
    paw->to[1] = 0.29f;
    paw->to[2] = tz;
    paw->tap_at = (paw->mode == PAW_UP && now >= TAP_UP_MS) ? now - TAP_UP_MS : now;
    paw->landed = 0;
    paw->pending_key = key_idx;
    paw->pending_x = tx;
    paw->pending_z = tz;
    if (label) {
        wcsncpy(paw->pending_label, label, 11);
        paw->pending_label[11] = 0;
    } else {
        paw->pending_label[0] = 0;
    }
    paw->mode = PAW_KEY;
    s->last_key_ms = now;
    s->last_key_x = tx;
    s->last_key_z = tz;
    if (s->rate < 12.0f) s->rate += 1.0f;
    if (s->rate > 12.0f) s->rate = 12.0f;
    s->last_side = hand;
}

static int is_modifier_key(int idx) {
    return idx == 41 || idx == 52 || (idx >= 53 && idx <= 55) || (idx >= 57 && idx <= 59);
}

static int map_windows_key(unsigned scan, int extended, unsigned vkey, wchar_t *custom_label) {
    custom_label[0] = 0;
    if (extended) {
        switch (scan) {
            case 0x1c: return 40; /* Numpad Enter */
            case 0x1d: return 59; /* Right Ctrl */
            case 0x38: return 57; /* Right Alt */
            case 0x5b: return 54; /* Left Win */
            case 0x5c: return 58; /* Right Win */
            case 0x37: wcscpy(custom_label, L"prt"); return 13; /* PrintScreen */
            case 0x53: wcscpy(custom_label, L"del"); return 13;
            case 0x48: wcscpy(custom_label, L"\x2191"); return 51;
            case 0x50: wcscpy(custom_label, L"\x2193"); return 51;
            case 0x4b: wcscpy(custom_label, L"\x2190"); return 50;
            case 0x4d: wcscpy(custom_label, L"\x2192"); return 52;
            case 0x47: wcscpy(custom_label, L"home"); return 13;
            case 0x4f: wcscpy(custom_label, L"end"); return 13;
            case 0x49: wcscpy(custom_label, L"pgup"); return 13;
            case 0x51: wcscpy(custom_label, L"pgdn"); return 13;
            case 0x52: wcscpy(custom_label, L"ins"); return 13;
            case 0x35: wcscpy(custom_label, L"/"); return 51;
            default: return 40;
        }
    }
    switch (scan) {
        case 0x01: wcscpy(custom_label, L"esc"); return 0;
        case 0x29: return 0;  /* ` */
        case 0x0e: return 13; /* Backspace */
        case 0x0f: return 14; /* Tab */
        case 0x2b: return 27; /* Backslash */
        case 0x3a: return 28; /* CapsLock */
        case 0x1c: return 40; /* Enter */
        case 0x2a: return 41; /* Left Shift */
        case 0x36: return 52; /* Right Shift */
        case 0x1d: return 53; /* Left Ctrl */
        case 0x38: return 55; /* Left Alt */
        case 0x39: return 56; /* Space */
        case 0x56: return 42; /* ISO extra key */
        default: break;
    }
    if (scan >= 0x02 && scan <= 0x0d) return (int)scan - 1;
    if (scan >= 0x10 && scan <= 0x1b) return 15 + (int)scan - 0x10;
    if (scan >= 0x1e && scan <= 0x28) return 29 + (int)scan - 0x1e;
    if (scan >= 0x2c && scan <= 0x35) return 42 + (int)scan - 0x2c;
    if (scan >= 0x3b && scan <= 0x44) {
        int fn = (int)scan - 0x3b + 1;
        swprintf(custom_label, 12, L"F%d", fn);
        return fn;
    }
    if (scan == 0x57) { wcscpy(custom_label, L"F11"); return 11; }
    if (scan == 0x58) { wcscpy(custom_label, L"F12"); return 12; }
    if (scan >= 0x47 && scan <= 0x53) {
        (void)vkey;
        return 40;
    }
    return 0;
}

static void release_key_slot(MisoState *s, int slot, uint64_t now) {
    int idx = s->held[slot].key_idx;
    int hand = s->held[slot].hand;
    s->held[slot] = s->held[--s->held_count];

    int still_down = 0;
    int hand_still_held = 0;
    for (int i = 0; i < s->held_count; ++i) {
        if (s->held[i].key_idx == idx) still_down = 1;
        if (s->held[i].hand == hand) hand_still_held = 1;
    }
    if (!still_down && idx >= 0 && idx < MISO_KEY_COUNT) {
        s->keys[idx].down = 0;
    }
    if (!hand_still_held) {
        s->paws[hand].held = 0;
    }
    for (int i = 0; i < MISO_MAX_CHIPS; ++i) {
        if (s->chips[i].active && s->chips[i].key_idx == idx && s->chips[i].gone_ms == 0) {
            s->chips[i].gone_ms = now;
        }
    }
}

static unsigned resolve_async_vk(unsigned scan, int extended, unsigned vkey) {
    if (!extended) {
        switch (scan) {
            case 0x2a: return 0xA0u; /* VK_LSHIFT */
            case 0x36: return 0xA1u; /* VK_RSHIFT */
            case 0x1d: return 0xA2u; /* VK_LCONTROL */
            case 0x38: return 0xA4u; /* VK_LMENU */
            default: break;
        }
    } else {
        switch (scan) {
            case 0x1d: return 0xA3u; /* VK_RCONTROL */
            case 0x38: return 0xA5u; /* VK_RMENU */
            case 0x5b: return 0x5Bu; /* VK_LWIN */
            case 0x5c: return 0x5Cu; /* VK_RWIN */
            default: break;
        }
    }
    return vkey & 0xFFFFu;
}

void miso_reset(MisoState *state, uint64_t now) {
    MisoOptions opts = state->opts;
    if (opts.coat < 0 || opts.coat >= COAT_COUNT || opts.cat_name[0] == 0) miso_default_options(&opts);
    memset(state, 0, sizeof(*state));
    state->opts = opts;
    state->rng = (uint32_t)(now ^ 0x9E3779B9u) | 1u;
    state->started_at = now;
    state->last_tick = now;
    state->last_input_ms = now;
    state->last_key_ms = (now > 100000) ? now - 100000 : 0;
    state->last_mouse_ms = state->last_key_ms;
    state->last_wheel_ms = state->last_key_ms;
    state->wheel_at_ms = state->last_key_ms;
    state->jolt_at_ms = state->last_key_ms;
    state->bounce_at_ms = state->last_key_ms;
    state->blink_at_ms = now + 2500;
    state->next_act_ms = now + 4500;
    state->next_speech_ms = now + 26000;
    state->lid_dir = 1.0f;
    state->pupil = 1.0f;
    state->tail_amp = 0.36f;
    state->wheel_dir = 1;
    miso_reset_key_labels(state);
    for (int h = 0; h < 2; ++h) {
        rest_pos(h, state->paws[h].pos);
        rest_pos(h, state->paws[h].to);
        state->paws[h].landed = 1;
        state->paws[h].pending_key = -1;
        state->paws[h].mode = PAW_REST;
    }
}

void miso_key(MisoState *state, uint64_t now, unsigned scan, int extended, int down, unsigned vkey, const wchar_t *typed_label) {
    if ((scan == 0 && vkey == 0) || scan == 0xff || vkey == 0xff || (extended && scan == 0x2a)) return;
    unsigned id = (scan & 0x7fu) | (extended ? 0x100u : 0u) | (scan == 0 ? ((vkey & 0xffu) << 16) : 0u);
    unsigned async_vk = resolve_async_vk(scan, extended, vkey);

    if (!down) {
        int slot = -1;
        for (int i = 0; i < state->held_count; ++i) {
            if (state->held[i].id == id) {
                slot = i;
                break;
            }
        }
        if (slot < 0 && async_vk != 0) {
            for (int i = 0; i < state->held_count; ++i) {
                if (state->held[i].async_vk == async_vk) {
                    slot = i;
                    break;
                }
            }
        }
        if (slot >= 0) {
            int idx = state->held[slot].key_idx;
            int wide = (idx == 56 || idx == 40 || idx == 13 || idx == 41 || idx == 52);
            miso_sound_key(idx, 0, wide);
            release_key_slot(state, slot, now);
        }
        return;
    }

    for (int i = 0; i < state->held_count; ++i) {
        if (state->held[i].id == id) return;
    }

    wake_if_asleep(state, now);
    wchar_t custom_label[12];
    int idx = map_windows_key(scan, extended, vkey, custom_label);
    const MisoKeyDef *kd = &KEY_DEFS[idx];
    int wide = (idx == 56 || idx == 40 || idx == 13 || idx == 41 || idx == 52);
    miso_sound_key(idx, 1, wide);

    int mouse_hand = state->opts.left_mouse ? HAND_L : HAND_R;
    int hand = kd->hand;
    if (idx == 56 && elapsed_ms(now, state->last_mouse_ms) < 1600) {
        hand = (mouse_hand == HAND_L) ? HAND_R : HAND_L;
    }

    int priv = miso_privacy_active(state);
    float kx = board_x(state) + kd->ox;
    float kz = kd->z;
    if (idx == 56) kx += (hand == HAND_L ? -1.0f : 1.0f) * 0.30f;

    if (priv) {
        /* Mask exact key target and key chip during password entry. */
        kx = board_x(state) + (hand == HAND_L ? -0.35f : 0.35f);
        kz = KEY_Z0 + 2.5f * KEY_UNIT;
    }

    int mod_active = 0;
    for (int i = 0; i < state->held_count; ++i) {
        if (is_modifier_key(state->held[i].key_idx)) mod_active = 1;
    }
    if (state->held_count < MISO_MAX_HELD) {
        state->held[state->held_count++] = (MisoHeldKey){
            id, priv ? -1 : idx, hand, now, mod_active && !is_modifier_key(idx), async_vk
        };
    }

    const wchar_t *label = NULL;
    if (!priv) {
        if (custom_label[0]) label = custom_label;
        else if (typed_label && typed_label[0]) label = typed_label;
        else if (state->key_labels[idx][0]) label = state->key_labels[idx];
        else label = kd->label;
    }
    start_tap(state, hand, kx, kz, priv ? -1 : idx, label, now);
    state->paws[hand].held = 1;
}

void miso_sync_held_keys(MisoState *state, uint64_t now, int (*is_vk_down)(unsigned vk), int force_check) {
    if (!is_vk_down || state->held_count <= 0) return;
    for (int i = state->held_count - 1; i >= 0; --i) {
        unsigned vk = state->held[i].async_vk;
        if (!vk) continue;
        int idx = state->held[i].key_idx;
        uint64_t grace = force_check ? 30 : ((idx == 54 || idx == 58) ? 120 : 160);
        if (elapsed_ms(now, state->held[i].at) >= grace && !is_vk_down(vk)) {
            release_key_slot(state, i, now);
        }
    }
}

void miso_mouse(MisoState *state, uint64_t now, int dx, int dy, int down_mask, int up_mask, int wheel_delta) {
    wake_if_asleep(state, now);
    if (dx || dy) {
        state->last_mouse_ms = now;
        state->wig_x = clampf(state->wig_x + (float)dx * 0.0025f, -0.16f, 0.16f);
        state->wig_z = clampf(state->wig_z + (float)dy * 0.0025f, -0.12f, 0.12f);
    }
    if (down_mask) {
        state->last_mouse_ms = now;
        state->btn_mask |= down_mask;
        state->mouse_down = 1;
        miso_sound_mouse(1);
    }
    if (up_mask) {
        state->last_mouse_ms = now;
        state->btn_mask &= ~up_mask;
        state->mouse_down = (state->btn_mask != 0);
        miso_sound_mouse(0);
    }
    if (wheel_delta) {
        int dir = wheel_delta > 0 ? -1 : 1;
        state->last_mouse_ms = now;
        state->last_wheel_ms = now;
        if (elapsed_ms(now, state->wheel_at_ms) > 170 || dir != state->wheel_dir) {
            state->wheel_at_ms = now;
            state->wheel_dir = dir;
        }
    }
}

void miso_pointer(MisoState *state, uint64_t now, int has_pointer, float nx, float ny) {
    state->has_pointer = has_pointer;
    if (has_pointer) {
        state->pointer_x = clampf(nx, -20.0f, 20.0f);
        state->pointer_y = clampf(ny, -20.0f, 20.0f);
        state->last_cursor_ms = now;
    }
}

void miso_pet_start(MisoState *state, uint64_t now, int side) {
    wake_if_asleep(state, now);
    state->petting = 1;
    state->pet_side = side ? side : -1;
    state->happy_until_ms = now + 600000;
}

void miso_pet_end(MisoState *state, uint64_t now) {
    if (state->petting) {
        state->petting = 0;
        state->happy_until_ms = now + 900;
    }
}

void miso_pet_pulse(MisoState *state, uint64_t now, int side, uint64_t duration_ms) {
    int was_happy = state->petting || (now < state->happy_until_ms);
    wake_if_asleep(state, now);
    state->pet_side = side ? side : -1;
    if (now + duration_ms > state->happy_until_ms) {
        state->happy_until_ms = now + duration_ms;
    }
    if (state->opts.show_sayings && !miso_privacy_active(state) && !was_happy &&
        now > state->speech_until_ms + 2500) {
        trigger_speech_pool(state, now, SPEECH_PET, (int)(sizeof(SPEECH_PET) / sizeof(SPEECH_PET[0])), 3000);
    }
}

void miso_trigger_spin(MisoState *state) {
    state->spinning = 1;
    state->spin = 0.0f;
    if (state->opts.show_sayings && !miso_privacy_active(state)) {
        miso_say(state, state->last_tick ? state->last_tick : state->started_at, L"Weee!! (=^\x25e6\x03c9\x25e6^=)", 2600);
    }
}

void miso_trigger_sleep(MisoState *state, uint64_t now) {
    state->sleep_at_ms = now;
    state->last_key_ms = 0;
    state->last_mouse_ms = 0;
    state->petting = 0;
    state->happy_until_ms = 0;
    state->speech_until_ms = 0;
}

void miso_step(MisoState *s, uint64_t now) {
    float real_dt = (float)elapsed_ms(now, s->last_tick) / 1000.0f;
    if (real_dt > 1.0f) real_dt = 1.0f;
    float dt = real_dt > 0.05f ? 0.05f : real_dt;
    if (now > s->last_tick) s->last_tick = now;

    for (int i = s->held_count - 1; i >= 0; --i) {
        int idx = s->held[i].key_idx;
        uint64_t limit = (idx == 28) ? 300 :
                         ((idx == 54 || idx == 58) ? 700 :
                         (s->held[i].is_mod_combo ? 1400 :
                         (is_modifier_key(idx) ? 3500 : 5000)));
        if (elapsed_ms(now, s->held[i].at) > limit) release_key_slot(s, i, now);
    }

    if (s->opts.sleep_ms > 0 && !s->sleep_at_ms && elapsed_ms(now, s->last_input_ms) > s->opts.sleep_ms) {
        s->sleep_at_ms = now;
        s->speech_until_ms = 0;
    }

    int asleep = (s->sleep_at_ms && now > s->sleep_at_ms);
    int priv = miso_privacy_active(s);
    int typing_recent = (s->last_key_ms && now >= s->last_key_ms && now - s->last_key_ms < 3000);
    int typing_hover = (s->last_key_ms && now >= s->last_key_ms && now - s->last_key_ms < 900);
    int use_mouse = s->opts.show_mouse && !asleep && s->last_mouse_ms && elapsed_ms(now, s->last_mouse_ms) < 1600;
    int mouse_lean_on = s->opts.show_mouse && !asleep && s->last_mouse_ms &&
                        elapsed_ms(now, s->last_mouse_ms) < 2200 && (s->last_mouse_ms > s->last_key_ms);

    float k4  = 1.0f - expf(-dt * 4.0f);
    float k5  = 1.0f - expf(-dt * 5.0f);
    float k6  = 1.0f - expf(-dt * 6.0f);
    float k7  = 1.0f - expf(-dt * 7.0f);
    float k9  = 1.0f - expf(-dt * 9.0f);
    float k14 = 1.0f - expf(-dt * 14.0f);

    int want_glasses = priv && !asleep && (s->opts.privacy_style == PRIVACY_GLASSES);
    s->glasses_t += ((want_glasses ? 1.0f : 0.0f) - s->glasses_t) * k14;

    s->wig_x *= expf(-dt * 5.0f);
    s->wig_z *= expf(-dt * 5.0f);
    s->mouse_lean += ((mouse_lean_on ? 1.0f : 0.0f) - s->mouse_lean) * k6;
    s->rate *= expf(-dt * 1.2f);
    s->thump *= expf(-dt * 13.0f);

    if (s->spinning) {
        s->spin += dt * 2.4f;
        if (s->spin >= 6.2831853f) {
            s->spin = 0.0f;
            s->spinning = 0;
        }
    }

    for (int i = 0; i < MISO_KEY_COUNT; ++i) {
        if (!s->keys[i].down && s->keys[i].glow > 0.0f) {
            s->keys[i].glow -= dt * 5.0f;
            if (s->keys[i].glow < 0.0f) s->keys[i].glow = 0.0f;
        }
    }

    for (int i = 0; i < MISO_MAX_CHIPS; ++i) {
        MisoChip *c = &s->chips[i];
        if (!c->active) continue;
        if (c->gone_ms == 0 && (c->key_idx < 0 || !s->keys[c->key_idx].down) && elapsed_ms(now, c->born_ms) > 300) {
            c->gone_ms = now;
        }
        if (c->gone_ms && elapsed_ms(now, c->gone_ms) >= 240) {
            c->active = 0;
        }
    }

    float phase_rate = asleep ? 0.9f : (1.7f + (s->rate * 0.14f > 1.4f ? 1.4f : s->rate * 0.14f));
    s->phase += dt * phase_rate;

    int happy = s->petting || (now < s->happy_until_ms);
    if (s->opts.show_sayings && !asleep && !priv) {
        if (s->next_speech_ms == 0) {
            s->next_speech_ms = now + (uint64_t)randf(s, 22000.0f, 38000.0f);
        } else if (now > s->next_speech_ms && now > s->speech_until_ms + 4000) {
            trigger_speech_pool(s, now, SPEECH_IDLE, (int)(sizeof(SPEECH_IDLE) / sizeof(SPEECH_IDLE[0])), 3800);
        }
    }
    int can_act = !typing_recent && !asleep && !happy && !mouse_lean_on && !priv;
    if (can_act && now > s->next_act_ms) {
        static const int pool[] = {
            ACT_LOOK_L, ACT_LOOK_R, ACT_TILT, ACT_EAR, ACT_EAR, ACT_EAR,
            ACT_LICK, ACT_STARE, ACT_STRETCH, ACT_YAWN, ACT_TAIL, ACT_TAIL, ACT_TAIL
        };
        int choice = pool[(int)randf(s, 0.0f, (float)(sizeof(pool) / sizeof(pool[0])) - 0.01f)];
        uint64_t dur = 1700;
        if (choice == ACT_EAR) dur = 520;
        else if (choice == ACT_LICK) dur = 3200;
        else if (choice == ACT_STARE) dur = 4200;
        else if (choice == ACT_YAWN) dur = 1900;
        else if (choice == ACT_TAIL) dur = 2100;
        s->act = choice;
        s->act_until_ms = now + dur;
        s->next_act_ms = now + (uint64_t)randf(s, 3600.0f, 8200.0f);
    }
    if (s->act != ACT_NONE && (now > s->act_until_ms || !can_act)) {
        s->act = ACT_NONE;
    }

    float max_key_z = 0.0f;
    for (int h = 0; h < 2; ++h) {
        if (s->paws[h].held || (s->paws[h].tap_at && elapsed_ms(now, s->paws[h].tap_at) < 260)) {
            if (s->paws[h].to[2] > max_key_z) max_key_z = s->paws[h].to[2];
        }
    }
    if (max_key_z > 0.0f) {
        s->fwd_goal = clampf(0.14f + (max_key_z - KEY_Z0) * 0.32f, 0.14f, 0.42f);
    }
    float fwd_target = asleep ? 0.0f : (mouse_lean_on ? 0.20f : (typing_hover ? s->fwd_goal : 0.0f));
    s->fwd += (fwd_target - s->fwd) * k7;

    float spread_x = (s->paws[0].pos[2] > 0.86f ? s->paws[0].pos[0] + 0.23f : 0.0f) +
                     (s->paws[1].pos[2] > 0.86f ? s->paws[1].pos[0] - 0.23f : 0.0f);
    float mouse_side_sign = s->opts.left_mouse ? 1.0f : -1.0f;
    float sx_target = clampf(spread_x * 0.13f, -0.20f, 0.20f) - mouse_side_sign * s->mouse_lean * 0.24f;
    s->sx += (sx_target - s->sx) * k9;

    float low_target = (s->act == ACT_STRETCH) ? 1.0f : 0.0f;
    s->low += (low_target - s->low) * k5;

    s->tail_down += ((asleep ? 1.0f : 0.0f) - s->tail_down) * (1.0f - expf(-dt * 2.6f));
    float target_tail_speed = 2.5f;
    float target_tail_amp = 0.40f;
    float target_tail_lift = 0.0f;
    if (asleep) {
        target_tail_speed = 1.0f;
        target_tail_amp = 0.06f;
        target_tail_lift = -0.10f;
    } else if (s->act == ACT_TAIL && s->act_until_ms > now) {
        float prog = 1.0f - (float)(s->act_until_ms - now) / 2100.0f;
        float burst = sinf(clampf(prog, 0.0f, 1.0f) * 3.1415926f);
        target_tail_speed = 9.2f;
        target_tail_amp = 0.45f + 0.72f * burst;
        target_tail_lift = 0.16f * burst;
    } else if (happy || s->spinning) {
        target_tail_speed = 7.4f;
        target_tail_amp = 0.94f;
        target_tail_lift = 0.14f;
    } else if (typing_recent) {
        target_tail_speed = 3.5f + clampf(s->rate * 0.44f, 0.0f, 4.8f);
        target_tail_amp = 0.54f + clampf(s->rate * 0.045f, 0.0f, 0.44f);
        target_tail_lift = 0.07f;
    } else if (mouse_lean_on || s->act == ACT_STARE) {
        target_tail_speed = 3.3f;
        target_tail_amp = 0.50f;
        target_tail_lift = -0.04f;
    } else if (now < s->speech_until_ms) {
        target_tail_speed = 5.4f;
        target_tail_amp = 0.70f;
        target_tail_lift = 0.11f;
    }
    s->tail_amp  += (target_tail_amp  - s->tail_amp)  * k5;
    s->tail_lift += (target_tail_lift - s->tail_lift) * k4;
    s->tail_phase += dt * target_tail_speed;
    if (s->tail_phase > 628.31853f) s->tail_phase -= 628.31853f;
    s->tail_wag = sinf(s->tail_phase) * s->tail_amp;

    if (s->act == ACT_EAR && s->act_until_ms > now) {
        float ep = (float)(s->act_until_ms - now) / 520.0f;
        s->ear_tw = sinf(ep * 3.1415926f * 3.0f) * 0.28f;
    } else if (s->ear_tw_until > now) {
        float ep = (float)(s->ear_tw_until - now) / 340.0f;
        s->ear_tw = sinf(ep * 3.1415926f * 2.0f) * 0.16f;
    } else {
        s->ear_tw = 0.0f;
    }

    int key_gaze = typing_recent && (elapsed_ms(now, s->last_key_ms) < 1000);
    int ptr_active = s->opts.follow_cursor && s->has_pointer && !asleep && !priv;
    float px = ptr_active ? s->pointer_x : 0.0f;
    float py = ptr_active ? s->pointer_y : 0.0f;
    float plen = hypotf(px, py);
    float ptr_x = px, ptr_y = py;
    if (plen > 0.8f) {
        float compressed = 0.8f + 0.2f * (1.0f - expf(-(plen - 0.8f) / 4.0f));
        ptr_x = px * (compressed / plen);
        ptr_y = py * (compressed / plen);
    }
    float ptr_near = ptr_active ? (1.0f - smoothstepf(0.25f, 1.6f, plen)) : 0.0f;

    uint64_t last_act_any = s->last_mouse_ms > s->last_key_ms ? s->last_mouse_ms : s->last_key_ms;
    if (s->last_cursor_ms > last_act_any) last_act_any = s->last_cursor_ms;
    int staring = !asleep && !priv && !typing_recent && !happy && !s->petting && !mouse_lean_on &&
                  (s->act == ACT_STARE || elapsed_ms(now, last_act_any) > 9000);

    float pupil_target = asleep ? 1.0f : (staring ? 1.5f : (0.85f + 0.6f * ptr_near));
    s->pupil += (pupil_target - s->pupil) * k4;

    float yawn_t = 0.0f;
    if (s->act == ACT_YAWN && s->act_until_ms > now) {
        float p = clampf(1.0f - (float)(s->act_until_ms - now) / 1900.0f, 0.0f, 1.0f);
        yawn_t = powf(sinf(p * 3.1415926f), 0.7f);
    }

    /* Continuous proportional gaze angle toward the exact key pressed. */
    float key_dz = (s->last_key_z > 0.4f ? s->last_key_z : 1.25f) - 0.10f;
    float key_yaw = atan2f(s->last_key_x, key_dz);
    int priv_shut = priv && !asleep && (s->opts.privacy_style == PRIVACY_CLOSE_EYES);

    float turn_target = 0.0f;
    if (asleep || staring) turn_target = 0.0f;
    else if (priv_shut) turn_target = 0.24f;
    else if (priv) turn_target = 0.0f;
    else if (mouse_lean_on && ptr_active) turn_target = ptr_x * 0.4f;
    else if (mouse_lean_on) turn_target = -0.36f * mouse_side_sign;
    else if (key_gaze) turn_target = clampf(key_yaw * 0.48f, -0.38f, 0.38f);
    else if (s->act == ACT_LOOK_L) turn_target = -0.45f;
    else if (s->act == ACT_LOOK_R) turn_target = 0.45f;
    else if (ptr_active && !typing_recent) turn_target = ptr_x * 0.22f;

    float nod_target = 0.0f;
    if (asleep) nod_target = 0.50f;
    else if (priv_shut) nod_target = 0.08f;
    else if (priv) nod_target = 0.14f;
    else if (staring) nod_target = -0.03f;
    else if (s->act == ACT_YAWN) nod_target = -0.30f * yawn_t;
    else if (happy) nod_target = -0.12f;
    else if (s->act == ACT_LICK) nod_target = 0.34f + sinf((float)now / 140.0f) * 0.09f;
    else if (s->act == ACT_STRETCH) nod_target = -0.18f;
    else if (key_gaze) nod_target = clampf(0.36f - (key_dz - 0.90f) * 0.12f, 0.24f, 0.38f);
    else if (mouse_lean_on && ptr_active) nod_target = clampf(ptr_y * 0.4f, -0.28f, 0.4f);
    else if (mouse_lean_on) nod_target = 0.22f;
    else if (ptr_active && !typing_recent) nod_target = clampf(ptr_y * 0.2f, -0.16f, 0.2f);

    float tilt_target = 0.0f;
    if (asleep) tilt_target = 0.16f;
    else if (priv_shut) tilt_target = -0.10f;
    else if (s->act == ACT_LICK) tilt_target = -0.12f;
    else if (s->act == ACT_TILT) tilt_target = 0.20f;
    else if (happy) tilt_target = (float)(s->pet_side ? s->pet_side : -1) * 0.10f + sinf((float)now / 330.0f) * 0.06f;

    s->turn += (turn_target - s->turn) * k7;
    s->nod  += (nod_target  - s->nod)  * k6;
    s->tilt += (tilt_target - s->tilt) * k5;

    if (s->woke_at_ms && now >= s->woke_at_ms) {
        float wp = (float)(now - s->woke_at_ms) / 750.0f;
        s->shake = (wp > 0.15f && wp < 1.0f) ? sinf(wp * 26.0f) * 0.16f * (1.0f - wp) : 0.0f;
    } else {
        s->shake = 0.0f;
    }

    if (real_dt > 0.4f) {
        s->blink_until_ms = 0;
        s->blink_at_ms = now + (uint64_t)randf(s, 1500.0f, 3000.0f);
        if (!asleep && !priv_shut && !happy && s->act != ACT_LICK && s->act != ACT_STRETCH) s->lid = 0.0f;
    }
    if (now > s->blink_at_ms) {
        s->blink_until_ms = now + 130;
        s->blink_at_ms = now + (uint64_t)randf(s, 2600.0f, 5600.0f);
    }
    int eyes_shut = asleep || priv_shut || (now < s->blink_until_ms) || happy ||
                    s->act == ACT_LICK || s->act == ACT_STRETCH || yawn_t > 0.25f;
    float lid_target = eyes_shut ? 1.0f : 0.0f;
    s->lid_dir = (happy && !asleep && !priv_shut) ? -1.0f : 1.0f;
    s->lid += (lid_target - s->lid) * (1.0f - expf(-dt * (lid_target > s->lid ? 34.0f : 16.0f)));

    float gx_target = 0.0f, gy_target = 0.0f;
    if (staring || asleep || priv) {
        gx_target = 0.0f; gy_target = 0.0f;
    } else if (mouse_lean_on && ptr_active) {
        gx_target = ptr_x; gy_target = ptr_y;
    } else if (mouse_lean_on) {
        gx_target = -0.8f * mouse_side_sign; gy_target = 1.0f;
    } else if (key_gaze) {
        gx_target = clampf(key_yaw * 1.15f, -0.85f, 0.85f);
        gy_target = clampf(1.05f - (key_dz - 0.90f) * 0.25f, 0.78f, 1.05f);
    } else if (ptr_active) {
        gx_target = ptr_x; gy_target = ptr_y;
    }
    s->gaze_x += (gx_target - s->gaze_x) * k9;
    s->gaze_y += (gy_target - s->gaze_y) * k9;

    int mouse_hand = s->opts.left_mouse ? HAND_L : HAND_R;
    int non_mouse_hand = mouse_hand == HAND_L ? HAND_R : HAND_L;
    float mouse_x = (-1.795f + BOARD_X) * mouse_side_sign +
                    (mouse_side_sign > 0 ? (s->wig_x < 0.05f ? s->wig_x : 0.05f)
                                         : (s->wig_x > -0.05f ? s->wig_x : -0.05f));
    float mouse_z = 1.08f + s->wig_z;

    for (int h = 0; h < 2; ++h) {
        MisoPawState *paw = &s->paws[h];
        uint64_t age = paw->tap_at ? elapsed_ms(now, paw->tap_at) : 100000;
        if (age < TAP_TOTAL_MS) {
            float tx = clampf((float)age / 60.0f, 0.0f, 1.0f);
            float ease = 1.0f - powf(1.0f - tx, 3.0f);
            paw->pos[0] = lerpf(paw->from[0], paw->to[0], ease);
            paw->pos[2] = lerpf(paw->from[2], paw->to[2], ease);
            float peak_y = paw->from[1] > paw->to[1] + 0.70f ? paw->from[1] : paw->to[1] + 0.70f;
            if (age < TAP_UP_MS) {
                paw->pos[1] = lerpf(paw->from[1], peak_y, (float)age / (float)TAP_UP_MS);
            } else {
                float d = (float)(age - TAP_UP_MS) / (float)TAP_DOWN_MS;
                paw->pos[1] = lerpf(peak_y, paw->to[1] - 0.03f, d * d);
            }
        } else {
            if (!paw->landed) land_paw(s, paw, h, now);
            if (paw->held) {
                float kh = 1.0f - expf(-dt * 30.0f);
                paw->pos[0] += (paw->to[0] - paw->pos[0]) * kh;
                paw->pos[1] += (paw->to[1] - 0.04f - paw->pos[1]) * kh;
                paw->pos[2] += (paw->to[2] - paw->pos[2]) * kh;
            } else if (age > TAP_TOTAL_MS + 110) {
                if (h == mouse_hand && use_mouse) {
                    paw->mode = PAW_MOUSE;
                    float target[3] = { mouse_x, 0.30f - (s->mouse_down ? 0.05f : 0.0f), mouse_z + 0.02f };
                    float speed = 16.0f;
                    if (s->last_wheel_ms && elapsed_ms(now, s->last_wheel_ms) < 420) {
                        float wp = clampf((float)elapsed_ms(now, s->wheel_at_ms) / 170.0f, 0.0f, 1.0f);
                        target[1] = 0.34f - 0.045f * sinf(3.1415926f * wp);
                        target[2] = mouse_z + 0.04f + (float)s->wheel_dir * lerpf(0.015f, -0.015f, wp);
                        speed = 30.0f;
                    }
                    float ks = 1.0f - expf(-dt * speed);
                    for (int c = 0; c < 3; ++c) paw->pos[c] = lerpf(paw->pos[c], target[c], ks);
                } else if (s->act == ACT_LICK && h == non_mouse_hand) {
                    paw->mode = PAW_LICK;
                    float head_y = (2.3f * 0.98f + 0.02f) * (1.0f - 0.16f * s->low) + sinf(s->phase) * 0.018f;
                    float target[3] = {
                        (h == HAND_L ? -0.15f : 0.15f),
                        head_y - 0.48f - sinf((float)now / 140.0f) * 0.06f,
                        0.1f - s->fwd * 0.5f + 0.52f
                    };
                    float ks = 1.0f - expf(-dt * 12.0f);
                    for (int c = 0; c < 3; ++c) paw->pos[c] = lerpf(paw->pos[c], target[c], ks);
                } else if (s->act == ACT_STRETCH) {
                    paw->mode = PAW_REST;
                    float target[3];
                    rest_pos(h, target);
                    target[2] += 0.85f;
                    float ks = 1.0f - expf(-dt * 8.0f);
                    for (int c = 0; c < 3; ++c) paw->pos[c] = lerpf(paw->pos[c], target[c], ks);
                } else if (typing_hover && !asleep) {
                    paw->mode = PAW_UP;
                    float target[3];
                    up_pos(h, s->fwd, target);
                    float ks = 1.0f - expf(-dt * 20.0f);
                    for (int c = 0; c < 3; ++c) paw->pos[c] = lerpf(paw->pos[c], target[c], ks);
                    paw->pos[1] += sinf((float)now / 240.0f + (h == HAND_L ? 0.0f : 1.8f)) * 0.004f;
                } else {
                    paw->mode = PAW_REST;
                    float target[3];
                    rest_pos(h, target);
                    float ks = 1.0f - expf(-dt * 9.0f);
                    for (int c = 0; c < 3; ++c) paw->pos[c] = lerpf(paw->pos[c], target[c], ks);
                }
            }
        }
    }
}

int miso_recommended_interval_ms(const MisoState *s, uint64_t now) {
    if (s->sleep_at_ms && now > s->sleep_at_ms) return 100;
    uint64_t recent = s->last_key_ms > s->last_mouse_ms ? s->last_key_ms : s->last_mouse_ms;
    if (s->woke_at_ms > recent) recent = s->woke_at_ms;
    if (s->last_cursor_ms > recent) recent = s->last_cursor_ms;
    int fast = s->petting || s->spinning || (s->held_count > 0) ||
               (now < s->ear_tw_until) || (s->act == ACT_TAIL) || (s->act == ACT_EAR) ||
               (elapsed_ms(now, recent) < 1800);
    if (fast) return 16;
    int active = (now < s->happy_until_ms) || (now < s->speech_until_ms) ||
                 miso_privacy_active(s) || (s->act != ACT_NONE) ||
                 (elapsed_ms(now, recent) < 8000);
    return active ? 28 : 45;
}
