#ifndef MISO_H
#define MISO_H

#include <stdint.h>
#include <stddef.h>

#define MISO_WIDTH 320
#define MISO_HEIGHT 272
#define MISO_KEY_COUNT 60
#define MISO_MAX_CHIPS 16
#define MISO_MAX_HELD 16
#define MISO_NAME_MAX 32
#define MISO_SPEECH_MAX 64

enum { HAND_L = 0, HAND_R = 1 };
enum { PAW_REST = 0, PAW_UP, PAW_KEY, PAW_MOUSE, PAW_LICK, PAW_SWAT };
enum { KEY_PLAIN = 0, KEY_MOD, KEY_ACCENT };
enum { PRIVACY_GLASSES = 0, PRIVACY_CLOSE_EYES = 1 };

enum {
    ACT_NONE = 0,
    ACT_LOOK_L,
    ACT_LOOK_R,
    ACT_TILT,
    ACT_EAR,
    ACT_LICK,
    ACT_STARE,
    ACT_STRETCH,
    ACT_YAWN,
    ACT_TAIL
};

enum {
    COAT_TUXEDO = 0,
    COAT_BLACK_GREEN,
    COAT_BLACK_BLUE,
    COAT_BLACK_GOLD,
    COAT_ORANGE,
    COAT_TABBY,
    COAT_CALICO,
    COAT_WHITE,
    COAT_BLUE,
    COAT_GRAY_WHITE,
    COAT_ORANGE_WHITE,
    COAT_TORTIE,
    COAT_CREAM,
    COAT_SILVER,
    COAT_SIAMESE,
    COAT_TUXEDO_BIB,
    COAT_ORANGE_TABBY_WHITE,
    COAT_BROWN_TABBY_WHITE,
    COAT_CHOCOLATE,
    COAT_CINNAMON,
    COAT_LILAC,
    COAT_RUSSIAN_BLUE,
    COAT_RAGDOLL,
    COAT_BENGAL,
    COAT_PINK,
    COAT_PINK_WHITE,
    COAT_COUNT
};

enum {
    EYE_DEFAULT = 0,
    EYE_AMBER,
    EYE_COPPER,
    EYE_EMERALD,
    EYE_OLIVE,
    EYE_FOREST,
    EYE_SKY,
    EYE_SAPPHIRE,
    EYE_MINT,
    EYE_VIOLET,
    EYE_ROSE,
    EYE_PINK,
    EYE_ODD_BLUE_GOLD,
    EYE_ODD_GREEN_BLUE,
    EYE_COUNT
};

enum {
    GLASSES_NONE = 0,
    GLASSES_RECT,
    GLASSES_HALF_TOP,
    GLASSES_HALF_BOTTOM,
    GLASSES_RIMLESS,
    GLASSES_ROUND,
    GLASSES_SUNGLASSES,
    GLASSES_BROWLINE,
    GLASSES_STYLE_COUNT
};

enum {
    GCOL_BLACK = 0,
    GCOL_GUNMETAL,
    GCOL_SILVER,
    GCOL_GOLD,
    GCOL_ROSE_GOLD,
    GCOL_TORTOISE,
    GCOL_BROWN,
    GCOL_BLUE,
    GCOL_SKY,
    GCOL_PINK,
    GCOL_RED,
    GCOL_MINT,
    GCOL_WHITE,
    GCOL_COUNT
};

enum {
    HAT_NONE = 0,
    HAT_SANTA,
    HAT_ELF,
    HAT_REINDEER,
    HAT_BEANIE,
    HAT_COUNT
};

enum {
    SCARF_NONE = 0,
    SCARF_SANTA,
    SCARF_ELF,
    SCARF_REINDEER,
    SCARF_FROSTY,
    SCARF_COUNT
};

typedef struct {
    int coat;
    int eye_color;
    int glasses_style;
    int glasses_color;
    int hat_style;
    int scarf_style;
    int reindeer_nose;
    int show_keyboard;
    int show_mouse;
    int left_mouse;
    int show_chips;
    int show_cap_letters;
    int follow_cursor;
    int sound_enabled;
    int auto_password;
    int manual_privacy;
    int privacy_style;
    int show_name;
    int show_sayings;
    wchar_t cat_name[MISO_NAME_MAX];
    uint64_t sleep_ms;
} MisoOptions;

typedef struct {
    float ox;
    float z;
    float width;
    int kind;
    int hand;
    unsigned scan;
    int extended;
    int printable;
    const wchar_t *label;
} MisoKeyDef;

typedef struct {
    int down;
    float glow;
} MisoKeyState;

typedef struct {
    int active;
    int key_idx;
    uint64_t born_ms;
    uint64_t gone_ms;
    float world_x;
    float world_z;
    wchar_t label[12];
} MisoChip;

typedef struct {
    float pos[3];
    float from[3];
    float to[3];
    uint64_t tap_at;
    uint64_t landed_at;
    int landed;
    int held;
    int mode;
    int pending_key;
    float pending_x;
    float pending_z;
    wchar_t pending_label[12];
} MisoPawState;

typedef struct {
    unsigned id;
    int key_idx;
    int hand;
    uint64_t at;
    int is_mod_combo;
    unsigned async_vk;
} MisoHeldKey;

typedef struct {
    MisoOptions opts;
    uint64_t started_at;
    uint64_t last_tick;
    uint64_t last_key_ms;
    uint64_t last_mouse_ms;
    uint64_t last_input_ms;
    uint64_t last_wheel_ms;
    uint64_t wheel_at_ms;
    uint64_t sleep_at_ms;
    uint64_t woke_at_ms;
    uint64_t bounce_at_ms;
    uint64_t jolt_at_ms;
    uint64_t blink_at_ms;
    uint64_t blink_until_ms;
    uint64_t happy_until_ms;
    uint64_t act_until_ms;
    uint64_t next_act_ms;
    uint64_t last_cursor_ms;
    int act;
    int petting;
    int pet_side;
    int pounced;
    int mouse_down;
    int btn_mask;
    int wheel_dir;
    int last_side;
    float last_key_x;
    float last_key_z;
    int password_detected;
    float glasses_t;
    int has_pointer;
    float pointer_x;
    float pointer_y;
    int spinning;
    float spin;
    float phase;
    float rate;
    float thump;
    float thump_side;
    float turn;
    float nod;
    float tilt;
    float shake;
    float lid;
    float lid_dir;
    float gaze_x;
    float gaze_y;
    float pupil;
    float sx;
    float fwd;
    float fwd_goal;
    float low;
    float mouse_lean;
    float wig_x;
    float wig_z;
    float tail_down;
    float tail_wag;
    float tail_phase;
    float tail_amp;
    float tail_lift;
    float ear_tw;
    uint64_t ear_tw_until;
    uint64_t speech_at_ms;
    uint64_t speech_until_ms;
    uint64_t next_speech_ms;
    int speech_idx;
    wchar_t speech[MISO_SPEECH_MAX];
    uint32_t rng;
    MisoPawState paws[2];
    MisoKeyState keys[MISO_KEY_COUNT];
    wchar_t key_labels[MISO_KEY_COUNT][12];
    MisoChip chips[MISO_MAX_CHIPS];
    MisoHeldKey held[MISO_MAX_HELD];
    int held_count;
} MisoState;

const MisoKeyDef *miso_key_defs(void);
const wchar_t *miso_coat_name(int coat);
const wchar_t *miso_eye_name(int eye_color);
const wchar_t *miso_glasses_style_name(int style);
const wchar_t *miso_glasses_color_name(int color);
const wchar_t *miso_hat_name(int style);
const wchar_t *miso_scarf_name(int style);
void miso_coat_swatch(int coat, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind);
void miso_eye_swatch(int eye_color, int active_coat, uint32_t *left, uint32_t *right);
void miso_glasses_swatch(int glasses_color, uint32_t *c1, uint32_t *c2);
void miso_hat_swatch(int style, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind);
void miso_scarf_swatch(int style, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind);
void miso_default_options(MisoOptions *opts);

void miso_reset(MisoState *state, uint64_t now);
void miso_reset_key_labels(MisoState *state);
void miso_set_key_label(MisoState *state, int idx, const wchar_t *label);
void miso_set_password_detected(MisoState *state, int detected, uint64_t now);
int miso_privacy_active(const MisoState *state);

void miso_key(MisoState *state, uint64_t now, unsigned scan, int extended, int down, unsigned vkey, const wchar_t *typed_label);
void miso_sync_held_keys(MisoState *state, uint64_t now, int (*is_vk_down)(unsigned vk), int force_check);
void miso_say(MisoState *state, uint64_t now, const wchar_t *text, uint64_t duration_ms);
void miso_say_random(MisoState *state, uint64_t now, int greet_first);
void miso_mouse(MisoState *state, uint64_t now, int dx, int dy, int down_mask, int up_mask, int wheel_delta);
void miso_pointer(MisoState *state, uint64_t now, int has_pointer, float nx, float ny);
void miso_pet_start(MisoState *state, uint64_t now, int side);
void miso_pet_end(MisoState *state, uint64_t now);
void miso_pet_pulse(MisoState *state, uint64_t now, int side, uint64_t duration_ms);
void miso_trigger_spin(MisoState *state);
void miso_trigger_sleep(MisoState *state, uint64_t now);
void miso_step(MisoState *state, uint64_t now);
int miso_recommended_interval_ms(const MisoState *state, uint64_t now);

void miso_render_scene(uint32_t *destination, int width, int height, const MisoState *state, uint64_t now);
void miso_render_trim(int free_cache);
void miso_render_shutdown(void);

void miso_sound_init(void);
void miso_sound_shutdown(void);
void miso_sound_set_enabled(int enabled);
void miso_sound_key(int key_idx, int down, int wide);
void miso_sound_mouse(int down);

#endif
