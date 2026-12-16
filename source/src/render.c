#include "miso.h"
#include "win32.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define PI_F 3.14159265358979323846f
#define TEX_SIZE 128
#define MAX_VERTICES 1536
#define MAX_INDICES 8192
#define GLYPH_CACHE_MAX 96
#define DEPTH_Z_MIN 3.0f
#define DEPTH_Z_SPAN 14.0f
#define DEPTH_Z_SCALE (65534.0f / DEPTH_Z_SPAN)
#define BAND_OUT_H 32
#define BAND_SSAA_H (BAND_OUT_H * 2)

typedef struct {
    int v_base;
    int i_base;
    int icount;
    int min_y, max_y;
    const uint32_t *tex;
    const uint8_t *alpha_tex;
    int aw, ah;
    uint32_t ink_col;
    float qz_shift;
    float blend_alpha;
    int use_vcol;
} DrawBatch;

enum {
    PAT_NONE    = 0,
    PAT_TABBY   = 1 << 0,
    PAT_CALICO  = 1 << 1,
    PAT_POINTS  = 1 << 2,
    PAT_BICOLOR = 1 << 3,
    PAT_SPOTTED = 1 << 4
};

enum { CULL_BACK = 0, CULL_FRONT, CULL_NONE };

typedef struct { float x, y, z; } Vec3;
typedef struct { float m[16]; } Mat4;

typedef struct {
    Vec3 p;
    float u, v;
    uint32_t col;
} Vert;

typedef struct {
    float sx, sy, sz, inv_w;
    float u, v;
    uint32_t col;
} ScreenVert;

typedef struct {
    const char *id;
    int pattern;
    int pale;
    uint32_t fur;
    uint32_t patch;
    uint32_t patch_a;
    uint32_t patch_b;
    uint32_t mask;
    uint32_t ear;
    uint32_t inner;
    uint32_t tail;
    uint32_t leg_top;
    uint32_t leg;
    float leg_fade_a;
    float leg_fade_b;
    uint32_t line;
    uint32_t eye;
    uint32_t eye2;
    uint32_t shut;
    uint32_t lid;
    uint32_t whisker;
    uint32_t whisker_out;
    uint32_t stripe;
} CoatSpec;

#define RGBX(hex) ((uint32_t)(hex) | 0xFF000000u)

static const CoatSpec COATS[COAT_COUNT] = {
    { "tuxedo", PAT_NONE, 0, RGBX(0x151515), RGBX(0xf8f6ef), 0, 0, 0,
      RGBX(0x151515), RGBX(0x151515), RGBX(0x151515), RGBX(0x151515), RGBX(0x151515), 0.5f, 0.5f,
      RGBX(0x8b8f86), RGBX(0xe2b93b), RGBX(0xe2b93b), RGBX(0xe2b93b), RGBX(0x151515), RGBX(0xf4f4ee), RGBX(0x8b8f86), RGBX(0x151515) },
    { "black-green", PAT_NONE, 0, RGBX(0x101010), RGBX(0x101010), 0, 0, 0,
      RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), 0.5f, 0.5f,
      RGBX(0x8b8f86), RGBX(0xb9d36b), RGBX(0xb9d36b), RGBX(0xb9d36b), RGBX(0x101010), RGBX(0xa4a79e), RGBX(0x101010), RGBX(0x101010) },
    { "black-blue", PAT_NONE, 0, RGBX(0x101010), RGBX(0x101010), 0, 0, 0,
      RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), 0.5f, 0.5f,
      RGBX(0x8b8f86), RGBX(0x74b9ec), RGBX(0x74b9ec), RGBX(0x74b9ec), RGBX(0x101010), RGBX(0xa4a79e), RGBX(0x101010), RGBX(0x101010) },
    { "black-gold", PAT_NONE, 0, RGBX(0x101010), RGBX(0x101010), 0, 0, 0,
      RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), RGBX(0x101010), 0.5f, 0.5f,
      RGBX(0x8b8f86), RGBX(0xeab03c), RGBX(0xeab03c), RGBX(0xeab03c), RGBX(0x101010), RGBX(0xa4a79e), RGBX(0x101010), RGBX(0x101010) },
    { "orange", PAT_TABBY, 0, RGBX(0xe9973f), RGBX(0xfbe8c9), 0, 0, 0,
      RGBX(0xe9973f), RGBX(0xe9973f), RGBX(0xe9973f), RGBX(0xe9973f), RGBX(0xe9973f), 0.5f, 0.5f,
      RGBX(0x7a4312), RGBX(0x5c8a3a), RGBX(0x5c8a3a), RGBX(0x5c8a3a), RGBX(0xe9973f), RGBX(0xfffaf0), RGBX(0x7a4312), RGBX(0xc26a1f) },
    { "tabby", PAT_TABBY, 0, RGBX(0xa08a6c), RGBX(0xa08a6c), 0, 0, 0,
      RGBX(0xa08a6c), RGBX(0xd9a79a), RGBX(0xa08a6c), RGBX(0xa08a6c), RGBX(0xa08a6c), 0.5f, 0.5f,
      RGBX(0x3f3324), RGBX(0x8fae4a), RGBX(0x8fae4a), RGBX(0x8fae4a), RGBX(0xa08a6c), RGBX(0xf4f0e4), RGBX(0x3f3324), RGBX(0x4d3d2b) },
    { "calico", PAT_CALICO, 1, RGBX(0xf8f6ef), RGBX(0xf8f6ef), RGBX(0xe9973f), RGBX(0x1d1c1a), 0,
      RGBX(0xf8f6ef), RGBX(0xf2b9b0), RGBX(0x1d1c1a), RGBX(0xf8f6ef), RGBX(0xf8f6ef), 0.5f, 0.5f,
      RGBX(0x8a8676), RGBX(0xc79a2e), RGBX(0xc79a2e), RGBX(0xc79a2e), RGBX(0xf8f6ef), RGBX(0xb5b1a2), RGBX(0xb5b1a2), RGBX(0xf8f6ef) },
    { "white", PAT_NONE, 1, RGBX(0xf8f6ef), RGBX(0xf8f6ef), 0, 0, 0,
      RGBX(0xf8f6ef), RGBX(0xf2b9b0), RGBX(0xf8f6ef), RGBX(0xf8f6ef), RGBX(0xf8f6ef), 0.5f, 0.5f,
      RGBX(0x8a8676), RGBX(0x5aa9c9), RGBX(0x5aa9c9), RGBX(0x5aa9c9), RGBX(0xf8f6ef), RGBX(0xb5b1a2), RGBX(0xb5b1a2), RGBX(0xf8f6ef) },
    { "blue", PAT_NONE, 0, RGBX(0x8090a0), RGBX(0x8090a0), 0, 0, 0,
      RGBX(0x8090a0), RGBX(0xc59aa0), RGBX(0x8090a0), RGBX(0x8090a0), RGBX(0x8090a0), 0.5f, 0.5f,
      RGBX(0x3c4650), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0x8090a0), RGBX(0xf4f4ee), RGBX(0x3c4650), RGBX(0x667686) },
    { "gray-white", PAT_NONE, 0, RGBX(0x77808b), RGBX(0xf8f6ef), 0, 0, 0,
      RGBX(0x77808b), RGBX(0xc59aa0), RGBX(0x77808b), RGBX(0x77808b), RGBX(0x77808b), 0.5f, 0.5f,
      RGBX(0x3c4650), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0x77808b), RGBX(0xf4f4ee), RGBX(0x3c4650), RGBX(0x77808b) },
    { "orange-white", PAT_NONE, 0, RGBX(0xe9973f), RGBX(0xfbf3e4), 0, 0, 0,
      RGBX(0xe9973f), RGBX(0xefb0a0), RGBX(0xe9973f), RGBX(0xe9973f), RGBX(0xe9973f), 0.5f, 0.5f,
      RGBX(0x7a4312), RGBX(0x5c9a3a), RGBX(0x5c9a3a), RGBX(0x5c9a3a), RGBX(0xe9973f), RGBX(0xfffaf0), RGBX(0x7a4312), RGBX(0xe9973f) },
    { "tortie", PAT_CALICO, 0, RGBX(0x24201d), RGBX(0x24201d), RGBX(0xc8692c), RGBX(0x8c4d22), 0,
      RGBX(0x24201d), RGBX(0xb98a80), RGBX(0x24201d), RGBX(0x24201d), RGBX(0x24201d), 0.5f, 0.5f,
      RGBX(0x8b8f86), RGBX(0xe2a83a), RGBX(0xe2a83a), RGBX(0xe2a83a), RGBX(0x24201d), RGBX(0xe8e4da), RGBX(0x24201d), RGBX(0x24201d) },
    { "cream", PAT_TABBY, 1, RGBX(0xf2dcb3), RGBX(0xfaf0dc), 0, 0, 0,
      RGBX(0xf2dcb3), RGBX(0xeeaaa0), RGBX(0xf2dcb3), RGBX(0xf2dcb3), RGBX(0xf2dcb3), 0.5f, 0.5f,
      RGBX(0x9a7b52), RGBX(0xc4722a), RGBX(0xc4722a), RGBX(0xc4722a), RGBX(0xf2dcb3), RGBX(0xb5a688), RGBX(0xb5a688), RGBX(0xe2bf8a) },
    { "silver", PAT_NONE, 1, RGBX(0xd6dadd), RGBX(0xf1f2f2), 0, 0, 0,
      RGBX(0xd6dadd), RGBX(0xe6b6b6), RGBX(0xd6dadd), RGBX(0xd6dadd), RGBX(0xd6dadd), 0.5f, 0.5f,
      RGBX(0x6e767c), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0xd6dadd), RGBX(0x9ea6ac), RGBX(0x9ea6ac), RGBX(0xd6dadd) },
    { "siamese", PAT_POINTS, 0, RGBX(0xe2d6c0), RGBX(0x2e2521), 0, 0, RGBX(0x2e2521),
      RGBX(0x2e2521), RGBX(0x3a2f28), RGBX(0x2e2521), RGBX(0xe2d6c0), RGBX(0x2e2521), 0.38f, 0.62f,
      RGBX(0x4a3c30), RGBX(0x8fbde8), RGBX(0x8fbde8), RGBX(0x16110f), RGBX(0x2e2521), RGBX(0xefe8dc), RGBX(0x8a7b66), RGBX(0xe2d6c0) },
    /* New coat presets (15..23) */
    { "tuxedo-bib", PAT_BICOLOR, 0, RGBX(0x18181b), RGBX(0xf8f6ef), 0, 0, 0,
      RGBX(0x18181b), RGBX(0x4a3f42), RGBX(0x18181b), RGBX(0x18181b), RGBX(0xf8f6ef), 0.52f, 0.72f,
      RGBX(0x7c807a), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0x18181b), RGBX(0xf4f4ee), RGBX(0x8b8f86), RGBX(0x18181b) },
    { "orange-tabby-white", PAT_TABBY | PAT_BICOLOR, 0, RGBX(0xe9973f), RGBX(0xfcf8ee), 0, 0, 0,
      RGBX(0xe9973f), RGBX(0xf2b9b0), RGBX(0xe9973f), RGBX(0xe9973f), RGBX(0xfcf8ee), 0.55f, 0.72f,
      RGBX(0x7a4312), RGBX(0xe0962a), RGBX(0xe0962a), RGBX(0xe0962a), RGBX(0xe9973f), RGBX(0xfffaf0), RGBX(0x7a4312), RGBX(0xc26a1f) },
    { "brown-tabby-white", PAT_TABBY | PAT_BICOLOR, 0, RGBX(0x9b8264), RGBX(0xf8f5eb), 0, 0, 0,
      RGBX(0x9b8264), RGBX(0xd9a79a), RGBX(0x9b8264), RGBX(0x9b8264), RGBX(0xf8f5eb), 0.55f, 0.72f,
      RGBX(0x3f3324), RGBX(0x6da64a), RGBX(0x6da64a), RGBX(0x6da64a), RGBX(0x9b8264), RGBX(0xf4f0e4), RGBX(0x3f3324), RGBX(0x4d3d2b) },
    { "chocolate", PAT_NONE, 0, RGBX(0x4c3329), RGBX(0x4c3329), 0, 0, 0,
      RGBX(0x4c3329), RGBX(0x9c6c68), RGBX(0x4c3329), RGBX(0x4c3329), RGBX(0x4c3329), 0.5f, 0.5f,
      RGBX(0x281914), RGBX(0xe2a83a), RGBX(0xe2a83a), RGBX(0xe2a83a), RGBX(0x4c3329), RGBX(0xf2eadc), RGBX(0x281914), RGBX(0x3a251d) },
    { "cinnamon", PAT_NONE, 0, RGBX(0x96583b), RGBX(0xa86b4c), 0, 0, 0,
      RGBX(0x96583b), RGBX(0xdca094), RGBX(0x8a4d32), RGBX(0x96583b), RGBX(0x96583b), 0.5f, 0.5f,
      RGBX(0x4c2918), RGBX(0x6da854), RGBX(0x6da854), RGBX(0x6da854), RGBX(0x96583b), RGBX(0xfff4e6), RGBX(0x4c2918), RGBX(0x703b22) },
    { "lilac", PAT_NONE, 1, RGBX(0xbab1bc), RGBX(0xcac2cc), 0, 0, 0,
      RGBX(0xbab1bc), RGBX(0xe6b8be), RGBX(0xa89eab), RGBX(0xbab1bc), RGBX(0xbab1bc), 0.5f, 0.5f,
      RGBX(0x6e6472), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0xe0a63a), RGBX(0xbab1bc), RGBX(0xf4f0f6), RGBX(0x6e6472), RGBX(0x988e9c) },
    { "russian-blue", PAT_NONE, 0, RGBX(0x566472), RGBX(0x566472), 0, 0, 0,
      RGBX(0x566472), RGBX(0x9e808a), RGBX(0x566472), RGBX(0x566472), RGBX(0x566472), 0.5f, 0.5f,
      RGBX(0x2a323b), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0x4aa868), RGBX(0x566472), RGBX(0xeaf0f6), RGBX(0x2a323b), RGBX(0x44505c) },
    { "ragdoll", PAT_POINTS | PAT_BICOLOR, 1, RGBX(0xf3ece0), RGBX(0xfaf8f2), 0, 0, RGBX(0x4a3930),
      RGBX(0x4a3930), RGBX(0x735b52), RGBX(0x4a3930), RGBX(0xf3ece0), RGBX(0xfaf8f2), 0.5f, 0.5f,
      RGBX(0x6d5c50), RGBX(0x63a6e6), RGBX(0x63a6e6), RGBX(0x4a3930), RGBX(0x4a3930), RGBX(0xfaf6ee), RGBX(0x8a7b6e), RGBX(0x4a3930) },
    { "bengal", PAT_TABBY | PAT_SPOTTED, 0, RGBX(0xdba052), RGBX(0xf6dfba), 0, 0, 0,
      RGBX(0xdba052), RGBX(0xdc9f8e), RGBX(0xdba052), RGBX(0xdba052), RGBX(0xdba052), 0.5f, 0.5f,
      RGBX(0x4a2f16), RGBX(0x5c9a42), RGBX(0x5c9a42), RGBX(0x5c9a42), RGBX(0xdba052), RGBX(0xfff8eb), RGBX(0x4a2f16), RGBX(0x4d3118) },
    { "pink", PAT_NONE, 1, RGBX(0xf5abc2), RGBX(0xfdebf1), 0, 0, 0,
      RGBX(0xf5abc2), RGBX(0xe6799b), RGBX(0xf5abc2), RGBX(0xf5abc2), RGBX(0xf5abc2), 0.5f, 0.5f,
      RGBX(0x8e4c64), RGBX(0x63b2ec), RGBX(0x63b2ec), RGBX(0x63b2ec), RGBX(0xf5abc2), RGBX(0xfff5f8), RGBX(0x8e4c64), RGBX(0xd67e9c) },
    { "pink-white", PAT_BICOLOR, 1, RGBX(0xf29eb9), RGBX(0xfff8fa), 0, 0, 0,
      RGBX(0xf29eb9), RGBX(0xe67396), RGBX(0xf29eb9), RGBX(0xf29eb9), RGBX(0xfff8fa), 0.52f, 0.72f,
      RGBX(0x8e4c64), RGBX(0x5ab0ea), RGBX(0x5ab0ea), RGBX(0x5ab0ea), RGBX(0xf29eb9), RGBX(0xfff8fa), RGBX(0x8e4c64), RGBX(0xd67698) }
};

typedef struct { uint32_t left, right; } EyeSpec;
static const EyeSpec EYE_SPECS[EYE_COUNT] = {
    { 0, 0 },                                  /* EYE_DEFAULT */
    { RGBX(0xe2b93b), RGBX(0xe2b93b) },        /* EYE_AMBER */
    { RGBX(0xd87c2a), RGBX(0xd87c2a) },        /* EYE_COPPER */
    { RGBX(0x4aa868), RGBX(0x4aa868) },        /* EYE_EMERALD */
    { RGBX(0x9ec450), RGBX(0x9ec450) },        /* EYE_OLIVE */
    { RGBX(0x5c8a3a), RGBX(0x5c8a3a) },        /* EYE_FOREST */
    { RGBX(0x74b9ec), RGBX(0x74b9ec) },        /* EYE_SKY */
    { RGBX(0x3f7fd6), RGBX(0x3f7fd6) },        /* EYE_SAPPHIRE */
    { RGBX(0x6ad1b8), RGBX(0x6ad1b8) },        /* EYE_MINT */
    { RGBX(0x9c7ee0), RGBX(0x9c7ee0) },        /* EYE_VIOLET */
    { RGBX(0xd95f76), RGBX(0xd95f76) },        /* EYE_ROSE */
    { RGBX(0xf48fb1), RGBX(0xf48fb1) },        /* EYE_PINK */
    { RGBX(0x74b9ec), RGBX(0xe2b93b) },        /* EYE_ODD_BLUE_GOLD */
    { RGBX(0x4aa868), RGBX(0x74b9ec) }         /* EYE_ODD_GREEN_BLUE */
};

typedef struct { uint32_t frame, accent, tint; } GlassesColorSpec;
static const GlassesColorSpec GLASSES_COLORS[GCOL_COUNT] = {
    { RGBX(0x222329), RGBX(0x3a3c46), RGBX(0x0b0c10) }, /* GCOL_BLACK */
    { RGBX(0x525762), RGBX(0x767d8a), RGBX(0x16181e) }, /* GCOL_GUNMETAL */
    { RGBX(0xc8ced8), RGBX(0xe6ebf2), RGBX(0x1c222a) }, /* GCOL_SILVER */
    { RGBX(0xd8b25a), RGBX(0xf2d282), RGBX(0x221b10) }, /* GCOL_GOLD */
    { RGBX(0xd69288), RGBX(0xefb4aa), RGBX(0x241616) }, /* GCOL_ROSE_GOLD */
    { RGBX(0x734424), RGBX(0xc27f42), RGBX(0x24160e) }, /* GCOL_TORTOISE */
    { RGBX(0x4d3426), RGBX(0x73523e), RGBX(0x1e140e) }, /* GCOL_BROWN */
    { RGBX(0x2a5496), RGBX(0x4e7bc2), RGBX(0x0f192b) }, /* GCOL_BLUE */
    { RGBX(0x64ace6), RGBX(0x98cefa), RGBX(0x132436) }, /* GCOL_SKY */
    { RGBX(0xe486a0), RGBX(0xf7b2c6), RGBX(0x2b151d) }, /* GCOL_PINK */
    { RGBX(0xc63a46), RGBX(0xe86470), RGBX(0x291013) }, /* GCOL_RED */
    { RGBX(0x4eb096), RGBX(0x7fd4bd), RGBX(0x112822) }, /* GCOL_MINT */
    { RGBX(0xefeee8), RGBX(0xd4d2c9), RGBX(0x222328) }  /* GCOL_WHITE */
};

void miso_coat_swatch(int coat, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind) {
    if (coat < 0 || coat >= COAT_COUNT) coat = 0;
    const CoatSpec *c = &COATS[coat];
    if (coat == COAT_BLACK_GREEN || coat == COAT_BLACK_BLUE || coat == COAT_BLACK_GOLD) {
        *kind = 3; *c1 = c->fur; *c2 = c->eye; *c3 = c->fur;
    } else if (c->pattern & PAT_CALICO) {
        *kind = 2; *c1 = c->fur; *c2 = c->patch_a; *c3 = c->patch_b;
    } else if (coat == COAT_SIAMESE || coat == COAT_RAGDOLL) {
        *kind = 1; *c1 = c->fur; *c2 = c->mask; *c3 = c->fur;
    } else if (coat == COAT_TUXEDO || coat == COAT_TUXEDO_BIB || coat == COAT_GRAY_WHITE ||
               coat == COAT_ORANGE_WHITE || coat == COAT_SILVER || coat == COAT_PINK_WHITE ||
               (c->pattern & PAT_BICOLOR)) {
        *kind = 1; *c1 = c->fur; *c2 = c->patch; *c3 = c->fur;
    } else if (c->pattern & (PAT_TABBY | PAT_SPOTTED)) {
        *kind = 1; *c1 = c->fur; *c2 = c->stripe; *c3 = c->fur;
    } else {
        *kind = 0; *c1 = c->fur; *c2 = c->fur; *c3 = c->fur;
    }
}

void miso_eye_swatch(int eye_color, int active_coat, uint32_t *left, uint32_t *right) {
    if (active_coat < 0 || active_coat >= COAT_COUNT) active_coat = 0;
    if (eye_color <= 0 || eye_color >= EYE_COUNT) {
        *left = COATS[active_coat].eye;
        *right = COATS[active_coat].eye2;
        return;
    }
    *left = EYE_SPECS[eye_color].left;
    *right = EYE_SPECS[eye_color].right;
}

void miso_glasses_swatch(int glasses_color, uint32_t *c1, uint32_t *c2) {
    if (glasses_color < 0 || glasses_color >= GCOL_COUNT) glasses_color = 0;
    *c1 = GLASSES_COLORS[glasses_color].frame;
    *c2 = GLASSES_COLORS[glasses_color].accent;
}

void miso_hat_swatch(int style, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind) {
    static const struct { int kind; uint32_t c1, c2, c3; } tbl[HAT_COUNT] = {
        { 0, 0xFF3A3A40u, 0xFF3A3A40u, 0xFF3A3A40u }, /* HAT_NONE */
        { 1, 0xFFCC2424u, 0xFFF6F4EEu, 0xFFCC2424u }, /* HAT_SANTA */
        { 2, 0xFF227B3Eu, 0xFFCC2424u, 0xFFEAB834u }, /* HAT_ELF */
        { 2, 0xFF8C5630u, 0xFFB02222u, 0xFFDC1E1Eu }, /* HAT_REINDEER */
        { 1, 0xFF96C8E8u, 0xFFF6F7FAu, 0xFF96C8E8u }  /* HAT_BEANIE */
    };
    if (style < 0 || style >= HAT_COUNT) style = 0;
    *kind = tbl[style].kind;
    *c1 = tbl[style].c1;
    *c2 = tbl[style].c2;
    *c3 = tbl[style].c3;
}

void miso_scarf_swatch(int style, uint32_t *c1, uint32_t *c2, uint32_t *c3, int *kind) {
    static const struct { int kind; uint32_t c1, c2, c3; } tbl[SCARF_COUNT] = {
        { 0, 0xFF3A3A40u, 0xFF3A3A40u, 0xFF3A3A40u }, /* SCARF_NONE */
        { 1, 0xFFCC2424u, 0xFFF6F4EEu, 0xFFCC2424u }, /* SCARF_SANTA */
        { 1, 0xFF227B3Eu, 0xFFCC2424u, 0xFF227B3Eu }, /* SCARF_ELF */
        { 2, 0xFF247D40u, 0xFFD02828u, 0xFFF6F4EEu }, /* SCARF_REINDEER */
        { 1, 0xFF96C8E8u, 0xFFF6F7FAu, 0xFF96C8E8u }  /* SCARF_FROSTY */
    };
    if (style < 0 || style >= SCARF_COUNT) style = 0;
    *kind = tbl[style].kind;
    *c1 = tbl[style].c1;
    *c2 = tbl[style].c2;
    *c3 = tbl[style].c3;
}

/* --- Cached buffers & textures --- */
static struct {
    int rw, rh, band_h;
    uint32_t *color;
    uint16_t *depth;
    int out_w, out_h;
    uint8_t *alpha_copy;
    int cached_coat;
    uint32_t body_tex[TEX_SIZE * TEX_SIZE];
    uint32_t head_tex[TEX_SIZE * TEX_SIZE];
    Vert verts[MAX_VERTICES];
    uint16_t indices[MAX_INDICES];
    int vcount;
    int icount;
    ScreenVert *rec_verts;
    int rec_vcount, rec_vcap;
    uint16_t *rec_indices;
    int rec_icount, rec_icap;
    DrawBatch *batches;
    int batch_count, batch_cap;
    uint32_t frame_id;
    struct {
        wchar_t text[MISO_SPEECH_MAX];
        int font_px;
        int tight;
        int w, h;
        uint8_t *alpha;
        uint32_t last_frame;
    } glyph_cache[GLYPH_CACHE_MAX];
    int glyph_count;
    int glyph_next;
} g = { .cached_coat = -1 };

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float smoothstepf(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static uint32_t lerp_col(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    unsigned it = (unsigned)(t * 256.0f + 0.5f);
    unsigned ia = 256u - it;
    unsigned r = ((((a >> 16) & 255u) * ia) + (((b >> 16) & 255u) * it) + 128u) >> 8;
    unsigned gr = ((((a >> 8) & 255u) * ia) + (((b >> 8) & 255u) * it) + 128u) >> 8;
    unsigned bl = (((a & 255u) * ia) + ((b & 255u) * it) + 128u) >> 8;
    return 0xFF000000u | (r << 16) | (gr << 8) | bl;
}

static uint32_t scale_col(uint32_t c, float f) {
    unsigned r = (unsigned)clampf((float)((c >> 16) & 255u) * f, 0.0f, 255.0f);
    unsigned gr = (unsigned)clampf((float)((c >> 8) & 255u) * f, 0.0f, 255.0f);
    unsigned bl = (unsigned)clampf((float)(c & 255u) * f, 0.0f, 255.0f);
    return 0xFF000000u | (r << 16) | (gr << 8) | bl;
}

static Vec3 v3(float x, float y, float z) { return (Vec3){ x, y, z }; }
static Vec3 v3_add(Vec3 a, Vec3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static Vec3 v3_sub(Vec3 a, Vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 v3_mul(Vec3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static float v3_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 v3_cross(Vec3 a, Vec3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static Vec3 v3_norm(Vec3 a) {
    float l = sqrtf(v3_dot(a, a));
    return l > 1e-6f ? v3_mul(a, 1.0f / l) : v3(0, 1, 0);
}
static Vec3 v3_lerp(Vec3 a, Vec3 b, float t) {
    return v3(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t));
}

static Mat4 mat4_identity(void) {
    Mat4 m = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};
    return m;
}

static Mat4 mat4_mul(Mat4 a, Mat4 b) {
    Mat4 r = {{0}};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            r.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return r;
}

static Mat4 mat4_translate(float x, float y, float z) {
    Mat4 m = mat4_identity();
    m.m[12] = x; m.m[13] = y; m.m[14] = z;
    return m;
}

static Mat4 mat4_scale(float x, float y, float z) {
    Mat4 m = mat4_identity();
    m.m[0] = x; m.m[5] = y; m.m[10] = z;
    return m;
}

static Mat4 mat4_rot_xyz(float rx, float ry, float rz) {
    float cx = cosf(rx), sx = sinf(rx);
    float cy = cosf(ry), sy = sinf(ry);
    float cz = cosf(rz), sz = sinf(rz);
    Mat4 m = mat4_identity();
    m.m[0] = cy * cz;
    m.m[4] = -cy * sz;
    m.m[8] = sy;
    m.m[1] = cx * sz + sx * sy * cz;
    m.m[5] = cx * cz - sx * sy * sz;
    m.m[9] = -sx * cy;
    m.m[2] = sx * sz - cx * sy * cz;
    m.m[6] = sx * cz + cx * sy * sz;
    m.m[10] = cx * cy;
    return m;
}

static Vec3 mat4_pt(const Mat4 *m, Vec3 p) {
    return v3(
        m->m[0] * p.x + m->m[4] * p.y + m->m[8]  * p.z + m->m[12],
        m->m[1] * p.x + m->m[5] * p.y + m->m[9]  * p.z + m->m[13],
        m->m[2] * p.x + m->m[6] * p.y + m->m[10] * p.z + m->m[14]
    );
}

typedef struct { float x, y; } Pt2;

static float eval_spline(const Pt2 *pts, int n, float x_query) {
    if (x_query <= pts[0].x) return pts[0].y;
    if (x_query >= pts[n - 1].x) return pts[n - 1].y;
    int seg = 0;
    while (seg < n - 2 && pts[seg + 1].x < x_query) seg++;
    Pt2 p0 = pts[seg > 0 ? seg - 1 : 0];
    Pt2 p1 = pts[seg];
    Pt2 p2 = pts[seg + 1];
    Pt2 p3 = pts[seg + 2 < n ? seg + 2 : n - 1];
    float lo = 0.0f, hi = 1.0f;
    for (int it = 0; it < 12; ++it) {
        float t = 0.5f * (lo + hi);
        float t2 = t * t, t3 = t2 * t;
        float vx = 0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * t +
            (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 +
            (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
        if (vx < x_query) lo = t; else hi = t;
    }
    float t = 0.5f * (lo + hi);
    float t2 = t * t, t3 = t2 * t;
    return 0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * t +
        (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 +
        (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
}

static float body_rx(float y) {
    static const Pt2 pts[] = {
        {0.00f, 0.86f}, {0.07f, 0.90f}, {0.30f, 1.00f}, {0.62f, 1.03f},
        {0.95f, 0.93f}, {1.30f, 0.75f}, {1.60f, 0.58f}, {1.85f, 0.47f},
        {2.02f, 0.41f}, {2.50f, 0.37f}
    };
    return eval_spline(pts, 10, y);
}

static float body_zf(float y) {
    static const Pt2 pts[] = {
        {0.00f, 0.40f}, {0.07f, 0.43f}, {0.30f, 0.50f}, {0.60f, 0.54f},
        {0.95f, 0.52f}, {1.30f, 0.48f}, {1.60f, 0.46f}, {1.90f, 0.42f},
        {2.02f, 0.40f}, {2.50f, 0.36f}
    };
    return eval_spline(pts, 10, y);
}

static float body_zb(float y) {
    static const Pt2 pts[] = {
        {0.00f, -1.14f}, {0.07f, -1.19f}, {0.30f, -1.32f}, {0.60f, -1.38f},
        {0.95f, -1.24f}, {1.30f, -1.00f}, {1.60f, -0.76f}, {1.90f, -0.56f},
        {2.02f, -0.50f}, {2.50f, -0.44f}
    };
    return eval_spline(pts, 10, y);
}

static float ear_r(float y) {
    static const Pt2 pts[] = {
        {0.00f, 0.30f}, {0.12f, 0.285f}, {0.32f, 0.22f},
        {0.48f, 0.13f}, {0.56f, 0.062f}, {0.588f, 0.0f}
    };
    return eval_spline(pts, 6, y);
}

/* --- Procedural coat textures --- */
static void paint_ellipse(uint32_t *tex, float uc, float vc, float ru, float rv, float rot, uint32_t col) {
    float ca = cosf(rot), sa = sinf(rot);
    for (int py = 0; py < TEX_SIZE; ++py) {
        float v = 1.0f - ((float)py + 0.5f) / (float)TEX_SIZE;
        float dv = v - vc;
        if (fabsf(dv) > (ru > rv ? ru : rv) * 1.1f) continue;
        for (int px = 0; px < TEX_SIZE; ++px) {
            float u = ((float)px + 0.5f) / (float)TEX_SIZE;
            for (int wrap = -1; wrap <= 1; ++wrap) {
                float du = (u - (uc + (float)wrap));
                float rx = du * ca - dv * sa;
                float ry = du * sa + dv * ca;
                if ((rx * rx) / (ru * ru) + (ry * ry) / (rv * rv) <= 1.0f) {
                    tex[py * TEX_SIZE + px] = col;
                    break;
                }
            }
        }
    }
}

static void paint_soft_ellipse(uint32_t *tex, float uc, float vc, float ru, float rv, float edge, uint32_t col) {
    for (int py = 0; py < TEX_SIZE; ++py) {
        float v = 1.0f - ((float)py + 0.5f) / (float)TEX_SIZE;
        float dv = (v - vc) / rv;
        if (fabsf(dv) > 1.05f) continue;
        for (int px = 0; px < TEX_SIZE; ++px) {
            float u = ((float)px + 0.5f) / (float)TEX_SIZE;
            for (int wrap = -1; wrap <= 1; ++wrap) {
                float du = (u - (uc + (float)wrap)) / ru;
                float r = hypotf(du, dv);
                if (r < 1.0f) {
                    float blend = 1.0f - smoothstepf(edge, 1.0f, r);
                    tex[py * TEX_SIZE + px] = lerp_col(tex[py * TEX_SIZE + px], col, blend);
                    break;
                }
            }
        }
    }
}

static void paint_stripe(uint32_t *tex, float u0, float v0, float u1, float v1, float w, uint32_t col) {
    for (int py = 0; py < TEX_SIZE; ++py) {
        float v = 1.0f - ((float)py + 0.5f) / (float)TEX_SIZE;
        for (int px = 0; px < TEX_SIZE; ++px) {
            float u = ((float)px + 0.5f) / (float)TEX_SIZE;
            for (int wrap = -1; wrap <= 1; ++wrap) {
                float ax = u0 + (float)wrap, ay = v0;
                float bx = u1 + (float)wrap, by = v1;
                float abx = bx - ax, aby = by - ay;
                float len2 = abx * abx + aby * aby;
                if (len2 < 1e-8f) continue;
                float t = ((u - ax) * abx + (v - ay) * aby) / len2;
                if (t < 0.0f || t > 1.0f) continue;
                float cx = ax + abx * t, cy = ay + aby * t;
                float dist = hypotf(u - cx, v - cy);
                float half_w = w * sinf(t * PI_F);
                if (dist <= half_w) {
                    tex[py * TEX_SIZE + px] = col;
                    break;
                }
            }
        }
    }
}

static void paint_bicolor_muzzle(uint32_t *tex, uint32_t col) {
    /* Inverted-V white muzzle & chin blaze centered at front u = 0.25 */
    for (int py = 0; py < TEX_SIZE; ++py) {
        float v = 1.0f - ((float)py + 0.5f) / (float)TEX_SIZE;
        if (v > 0.65f) continue;
        float t = clampf((0.62f - v) / 0.55f, 0.0f, 1.0f);
        float half_u = lerpf(0.015f, 0.16f, powf(t, 0.72f));
        for (int px = 0; px < TEX_SIZE; ++px) {
            float u = ((float)px + 0.5f) / (float)TEX_SIZE;
            float du = fabsf(u - 0.25f);
            if (du < half_u) {
                float edge = 1.0f - smoothstepf(half_u * 0.75f, half_u, du);
                float v_fade = v > 0.54f ? (1.0f - smoothstepf(0.54f, 0.65f, v)) : 1.0f;
                tex[py * TEX_SIZE + px] = lerp_col(tex[py * TEX_SIZE + px], col, edge * v_fade);
            }
        }
    }
}

static void ensure_coat_textures(int coat_idx) {
    if (g.cached_coat == coat_idx) return;
    g.cached_coat = coat_idx;
    const CoatSpec *c = &COATS[coat_idx];

    for (int i = 0; i < TEX_SIZE * TEX_SIZE; ++i) {
        g.body_tex[i] = c->fur;
        g.head_tex[i] = c->fur;
    }

    if (c->pattern & PAT_TABBY) {
        static const float stripes[][3] = {
            {0.20f, 0.17f, 0.05f}, {0.285f, 0.10f, 0.03f}, {0.37f, 0.19f, 0.06f},
            {0.455f, 0.12f, 0.035f}, {0.54f, 0.16f, 0.05f}, {0.62f, 0.09f, 0.03f}
        };
        for (int i = 0; i < 6; ++i) {
            float y = stripes[i][0], du = stripes[i][1], dv = stripes[i][2];
            paint_stripe(g.body_tex, 0.86f, y + 0.02f, 0.86f + du + 0.12f, y - dv, 0.02f, c->stripe);
            paint_stripe(g.body_tex, 0.64f, y + 0.02f, 0.64f - du - 0.12f, y - dv, 0.02f, c->stripe);
        }
        paint_stripe(g.body_tex, 0.75f, 0.12f, 0.75f, 0.70f, 0.02f, c->stripe);
        paint_stripe(g.head_tex, 0.75f, 0.35f, 0.75f, 0.85f, 0.022f, c->stripe);
        paint_stripe(g.head_tex, 0.68f, 0.45f, 0.62f, 0.72f, 0.016f, c->stripe);
        paint_stripe(g.head_tex, 0.82f, 0.45f, 0.88f, 0.72f, 0.016f, c->stripe);
    }
    if (c->pattern & PAT_SPOTTED) {
        static const float spots[][4] = {
            {0.05f, 0.25f, 0.042f, 0.055f}, {0.12f, 0.42f, 0.038f, 0.048f},
            {0.40f, 0.34f, 0.042f, 0.052f}, {0.47f, 0.22f, 0.038f, 0.050f},
            {0.02f, 0.56f, 0.035f, 0.045f}, {0.48f, 0.54f, 0.036f, 0.045f},
            {0.92f, 0.30f, 0.045f, 0.055f}, {0.58f, 0.30f, 0.045f, 0.055f},
            {0.85f, 0.48f, 0.040f, 0.050f}, {0.65f, 0.48f, 0.040f, 0.050f}
        };
        for (int i = 0; i < 10; ++i) {
            paint_ellipse(g.body_tex, spots[i][0], spots[i][1], spots[i][2], spots[i][3], 0.2f, c->stripe);
            paint_ellipse(g.body_tex, spots[i][0], spots[i][1], spots[i][2] * 0.48f, spots[i][3] * 0.48f, 0.2f, lerp_col(c->fur, c->stripe, 0.45f));
        }
    }
    if (c->pattern & PAT_CALICO) {
        paint_ellipse(g.body_tex, 0.04f, 0.42f, 0.15f, 0.20f, 0.0f, c->patch_a);
        paint_ellipse(g.body_tex, 0.56f, 0.22f, 0.13f, 0.13f, 0.0f, c->patch_b);
        paint_ellipse(g.body_tex, 0.78f, 0.50f, 0.16f, 0.22f, 0.0f, c->patch_b);
        paint_ellipse(g.body_tex, 0.50f, 0.56f, 0.10f, 0.12f, 0.0f, c->patch_a);
        paint_ellipse(g.head_tex, 0.11f, 0.70f, 0.13f, 0.24f, 0.3f, c->patch_a);
        paint_ellipse(g.head_tex, 0.42f, 0.72f, 0.11f, 0.22f, -0.3f, c->patch_b);
        paint_ellipse(g.head_tex, 0.75f, 0.50f, 0.20f, 0.30f, 0.0f, c->patch_b);
    }
    if (c->pattern & PAT_POINTS) {
        paint_soft_ellipse(g.head_tex, 0.25f, 0.465f, 0.18f, 0.24f, 0.62f, c->mask);
    }
    if (c->pattern & PAT_BICOLOR) {
        paint_soft_ellipse(g.body_tex, 0.25f, 0.42f, 0.15f, 0.40f, 0.78f, c->patch);
        paint_bicolor_muzzle(g.head_tex, c->patch);
    }
}

/* --- Software 3D Rasterizer --- */
static struct {
    Vec3 cam_pos;
    Vec3 cam_right;
    Vec3 cam_up;
    Vec3 cam_fwd;
    float half_h;
    float aspect;
} cam;

static void setup_camera(float spin, int rw, int rh, int has_hat) {
    Vec3 target = v3(0.0f, has_hat ? 1.48f : 1.38f, 0.45f);
    cam.cam_pos = v3(
        sinf(spin) * 9.2f,
        4.55f,
        cosf(spin) * 9.2f + (1.0f - cosf(spin)) * 0.45f
    );
    cam.aspect = (float)rw / (float)rh;
    float fov_deg = cam.aspect < 1.0f ? (has_hat ? 39.5f : 38.0f) : (has_hat ? 32.5f : 31.0f);
    cam.half_h = tanf(fov_deg * PI_F / 360.0f);
    cam.cam_fwd = v3_norm(v3_sub(target, cam.cam_pos));
    cam.cam_right = v3_norm(v3_cross(cam.cam_fwd, v3(0, 1, 0)));
    cam.cam_up = v3_cross(cam.cam_right, cam.cam_fwd);
}

static int project_point(Vec3 wp, float *sx, float *sy, float *sz, float *inv_w) {
    Vec3 d = v3_sub(wp, cam.cam_pos);
    float vx = v3_dot(d, cam.cam_right);
    float vy = v3_dot(d, cam.cam_up);
    float vz = v3_dot(d, cam.cam_fwd);
    if (vz < 0.1f) vz = 0.1f;
    float nx = vx / (vz * cam.half_h * cam.aspect);
    float ny = vy / (vz * cam.half_h);
    *sx = (nx * 0.5f + 0.5f) * (float)g.rw;
    *sy = (0.5f - ny * 0.5f) * (float)g.rh;
    *sz = vz;
    *inv_w = 1.0f / vz;
    return 1;
}

static uint32_t sample_tex(const uint32_t *tex, float u, float v) {
    u = u - floorf(u);
    v = clampf(v, 0.0f, 0.999f);
    float fx = u * (float)(TEX_SIZE - 1);
    float fy = (1.0f - v) * (float)(TEX_SIZE - 1);
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = (x0 + 1) & (TEX_SIZE - 1);
    int y1 = y0 + 1 < TEX_SIZE ? y0 + 1 : TEX_SIZE - 1;
    unsigned tx = (unsigned)((fx - (float)x0) * 256.0f);
    unsigned ty = (unsigned)((fy - (float)y0) * 256.0f);
    uint32_t c00 = tex[y0 * TEX_SIZE + x0], c10 = tex[y0 * TEX_SIZE + x1];
    uint32_t c01 = tex[y1 * TEX_SIZE + x0], c11 = tex[y1 * TEX_SIZE + x1];
    unsigned w00 = (256u - tx) * (256u - ty);
    unsigned w10 = tx * (256u - ty);
    unsigned w01 = (256u - tx) * ty;
    unsigned w11 = tx * ty;
    unsigned r = ((((c00 >> 16) & 255u) * w00 + ((c10 >> 16) & 255u) * w10 +
                   ((c01 >> 16) & 255u) * w01 + ((c11 >> 16) & 255u) * w11) + 32768u) >> 16;
    unsigned gr = ((((c00 >> 8) & 255u) * w00 + ((c10 >> 8) & 255u) * w10 +
                    ((c01 >> 8) & 255u) * w01 + ((c11 >> 8) & 255u) * w11) + 32768u) >> 16;
    unsigned bl = (((c00 & 255u) * w00 + (c10 & 255u) * w10 +
                    (c01 & 255u) * w01 + (c11 & 255u) * w11) + 32768u) >> 16;
    return 0xFF000000u | (r << 16) | (gr << 8) | bl;
}

static int rec_ensure(int add_v, int add_i) {
    if (g.rec_vcount + add_v > g.rec_vcap) {
        int nc = g.rec_vcap ? g.rec_vcap * 2 : 4096;
        while (nc < g.rec_vcount + add_v) nc *= 2;
        ScreenVert *nv = (ScreenVert *)realloc(g.rec_verts, (size_t)nc * sizeof(ScreenVert));
        if (!nv) return 0;
        g.rec_verts = nv;
        g.rec_vcap = nc;
    }
    if (g.rec_icount + add_i > g.rec_icap) {
        int nc = g.rec_icap ? g.rec_icap * 2 : 12288;
        while (nc < g.rec_icount + add_i) nc *= 2;
        uint16_t *ni = (uint16_t *)realloc(g.rec_indices, (size_t)nc * sizeof(uint16_t));
        if (!ni) return 0;
        g.rec_indices = ni;
        g.rec_icap = nc;
    }
    if (g.batch_count + 1 > g.batch_cap) {
        int nc = g.batch_cap ? g.batch_cap * 2 : 256;
        DrawBatch *nb = (DrawBatch *)realloc(g.batches, (size_t)nc * sizeof(DrawBatch));
        if (!nb) return 0;
        g.batches = nb;
        g.batch_cap = nc;
    }
    return 1;
}

static void record_batch(const Mat4 *xf, int cull, float z_bias, const uint32_t *tex,
                         const uint8_t *alpha_tex, int aw, int ah, uint32_t ink_col,
                         int use_vcol, float blend_alpha) {
    if (g.vcount <= 0 || g.icount <= 0) return;
    if (!rec_ensure(g.vcount, g.icount)) return;

    int v_base = g.rec_vcount;
    ScreenVert *sv_base = g.rec_verts + v_base;
    for (int i = 0; i < g.vcount; ++i) {
        Vec3 wp = mat4_pt(xf, g.verts[i].p);
        ScreenVert *sv = &sv_base[i];
        project_point(wp, &sv->sx, &sv->sy, &sv->sz, &sv->inv_w);
        sv->sz = (sv->sz - DEPTH_Z_MIN) * DEPTH_Z_SCALE;
        sv->u = g.verts[i].u;
        sv->v = g.verts[i].v;
        sv->col = g.verts[i].col;
    }

    int rw = g.rw, rh = g.rh;
    int i_base = g.rec_icount;
    int i_out = i_base;
    int b_miny = rh, b_maxy = -1;

    for (int i = 0; i < g.icount; i += 3) {
        uint16_t ia = g.indices[i], ib = g.indices[i + 1], ic = g.indices[i + 2];
        const ScreenVert *a = &sv_base[ia];
        const ScreenVert *b = &sv_base[ib];
        const ScreenVert *c = &sv_base[ic];

        float area = (b->sx - a->sx) * (c->sy - a->sy) - (b->sy - a->sy) * (c->sx - a->sx);
        if (fabsf(area) < 1e-4f) continue;
        if (cull == CULL_BACK && area > 0.0f) continue;
        if (cull == CULL_FRONT && area < 0.0f) continue;
        if (area > 0.0f) {
            uint16_t ti = ib; ib = ic; ic = ti;
            const ScreenVert *ts = b; b = c; c = ts;
        }

        float min_xf = a->sx < b->sx ? a->sx : b->sx; if (c->sx < min_xf) min_xf = c->sx;
        float max_xf = a->sx > b->sx ? a->sx : b->sx; if (c->sx > max_xf) max_xf = c->sx;
        float min_yf = a->sy < b->sy ? a->sy : b->sy; if (c->sy < min_yf) min_yf = c->sy;
        float max_yf = a->sy > b->sy ? a->sy : b->sy; if (c->sy > max_yf) max_yf = c->sy;

        int x0 = (int)floorf(min_xf); if (x0 < 0) x0 = 0;
        int x1 = (int)ceilf(max_xf);  if (x1 >= rw) x1 = rw - 1;
        int y0 = (int)floorf(min_yf); if (y0 < 0) y0 = 0;
        int y1 = (int)ceilf(max_yf);  if (y1 >= rh) y1 = rh - 1;
        if (x0 > x1 || y0 > y1) continue;

        g.rec_indices[i_out++] = ia;
        g.rec_indices[i_out++] = ib;
        g.rec_indices[i_out++] = ic;
        if (y0 < b_miny) b_miny = y0;
        if (y1 > b_maxy) b_maxy = y1;
    }

    if (i_out == i_base) return;
    DrawBatch *batch = &g.batches[g.batch_count++];
    batch->v_base = v_base;
    batch->i_base = i_base;
    batch->icount = i_out - i_base;
    batch->min_y = b_miny;
    batch->max_y = b_maxy;
    batch->tex = tex;
    batch->alpha_tex = alpha_tex;
    batch->aw = aw;
    batch->ah = ah;
    batch->ink_col = ink_col;
    batch->qz_shift = -z_bias * 0.015f * DEPTH_Z_SCALE;
    batch->blend_alpha = blend_alpha;
    batch->use_vcol = use_vcol;
    g.rec_vcount += g.vcount;
    g.rec_icount = i_out;
}

static void raster_batch_band(const DrawBatch *batch, int rw, int sy0, int sy1) {
    const ScreenVert *sv = g.rec_verts + batch->v_base;
    const uint16_t *idx = g.rec_indices + batch->i_base;
    const uint32_t *tex = batch->tex;
    const uint8_t *alpha_tex = batch->alpha_tex;
    int aw = batch->aw, ah = batch->ah;
    uint32_t ink_col = batch->ink_col;
    float qz_shift = batch->qz_shift;
    float blend_alpha = batch->blend_alpha;
    int use_vcol = batch->use_vcol;
    int is_translucent = blend_alpha < 0.999f;

    for (int i = 0; i < batch->icount; i += 3) {
        const ScreenVert *a = &sv[idx[i]];
        const ScreenVert *b = &sv[idx[i + 1]];
        const ScreenVert *c = &sv[idx[i + 2]];

        float min_yf = a->sy < b->sy ? a->sy : b->sy; if (c->sy < min_yf) min_yf = c->sy;
        float max_yf = a->sy > b->sy ? a->sy : b->sy; if (c->sy > max_yf) max_yf = c->sy;
        int y0 = (int)floorf(min_yf); if (y0 < sy0) y0 = sy0;
        int y1 = (int)ceilf(max_yf);  if (y1 > sy1) y1 = sy1;
        if (y0 > y1) continue;

        float min_xf = a->sx < b->sx ? a->sx : b->sx; if (c->sx < min_xf) min_xf = c->sx;
        float max_xf = a->sx > b->sx ? a->sx : b->sx; if (c->sx > max_xf) max_xf = c->sx;
        int x0 = (int)floorf(min_xf); if (x0 < 0) x0 = 0;
        int x1 = (int)ceilf(max_xf);  if (x1 >= rw) x1 = rw - 1;
        if (x0 > x1) continue;

        float area = (b->sx - a->sx) * (c->sy - a->sy) - (b->sy - a->sy) * (c->sx - a->sx);
        if (area >= -1e-5f) continue;
        float inv_area = -1.0f / area;

        float e0_dx = c->sy - b->sy;
        float e1_dx = a->sy - c->sy;
        float e2_dx = b->sy - a->sy;
        uint32_t flat_col = a->col;

        for (int y = y0; y <= y1; ++y) {
            float py = (float)y + 0.5f;
            float px0 = (float)x0 + 0.5f;
            float w0_row = (px0 - b->sx) * (c->sy - b->sy) - (py - b->sy) * (c->sx - b->sx);
            float w1_row = (px0 - c->sx) * (a->sy - c->sy) - (py - c->sy) * (a->sx - c->sx);
            float w2_row = (px0 - a->sx) * (b->sy - a->sy) - (py - a->sy) * (b->sx - a->sx);
            uint32_t *crow = g.color + (y - sy0) * rw;
            uint16_t *zrow = g.depth + (y - sy0) * rw;

            for (int x = x0; x <= x1; ++x) {
                if (w0_row >= 0.0f && w1_row >= 0.0f && w2_row >= 0.0f) {
                    float b0 = w0_row * inv_area;
                    float b1 = w1_row * inv_area;
                    float b2 = 1.0f - b0 - b1;
                    int qzi = (int)(b0 * a->sz + b1 * b->sz + b2 * c->sz + qz_shift);
                    uint16_t qz = (uint16_t)(qzi < 0 ? 0 : (qzi > 65534 ? 65534 : qzi));
                    if (qz < zrow[x]) {
                        if (alpha_tex) {
                            float iw = b0 * a->inv_w + b1 * b->inv_w + b2 * c->inv_w;
                            float u = (b0 * a->u * a->inv_w + b1 * b->u * b->inv_w + b2 * c->u * c->inv_w) / iw;
                            float v = (b0 * a->v * a->inv_w + b1 * b->v * b->inv_w + b2 * c->v * c->inv_w) / iw;
                            if (aw >= 2 && ah >= 2 && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
                                float fu = u * (float)(aw - 1);
                                float fv = v * (float)(ah - 1);
                                int tx0 = (int)fu, ty0 = (int)fv;
                                int tx1 = tx0 + 1 < aw ? tx0 + 1 : aw - 1;
                                int ty1 = ty0 + 1 < ah ? ty0 + 1 : ah - 1;
                                float fx = fu - (float)tx0, fy = fv - (float)ty0;
                                float a0 = lerpf((float)alpha_tex[ty0 * aw + tx0], (float)alpha_tex[ty0 * aw + tx1], fx);
                                float a1 = lerpf((float)alpha_tex[ty1 * aw + tx0], (float)alpha_tex[ty1 * aw + tx1], fx);
                                float ga = lerpf(a0, a1, fy);
                                if (ga > 10.0f) {
                                    zrow[x] = qz;
                                    crow[x] = lerp_col(crow[x], ink_col, ga / 255.0f);
                                }
                            } else if (aw == 1 && ah == 1 && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
                                unsigned ga = alpha_tex[0];
                                if (ga > 10) {
                                    zrow[x] = qz;
                                    crow[x] = lerp_col(crow[x], ink_col, (float)ga / 255.0f);
                                }
                            }
                        } else {
                            uint32_t src_col = flat_col;
                            if (tex) {
                                float iw = b0 * a->inv_w + b1 * b->inv_w + b2 * c->inv_w;
                                float u = (b0 * a->u * a->inv_w + b1 * b->u * b->inv_w + b2 * c->u * c->inv_w) / iw;
                                float v = (b0 * a->v * a->inv_w + b1 * b->v * b->inv_w + b2 * c->v * c->inv_w) / iw;
                                src_col = sample_tex(tex, u, v);
                            } else if (use_vcol) {
                                unsigned r = (unsigned)(b0 * ((a->col >> 16) & 255u) + b1 * ((b->col >> 16) & 255u) + b2 * ((c->col >> 16) & 255u));
                                unsigned gr = (unsigned)(b0 * ((a->col >> 8) & 255u) + b1 * ((b->col >> 8) & 255u) + b2 * ((c->col >> 8) & 255u));
                                unsigned bl = (unsigned)(b0 * (a->col & 255u) + b1 * (b->col & 255u) + b2 * (c->col & 255u));
                                src_col = 0xFF000000u | (r << 16) | (gr << 8) | bl;
                            }
                            if (is_translucent) {
                                if (crow[x] != 0) crow[x] = lerp_col(crow[x], src_col, blend_alpha);
                            } else {
                                zrow[x] = qz;
                                crow[x] = src_col;
                            }
                        }
                    }
                }
                w0_row += e0_dx;
                w1_row += e1_dx;
                w2_row += e2_dx;
            }
        }
    }
}

static void draw_mesh_ex(const Mat4 *xf, int cull, float z_bias, const uint32_t *tex, int use_vcol, float blend_alpha) {
    record_batch(xf, cull, z_bias, tex, NULL, 0, 0, 0, use_vcol, blend_alpha);
}

static void draw_mesh(const Mat4 *xf, int cull, float z_bias, const uint32_t *tex, int use_vcol) {
    draw_mesh_ex(xf, cull, z_bias, tex, use_vcol, 1.0f);
}

static void draw_mesh_cap(const Mat4 *xf, int cull, float z_bias, const uint8_t *alpha_tex, int aw, int ah, uint32_t ink_col) {
    record_batch(xf, cull, z_bias, NULL, alpha_tex, aw, ah, ink_col, 0, 1.0f);
}

/* --- Mesh builders --- */
static void mesh_reset(void) { g.vcount = 0; g.icount = 0; }

static int add_v(Vec3 p, float u, float v, uint32_t col) {
    int idx = g.vcount++;
    g.verts[idx] = (Vert){ p, u, v, col };
    return idx;
}

static void add_tri(int a, int b, int c) {
    g.indices[g.icount++] = (uint16_t)a;
    g.indices[g.icount++] = (uint16_t)b;
    g.indices[g.icount++] = (uint16_t)c;
}

static void build_sphere(float r, int segs, int rings, uint32_t col, float phi0, float phi_len, float theta0, float theta_len) {
    mesh_reset();
    for (int j = 0; j <= rings; ++j) {
        float v = 1.0f - (float)j / (float)rings;
        float theta = theta0 + ((float)j / (float)rings) * theta_len;
        float st = sinf(theta), ct = cosf(theta);
        for (int i = 0; i <= segs; ++i) {
            float u = (float)i / (float)segs;
            float phi = phi0 + u * phi_len;
            Vec3 p = v3(-r * st * cosf(phi), r * ct, r * st * sinf(phi));
            add_v(p, u, v, col);
        }
    }
    int row = segs + 1;
    for (int j = 0; j < rings; ++j) {
        for (int i = 0; i < segs; ++i) {
            int p00 = j * row + i, p10 = p00 + 1, p01 = p00 + row, p11 = p01 + 1;
            if (j != 0 || theta0 > 0.001f) add_tri(p00, p01, p10);
            if (j != rings - 1 || theta0 + theta_len < PI_F - 0.001f) add_tri(p10, p01, p11);
        }
    }
}

static void build_box(float w, float h, float d, uint32_t col) {
    mesh_reset();
    float hx = w * 0.5f, hy = h * 0.5f, hz = d * 0.5f;
    static const int faces[6][4] = {
        {0,1,2,3}, {5,4,7,6}, {4,5,1,0}, {3,2,6,7}, {1,5,6,2}, {4,0,3,7}
    };
    Vec3 pts[8] = {
        v3(-hx,-hy, hz), v3( hx,-hy, hz), v3( hx, hy, hz), v3(-hx, hy, hz),
        v3(-hx,-hy,-hz), v3( hx,-hy,-hz), v3( hx, hy,-hz), v3(-hx, hy,-hz)
    };
    for (int f = 0; f < 6; ++f) {
        uint32_t fc = (f == 2 || f == 3) ? col : scale_col(col, 0.90f);
        int base = g.vcount;
        for (int k = 0; k < 4; ++k) add_v(pts[faces[f][k]], 0, 0, fc);
        add_tri(base, base + 1, base + 2);
        add_tri(base, base + 2, base + 3);
    }
}

static void gen_round_ring(float w, float d, float r, float z_off, float *px, float *pz, float *nx, float *nz) {
    float hx = w * 0.5f - r, hz = d * 0.5f - r;
    if (hx < 0.0f) hx = 0.0f;
    if (hz < 0.0f) hz = 0.0f;
    const int cseg = 3;
    float cx[4] = { hx, -hx, -hx, hx };
    float cz[4] = { hz, hz, -hz, -hz };
    float a0[4] = { 0.0f, PI_F * 0.5f, PI_F, PI_F * 1.5f };
    int idx = 0;
    for (int q = 0; q < 4; ++q) {
        for (int k = 0; k <= cseg; ++k) {
            float a = a0[q] + ((float)k / (float)cseg) * (PI_F * 0.5f);
            float ca = cosf(a), sa = sinf(a);
            px[idx] = cx[q] + ca * r;
            pz[idx] = cz[q] + sa * r + z_off;
            if (nx && nz) { nx[idx] = ca; nz[idx] = sa; }
            idx++;
        }
    }
}

static void build_chamfer_slab(float w_bot, float d_bot, float r_bot,
                               float w_top, float d_top, float r_top,
                               float z_off_top, float h, uint32_t top_col, uint32_t side_base) {
    mesh_reset();
    const int npts = 16;
    float bx[16], bz[16], tx[16], tz[16], nx[16], nz[16];
    gen_round_ring(w_bot, d_bot, r_bot, 0.0f, bx, bz, NULL, NULL);
    gen_round_ring(w_top, d_top, r_top, z_off_top, tx, tz, nx, nz);

    int top_c = add_v(v3(0, h, z_off_top), 0.5f, 0.5f, top_col);
    int top_ring = g.vcount;
    for (int i = 0; i < npts; ++i) add_v(v3(tx[i], h, tz[i]), 0, 0, top_col);

    /* Separate skirt vertices with clean directional shading (front light, subtle side/back depth) */
    int side_top = g.vcount;
    for (int i = 0; i < npts; ++i) {
        float dir_f = 0.85f + nz[i] * 0.07f - fabsf(nx[i]) * 0.02f;
        uint32_t sc = scale_col(side_base, dir_f);
        add_v(v3(tx[i], h, tz[i]), 0, 0, sc);
    }
    int side_bot = g.vcount;
    for (int i = 0; i < npts; ++i) {
        float dir_f = 0.78f + nz[i] * 0.07f - fabsf(nx[i]) * 0.02f;
        uint32_t sc = scale_col(side_base, dir_f);
        add_v(v3(bx[i], 0.0f, bz[i]), 0, 0, sc);
    }

    for (int i = 0; i < npts; ++i) {
        int ni = (i + 1) % npts;
        add_tri(top_c, top_ring + ni, top_ring + i);
        add_tri(side_top + i, side_top + ni, side_bot + i);
        add_tri(side_top + ni, side_bot + ni, side_bot + i);
    }
}

/* Front-facing rounded rectangle extruded along Z for sunglasses lenses/frames */
static void build_rounded_lens(float w, float h, float r, float d, uint32_t col) {
    mesh_reset();
    float hx = w * 0.5f - r, hy = h * 0.5f - r;
    const int cseg = 4;
    const int npts = 4 * (cseg + 1);
    float px[20], py[20];
    float cx[4] = { hx, -hx, -hx, hx };
    float cy[4] = { hy, hy, -hy, -hy };
    float a0[4] = { 0.0f, PI_F * 0.5f, PI_F, PI_F * 1.5f };
    int idx = 0;
    for (int q = 0; q < 4; ++q) {
        for (int k = 0; k <= cseg; ++k) {
            float a = a0[q] + ((float)k / (float)cseg) * (PI_F * 0.5f);
            px[idx] = cx[q] + cosf(a) * r;
            py[idx] = cy[q] + sinf(a) * r;
            idx++;
        }
    }
    int fc = add_v(v3(0, 0, d), 0.5f, 0.5f, col);
    int front_ring = g.vcount;
    for (int i = 0; i < npts; ++i) add_v(v3(px[i], py[i], d), 0, 0, col);
    uint32_t side_c = scale_col(col, 0.85f);
    int side_f = g.vcount;
    for (int i = 0; i < npts; ++i) add_v(v3(px[i], py[i], d), 0, 0, side_c);
    int side_b = g.vcount;
    for (int i = 0; i < npts; ++i) add_v(v3(px[i], py[i], 0), 0, 0, side_c);

    for (int i = 0; i < npts; ++i) {
        int ni = (i + 1) % npts;
        add_tri(fc, front_ring + i, front_ring + ni);
        add_tri(side_f + ni, side_f + i, side_b + i);
        add_tri(side_f + ni, side_b + i, side_b + ni);
    }
}

static void eval_body_slice(float y, float neck_w, float shoulder_w, float *out_rx, float *out_rz, float *out_zc) {
    float cap = sqrtf(1.0f - powf(1.0f - (y / 0.12f > 1.0f ? 1.0f : y / 0.12f), 2.0f));
    float sx = (1.0f + (neck_w - 1.0f) * smoothstepf(1.15f, 1.95f, y)) *
               (1.0f + (shoulder_w - 1.0f) * smoothstepf(0.55f, 1.4f, y) * (1.0f - smoothstepf(1.6f, 2.25f, y))) *
               (1.0f + 0.34f * smoothstepf(1.72f, 2.2f, y));
    float sz = 1.0f + (sx / (1.0f + 0.34f * smoothstepf(1.72f, 2.2f, y)) - 1.0f) * 0.3f;
    float dome = 1.0f - 0.8f * smoothstepf(2.17f, 2.46f, y);
    *out_rx = body_rx(y) * sx * cap * dome;
    *out_rz = ((body_zf(y) - body_zb(y)) * 0.5f) * sz * cap * dome;
    *out_zc = (body_zf(y) + body_zb(y)) * 0.5f + 0.1f * (1.0f - dome);
}

static void build_body_mesh(float neck_w, float shoulder_w) {
    mesh_reset();
    const int useg = 40, vseg = 30;
    for (int j = 0; j <= vseg; ++j) {
        float v = (float)j / (float)vseg;
        float y = v * 2.5f;
        float rx, rz, zc;
        eval_body_slice(y, neck_w, shoulder_w, &rx, &rz, &zc);
        for (int i = 0; i <= useg; ++i) {
            float u = (float)i / (float)useg;
            float a = u * PI_F * 2.0f;
            add_v(v3(cosf(a) * rx, y, zc + sinf(a) * rz), u, v, 0xFFFFFFFFu);
        }
    }
    int row = useg + 1;
    for (int j = 0; j < vseg; ++j) {
        for (int i = 0; i < useg; ++i) {
            int p00 = j * row + i, p10 = p00 + 1, p01 = p00 + row, p11 = p01 + 1;
            add_tri(p00, p01, p10);
            add_tri(p10, p01, p11);
        }
    }
}

static void build_ear_outer(uint32_t col) {
    mesh_reset();
    const int segs = 24, rings = 20;
    for (int j = 0; j <= rings; ++j) {
        float y = ((float)j / (float)rings) * 0.588f;
        float r = ear_r(y);
        if (r < 0.0f) r = 0.0f;
        for (int i = 0; i <= segs; ++i) {
            float a = ((float)i / (float)segs) * PI_F * 2.0f;
            add_v(v3(r * sinf(a), y, r * cosf(a) * 0.5f), 0, 0, col);
        }
    }
    int row = segs + 1;
    for (int j = 0; j < rings; ++j) {
        for (int i = 0; i < segs; ++i) {
            int p00 = j * row + i, p10 = p00 + 1, p01 = p00 + row, p11 = p01 + 1;
            add_tri(p00, p01, p10);
            add_tri(p10, p01, p11);
        }
    }
}

static void build_ear_inner(uint32_t col) {
    mesh_reset();
    const int useg = 14, vseg = 18;
    for (int j = 0; j <= vseg; ++j) {
        float v = (float)j / (float)vseg;
        float y = lerpf(0.10f, 0.47f, v);
        float r = ear_r(y);
        float spread = sqrtf(clampf(1.0f - powf(v, 5.0f), 0.0f, 1.0f)) *
                       (0.72f + 0.28f * clampf(v * 6.0f, 0.0f, 1.0f));
        for (int i = 0; i <= useg; ++i) {
            float u = (float)i / (float)useg;
            float a = (u - 0.5f) * 2.0f * 0.72f * spread;
            add_v(v3(r * sinf(a), y, r * cosf(a) * 0.5f + 0.007f), 0, 0, col);
        }
    }
    int row = useg + 1;
    for (int j = 0; j < vseg; ++j) {
        for (int i = 0; i < useg; ++i) {
            int p00 = j * row + i, p10 = p00 + 1, p01 = p00 + row, p11 = p01 + 1;
            add_tri(p00, p01, p10);
            add_tri(p10, p01, p11);
        }
    }
}

static void ellipsoid_offset(float x, float y, float z, float off, Vec3 *out) {
    const float rx = 0.86f, ry = 0.66f, rz = 0.70f;
    float s = 1.0f / sqrtf((x / rx) * (x / rx) + (y / ry) * (y / ry) + (z / rz) * (z / rz));
    x *= s; y *= s; z *= s;
    float nx = x / (rx * rx), ny = y / (ry * ry), nz = z / (rz * rz);
    float nl = sqrtf(nx * nx + ny * ny + nz * nz);
    *out = v3(x + (nx / nl) * off, y + (ny / nl) * off, z + (nz / nl) * off);
}

static void build_head_decal(float cx, float cy, float rx_rad, float ry_rad, float rot, float off, uint32_t col) {
    mesh_reset();
    const int rings = 6, segs = 28;
    const float hx = 0.86f, hy = 0.66f, hz = 0.70f;
    cx = clampf(cx, -0.78f, 0.78f);
    cy = clampf(cy, -0.58f, 0.58f);
    float cz = hz * sqrtf(clampf(1.0f - (cx / hx) * (cx / hx) - (cy / hy) * (cy / hy), 0.03f, 1.0f));
    float tx = 1.0f, txz = -(cx / (hx * hx)) / (cz / (hz * hz));
    float tlx = hypotf(tx, txz); tx /= tlx; txz /= tlx;
    float ty = 1.0f, tyz = -(cy / (hy * hy)) / (cz / (hz * hz));
    float tly = hypotf(ty, tyz); ty /= tly; tyz /= tly;
    float ca = cosf(rot), sa = sinf(rot);

    Vec3 p0;
    ellipsoid_offset(cx, cy, cz, off, &p0);
    add_v(p0, 0, 0, col);

    for (int r = 1; r <= rings; ++r) {
        float rf = (float)r / (float)rings;
        for (int s = 0; s < segs; ++s) {
            float a = ((float)s / (float)segs) * PI_F * 2.0f;
            float dx = cosf(a) * rx_rad * rf;
            float dy = sinf(a) * ry_rad * rf;
            float u = dx * ca - dy * sa;
            float v = dx * sa + dy * ca;
            Vec3 p;
            ellipsoid_offset(cx + tx * u, cy + ty * v, cz + txz * u + tyz * v, off, &p);
            add_v(p, 0, 0, col);
        }
    }
    for (int s = 0; s < segs; ++s) {
        add_tri(0, 1 + s, 1 + (s + 1) % segs);
    }
    for (int r = 0; r < rings - 1; ++r) {
        for (int s = 0; s < segs; ++s) {
            int a = 1 + r * segs + s;
            int b = 1 + r * segs + (s + 1) % segs;
            int c = a + segs;
            int d = b + segs;
            add_tri(a, c, b);
            add_tri(b, c, d);
        }
    }
}

static void build_quad_tube(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 up_ref,
                            float (*rad_fn)(float, float), float rad_arg,
                            uint32_t (*col_fn)(float, const CoatSpec *), const CoatSpec *coat) {
    mesh_reset();
    const int segs = 32, ring = 12, cap = 4;
    float tip_r = rad_fn(1.0f, rad_arg);
    for (int j = 0; j <= segs + cap; ++j) {
        Vec3 c, tang;
        float r;
        float t_color;
        if (j <= segs) {
            float t = (float)j / (float)segs;
            float u = 1.0f - t;
            c = v3_add(v3_add(v3_mul(p0, u * u), v3_mul(p1, 2.0f * u * t)), v3_mul(p2, t * t));
            tang = v3_norm(v3_add(v3_mul(v3_sub(p1, p0), 2.0f * u), v3_mul(v3_sub(p2, p1), 2.0f * t)));
            r = rad_fn(t, rad_arg);
            t_color = t;
        } else {
            float a = ((float)(j - segs) / (float)cap) * (PI_F * 0.5f);
            tang = v3_norm(v3_sub(p2, p1));
            c = v3_add(p2, v3_mul(tang, tip_r * sinf(a)));
            r = tip_r * cosf(a);
            t_color = 1.0f;
        }
        Vec3 n = v3_norm(v3_sub(up_ref, v3_mul(tang, v3_dot(up_ref, tang))));
        Vec3 b = v3_cross(tang, n);
        uint32_t col = col_fn ? col_fn(t_color, coat) : coat->tail;
        for (int i = 0; i < ring; ++i) {
            float ang = ((float)i / (float)ring) * PI_F * 2.0f;
            Vec3 pos = v3_add(c, v3_add(v3_mul(n, cosf(ang) * r), v3_mul(b, sinf(ang) * r)));
            add_v(pos, 0, 0, col);
        }
    }
    for (int j = 0; j < segs + cap; ++j) {
        for (int i = 0; i < ring; ++i) {
            int a = j * ring + i;
            int b = j * ring + (i + 1) % ring;
            int c = a + ring;
            int d = b + ring;
            add_tri(a, b, c);
            add_tri(b, d, c);
        }
    }
}

static void build_catmull_tube(const Vec3 *pts, int npts, Vec3 up_ref, float thick, uint32_t col) {
    mesh_reset();
    const int segs = 36, ring = 12, cap = 4;
    float tip_r = 0.16f * thick;
    for (int j = 0; j <= segs + cap; ++j) {
        Vec3 c, tang;
        float r;
        if (j <= segs) {
            float t = (float)j / (float)segs;
            float f = t * (float)(npts - 1);
            int s = (int)f; if (s >= npts - 1) s = npts - 2;
            float lt = f - (float)s;
            Vec3 q0 = pts[s > 0 ? s - 1 : 0];
            Vec3 q1 = pts[s];
            Vec3 q2 = pts[s + 1];
            Vec3 q3 = pts[s + 2 < npts ? s + 2 : npts - 1];
            float t2 = lt * lt, t3 = t2 * lt;
            c.x = 0.5f * ((2*q1.x) + (-q0.x+q2.x)*lt + (2*q0.x-5*q1.x+4*q2.x-q3.x)*t2 + (-q0.x+3*q1.x-3*q2.x+q3.x)*t3);
            c.y = 0.5f * ((2*q1.y) + (-q0.y+q2.y)*lt + (2*q0.y-5*q1.y+4*q2.y-q3.y)*t2 + (-q0.y+3*q1.y-3*q2.y+q3.y)*t3);
            c.z = 0.5f * ((2*q1.z) + (-q0.z+q2.z)*lt + (2*q0.z-5*q1.z+4*q2.z-q3.z)*t2 + (-q0.z+3*q1.z-3*q2.z+q3.z)*t3);
            tang.x = 0.5f * ((-q0.x+q2.x) + 2*(2*q0.x-5*q1.x+4*q2.x-q3.x)*lt + 3*(-q0.x+3*q1.x-3*q2.x+q3.x)*t2);
            tang.y = 0.5f * ((-q0.y+q2.y) + 2*(2*q0.y-5*q1.y+4*q2.y-q3.y)*lt + 3*(-q0.y+3*q1.y-3*q2.y+q3.y)*t2);
            tang.z = 0.5f * ((-q0.z+q2.z) + 2*(2*q0.z-5*q1.z+4*q2.z-q3.z)*lt + 3*(-q0.z+3*q1.z-3*q2.z+q3.z)*t2);
            tang = v3_norm(tang);
            float base_flare = 1.0f - smoothstepf(0.0f, 0.16f, t);
            r = 0.16f * thick * (1.0f + 0.7f * base_flare * base_flare);
        } else {
            float a = ((float)(j - segs) / (float)cap) * (PI_F * 0.5f);
            tang = v3_norm(v3_sub(pts[npts - 1], pts[npts - 2]));
            c = v3_add(pts[npts - 1], v3_mul(tang, tip_r * sinf(a)));
            r = tip_r * cosf(a);
        }
        Vec3 n = v3_norm(v3_sub(up_ref, v3_mul(tang, v3_dot(up_ref, tang))));
        Vec3 b = v3_cross(tang, n);
        for (int i = 0; i < ring; ++i) {
            float ang = ((float)i / (float)ring) * PI_F * 2.0f;
            Vec3 pos = v3_add(c, v3_add(v3_mul(n, cosf(ang) * r), v3_mul(b, sinf(ang) * r)));
            add_v(pos, 0, 0, col);
        }
    }
    for (int j = 0; j < segs + cap; ++j) {
        for (int i = 0; i < ring; ++i) {
            int a = j * ring + i;
            int b = j * ring + (i + 1) % ring;
            int c = a + ring;
            int d = b + ring;
            add_tri(a, b, c);
            add_tri(b, d, c);
        }
    }
}

static float leg_core_rad(float t, float base) {
    return base * lerpf(1.6f, 0.8f, smoothstepf(0.0f, 0.8f, t));
}

static float leg_rim_rad(float t, float rim_thick) {
    float base = 0.16f * 0.97f;
    return leg_core_rad(t, base) + rim_thick * smoothstepf(0.3f, 0.6f, t);
}

static uint32_t leg_color(float t, const CoatSpec *c) {
    float blend = (c->leg_fade_a == c->leg_fade_b)
        ? (t < c->leg_fade_a ? 0.0f : 1.0f)
        : smoothstepf(c->leg_fade_a, c->leg_fade_b, t);
    return lerp_col(c->leg_top, c->leg, blend);
}

static uint32_t leg_line_color(float t, const CoatSpec *c) {
    (void)t;
    return c->line;
}

/* --- 2D GDI Unicode text rendering cache (supports English, Arabic, etc.) --- */
static int get_glyph_bitmap_ex(const wchar_t *text, int font_px, int tight, uint8_t **out_alpha, int *out_w, int *out_h) {
    for (int i = 0; i < g.glyph_count; ++i) {
        if (g.glyph_cache[i].font_px == font_px && g.glyph_cache[i].tight == tight &&
            wcscmp(g.glyph_cache[i].text, text) == 0) {
            g.glyph_cache[i].last_frame = g.frame_id;
            *out_alpha = g.glyph_cache[i].alpha;
            *out_w = g.glyph_cache[i].w;
            *out_h = g.glyph_cache[i].h;
            return 1;
        }
    }
    HDC dc = CreateCompatibleDC(NULL);
    if (!dc) return 0;
    int ss = 2;
    HFONT font = CreateFontW(font_px * ss, 0, 0, 0, tight ? FW_SEMIBOLD : FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HGDIOBJ old_font = SelectObject(dc, font);
    SIZE sz = {0};
    TEXTMETRICW tm = {0};
    int len = (int)wcslen(text);
    GetTextExtentPoint32W(dc, text, len, &sz);
    GetTextMetricsW(dc, &tm);
    int pad_ss = 8;
    int bw = (sz.cx + pad_ss + ss - 1) / ss;
    int bh = (sz.cy + 4 + ss - 1) / ss;
    if (bw < 1) bw = 1;
    if (bh < 1) bh = 1;
    int sw = bw * ss, sh = bh * ss;

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = sw;
    bmi.bmiHeader.biHeight = -sh;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits) {
        SelectObject(dc, old_font);
        DeleteObject(font);
        DeleteDC(dc);
        return 0;
    }
    HGDIOBJ old_bmp = SelectObject(dc, bmp);
    memset(bits, 0, (size_t)sw * (size_t)sh * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    int draw_x = (sw - sz.cx) / 2;
    if (draw_x < 1) draw_x = 1;
    TextOutW(dc, draw_x, 1, text, len);

    uint8_t *alpha = (uint8_t *)malloc((size_t)bw * (size_t)bh);
    const uint32_t *src = (const uint32_t *)bits;
    if (alpha) {
        for (int y = 0; y < bh; ++y) {
            for (int x = 0; x < bw; ++x) {
                unsigned sum = 0;
                for (int dy = 0; dy < ss; ++dy) {
                    for (int dx = 0; dx < ss; ++dx) {
                        sum += src[(y * ss + dy) * sw + (x * ss + dx)] & 255u;
                    }
                }
                alpha[y * bw + x] = (uint8_t)(sum / (unsigned)(ss * ss));
            }
        }
    }

    SelectObject(dc, old_bmp);
    DeleteObject(bmp);
    SelectObject(dc, old_font);
    DeleteObject(font);
    DeleteDC(dc);
    if (!alpha) return 0;

    if (tight) {
        int x0 = bw, y0 = bh, x1 = -1, y1 = -1;
        for (int y = 0; y < bh; ++y) {
            for (int x = 0; x < bw; ++x) {
                if (alpha[y * bw + x] > 4) {
                    if (x < x0) x0 = x;
                    if (x > x1) x1 = x;
                    if (y < y0) y0 = y;
                    if (y > y1) y1 = y;
                }
            }
        }
        if (x1 >= x0 && y1 >= y0) {
            /* Keep uniform font cap-height vertically so small punctuation stays proportional */
            int cap_y0 = (int)(tm.tmInternalLeading / ss);
            int cap_y1 = (int)((tm.tmHeight - tm.tmDescent / 2) / ss);
            if (cap_y0 < 0) cap_y0 = 0;
            if (cap_y1 >= bh) cap_y1 = bh - 1;
            int cy0 = (y0 > 0 ? y0 - 1 : 0);
            int cy1 = (y1 + 1 < bh ? y1 + 1 : bh - 1);
            if (cap_y0 < cy0) cy0 = cap_y0;
            if (cap_y1 > cy1) cy1 = cap_y1;
            int cx0 = x0 > 0 ? x0 - 1 : 0;
            int cx1 = x1 + 1 < bw ? x1 + 1 : bw - 1;
            int tw = cx1 - cx0 + 1;
            int th = cy1 - cy0 + 1;
            uint8_t *cropped = (uint8_t *)malloc((size_t)tw * (size_t)th);
            if (cropped) {
                for (int y = 0; y < th; ++y) {
                    memcpy(cropped + y * tw, alpha + (cy0 + y) * bw + cx0, (size_t)tw);
                }
                free(alpha);
                alpha = cropped;
                bw = tw;
                bh = th;
            }
        }
    }

    int slot = -1;
    if (g.glyph_count < GLYPH_CACHE_MAX) {
        slot = g.glyph_count++;
    } else {
        for (int k = 0; k < GLYPH_CACHE_MAX; ++k) {
            int cand = (g.glyph_next + k) % GLYPH_CACHE_MAX;
            if (g.glyph_cache[cand].last_frame != g.frame_id) {
                slot = cand;
                g.glyph_next = (cand + 1) % GLYPH_CACHE_MAX;
                break;
            }
        }
        if (slot < 0) {
            free(alpha);
            return 0;
        }
    }
    if (g.glyph_cache[slot].alpha) free(g.glyph_cache[slot].alpha);
    wcsncpy(g.glyph_cache[slot].text, text, MISO_SPEECH_MAX - 1);
    g.glyph_cache[slot].text[MISO_SPEECH_MAX - 1] = 0;
    g.glyph_cache[slot].font_px = font_px;
    g.glyph_cache[slot].tight = tight;
    g.glyph_cache[slot].w = bw;
    g.glyph_cache[slot].h = bh;
    g.glyph_cache[slot].alpha = alpha;
    g.glyph_cache[slot].last_frame = g.frame_id;

    *out_alpha = alpha;
    *out_w = bw;
    *out_h = bh;
    return 1;
}

static int get_glyph_bitmap(const wchar_t *text, int font_px, uint8_t **out_alpha, int *out_w, int *out_h) {
    return get_glyph_bitmap_ex(text, font_px, 0, out_alpha, out_w, out_h);
}

static void blend_pixel(uint32_t *dst, unsigned r, unsigned gr, unsigned bl, unsigned a) {
    if (a == 0) return;
    uint32_t d = *dst;
    unsigned da = d >> 24;
    unsigned dr = (d >> 16) & 255u;
    unsigned dg = (d >> 8) & 255u;
    unsigned db = d & 255u;
    unsigned remain = 255u - a;
    unsigned or = (r * a + dr * remain + 127u) / 255u;
    unsigned og = (gr * a + dg * remain + 127u) / 255u;
    unsigned ob = (bl * a + db * remain + 127u) / 255u;
    unsigned oa = a + (da * remain + 127u) / 255u;
    *dst = (oa << 24) | (or << 16) | (og << 8) | ob;
}

static void draw_glyph(uint32_t *dst, int w, int h, int cx, int cy,
                       const wchar_t *text, int font_px, unsigned r, unsigned gr, unsigned bl, float alpha_mul) {
    uint8_t *ga = NULL;
    int gw = 0, gh = 0;
    if (!get_glyph_bitmap(text, font_px, &ga, &gw, &gh)) return;
    int x0 = cx - gw / 2;
    int y0 = cy - gh / 2;
    for (int y = 0; y < gh; ++y) {
        int dy = y0 + y;
        if (dy < 0 || dy >= h) continue;
        for (int x = 0; x < gw; ++x) {
            int dx = x0 + x;
            if (dx < 0 || dx >= w) continue;
            unsigned a = (unsigned)((float)ga[y * gw + x] * alpha_mul + 0.5f);
            blend_pixel(&dst[dy * w + dx], r, gr, bl, a);
        }
    }
}

static void draw_rounded_pill_ex(uint32_t *dst, int w, int h, float cx, float cy,
                                 const wchar_t *label, int font_px, float scale, float opacity,
                                 float pointer_h, float ptr_offset_x,
                                 unsigned fill_r, unsigned fill_g, unsigned fill_b,
                                 unsigned bdr_r, unsigned bdr_g, unsigned bdr_b,
                                 unsigned txt_r, unsigned txt_g, unsigned txt_b) {
    if (opacity <= 0.01f || !label || !label[0]) return;
    uint8_t *ga = NULL;
    int gw = 0, gh = 0;
    if (!get_glyph_bitmap(label, font_px, &ga, &gw, &gh)) return;

    float pad_x = 6.0f * scale;
    float pad_y = 3.0f * scale;
    float bw = (float)gw + pad_x * 2.0f;
    float min_w = (float)gh + pad_y * 1.5f;
    if (bw < min_w) bw = min_w;
    float bh = (float)gh + pad_y * 2.0f;
    float rad = 5.5f * scale;
    if (rad > bh * 0.45f) rad = bh * 0.45f;
    float border = 1.3f * scale;
    float hx = bw * 0.5f - rad;
    float hy = bh * 0.5f - rad;

    if (cy - bh * 0.5f < 2.0f) cy = bh * 0.5f + 2.0f;
    if (cy + bh * 0.5f + pointer_h > (float)(h - 2)) cy = (float)(h - 2) - bh * 0.5f - pointer_h;
    if (cx - bw * 0.5f < 2.0f) cx = bw * 0.5f + 2.0f;
    if (cx + bw * 0.5f > (float)(w - 2)) cx = (float)(w - 2) - bw * 0.5f;

    float ptr_cx = cx + ptr_offset_x;
    float ptr_max = bw * 0.5f - rad - 5.0f * scale;
    if (ptr_max < 0.0f) ptr_max = 0.0f;
    if (ptr_cx < cx - ptr_max) ptr_cx = cx - ptr_max;
    if (ptr_cx > cx + ptr_max) ptr_cx = cx + ptr_max;
    float tri_base_y = cy + bh * 0.5f - border * 0.7f;
    float tri_tip_y = cy + bh * 0.5f + pointer_h;
    float tri_span_y = tri_tip_y - tri_base_y;
    float tri_hw = 4.2f * scale;
    float tri_cos = (pointer_h > 0.1f && tri_span_y > 0.1f) ? (tri_span_y / hypotf(tri_hw, tri_span_y)) : 1.0f;

    int x0 = (int)floorf(cx - bw * 0.5f - 2.0f); if (x0 < 0) x0 = 0;
    int x1 = (int)ceilf(cx + bw * 0.5f + 2.0f);  if (x1 >= w) x1 = w - 1;
    int y0 = (int)floorf(cy - bh * 0.5f - 2.0f); if (y0 < 0) y0 = 0;
    int y1 = (int)ceilf(cy + bh * 0.5f + pointer_h + 2.0f); if (y1 >= h) y1 = h - 1;

    for (int y = y0; y <= y1; ++y) {
        float py = (float)y + 0.5f;
        float dy = fabsf(py - cy) - hy;
        if (dy < 0.0f) dy = 0.0f;
        for (int x = x0; x <= x1; ++x) {
            float px = (float)x + 0.5f;
            float dx = fabsf(px - cx) - hx;
            if (dx < 0.0f) dx = 0.0f;
            float dist = hypotf(dx, dy) - rad;
            if (pointer_h > 0.1f && py >= cy && tri_span_y > 0.1f) {
                float frac = (py - tri_base_y) / tri_span_y;
                if (frac >= -0.25f) {
                    float w_at_y = tri_hw * (1.0f - clampf(frac, 0.0f, 1.0f));
                    float sd_side = (fabsf(px - ptr_cx) - w_at_y) * tri_cos;
                    float sd_bot = py - tri_tip_y;
                    float sd_tri = sd_side > sd_bot ? sd_side : sd_bot;
                    if (sd_tri < dist) dist = sd_tri;
                }
            }
            if (dist < 1.0f) {
                float cov = clampf(1.0f - (dist + 0.5f), 0.0f, 1.0f);
                float inside_fill = clampf(-dist - border + 0.5f, 0.0f, 1.0f);
                unsigned fill_a = (unsigned)(240.0f * opacity * cov);
                unsigned r = (unsigned)lerpf((float)bdr_r, (float)fill_r, inside_fill);
                unsigned gr = (unsigned)lerpf((float)bdr_g, (float)fill_g, inside_fill);
                unsigned bl = (unsigned)lerpf((float)bdr_b, (float)fill_b, inside_fill);
                blend_pixel(&dst[y * w + x], r, gr, bl, fill_a);
            }
        }
    }
    draw_glyph(dst, w, h, (int)(cx + 0.5f), (int)(cy + 0.5f), label, font_px, txt_r, txt_g, txt_b, opacity);
}

static void draw_rounded_pill(uint32_t *dst, int w, int h, float cx, float cy,
                              const wchar_t *label, int font_px, float scale, float opacity,
                              unsigned fill_r, unsigned fill_g, unsigned fill_b,
                              unsigned bdr_r, unsigned bdr_g, unsigned bdr_b,
                              unsigned txt_r, unsigned txt_g, unsigned txt_b) {
    draw_rounded_pill_ex(dst, w, h, cx, cy, label, font_px, scale, opacity, 0.0f, 0.0f,
                         fill_r, fill_g, fill_b, bdr_r, bdr_g, bdr_b, txt_r, txt_g, txt_b);
}

static void draw_rounded_chip(uint32_t *dst, int w, int h, float cx, float cy,
                              const wchar_t *label, float scale, float opacity) {
    int font_px = (int)(13.0f * scale + 0.5f);
    if (font_px < 9) font_px = 9;
    draw_rounded_pill(dst, w, h, cx, cy, label, font_px, scale, opacity,
                      251, 249, 242, 74, 71, 62, 48, 46, 42);
}

static void draw_speech_bubble(uint32_t *dst, int w, int h, float cx, float cy,
                               float target_x, const wchar_t *label, float scale, float opacity) {
    int font_px = (int)(13.5f * scale + 0.5f);
    if (font_px < 13) font_px = 13;
    float pill_scale = scale < 0.85f ? 0.85f : scale * 0.92f;
    draw_rounded_pill_ex(dst, w, h, cx, cy, label, font_px, pill_scale, opacity,
                         4.5f * pill_scale, target_x - cx,
                         254, 252, 246, 56, 52, 46, 38, 35, 31);
}

/* Append one solid 4-sided 3D bar segment with end overlaps from p0 to p1 directly in target space. */
static void append_3d_bar(Vec3 p0, Vec3 p1, float radius, float depth_z, uint32_t col, uint32_t side_col) {
    Vec3 d = v3_sub(p1, p0);
    float len = sqrtf(v3_dot(d, d));
    if (len < 1e-5f) return;
    Vec3 dir = v3_mul(d, 1.0f / len);
    /* Expand endpoints slightly along direction so corner bends overlap seamlessly without hairline cracks */
    Vec3 a = v3_sub(p0, v3_mul(dir, radius * 0.45f));
    Vec3 b = v3_add(p1, v3_mul(dir, radius * 0.45f));
    Vec3 n = v3_norm(v3_cross(dir, v3(0, 0, 1)));
    if (v3_dot(n, n) < 0.05f) n = v3_norm(v3_cross(dir, v3(0, 1, 0)));
    Vec3 fdir = v3_norm(v3_cross(n, dir));
    Vec3 rx = v3_mul(n, radius);
    Vec3 rz = v3_mul(fdir, depth_z * 0.5f);

    Vec3 va[4] = { v3_add(v3_sub(a, rx), rz), v3_add(v3_add(a, rx), rz), v3_sub(v3_add(a, rx), rz), v3_sub(v3_sub(a, rx), rz) };
    Vec3 vb[4] = { v3_add(v3_sub(b, rx), rz), v3_add(v3_add(b, rx), rz), v3_sub(v3_add(b, rx), rz), v3_sub(v3_sub(b, rx), rz) };
    uint32_t fcols[4] = { col, side_col, scale_col(col, 0.78f), side_col };
    for (int f = 0; f < 4; ++f) {
        int nf = (f + 1) & 3;
        int base = g.vcount;
        add_v(va[f], 0, 0, fcols[f]);
        add_v(va[nf], 0, 0, fcols[f]);
        add_v(vb[nf], 0, 0, fcols[f]);
        add_v(vb[f], 0, 0, fcols[f]);
        add_tri(base, base + 1, base + 2);
        add_tri(base, base + 2, base + 3);
    }
    /* End caps for clean open-wire tips (top/bottom half-rims & temple arms) */
    int c0 = g.vcount;
    for (int k = 0; k < 4; ++k) add_v(va[k], 0, 0, side_col);
    add_tri(c0, c0 + 2, c0 + 1); add_tri(c0, c0 + 3, c0 + 2);
    int c1 = g.vcount;
    for (int k = 0; k < 4; ++k) add_v(vb[k], 0, 0, side_col);
    add_tri(c1, c1 + 1, c1 + 2); add_tri(c1, c1 + 2, c1 + 3);
}

static void build_wire_path(const Vec3 *pts, int n, int closed, float r_base, float r_top,
                            int top_count, float depth_z, uint32_t col) {
    mesh_reset();
    if (n < 2) return;
    int segs = closed ? n : (n - 1);
    uint32_t side_col = scale_col(col, 0.84f);
    for (int i = 0; i < segs; ++i) {
        int ni = (i + 1) % n;
        float r = (i < top_count) ? r_top : r_base;
        append_3d_bar(pts[i], pts[ni], r, depth_z, col, side_col);
    }
}

static void build_poly_sheet(const Vec3 *pts, int n, float z_off, uint32_t col) {
    mesh_reset();
    if (n < 3) return;
    float cx = 0.0f, cy = 0.0f, cz = 0.0f;
    for (int i = 0; i < n; ++i) { cx += pts[i].x; cy += pts[i].y; cz += pts[i].z; }
    cx /= (float)n; cy /= (float)n; cz /= (float)n;
    int c = add_v(v3(cx, cy, cz + z_off), 0.5f, 0.5f, col);
    int ring = g.vcount;
    for (int i = 0; i < n; ++i) add_v(v3(pts[i].x, pts[i].y, pts[i].z + z_off), 0, 0, col);
    for (int i = 0; i < n; ++i) add_tri(c, ring + i, ring + ((i + 1) % n));
}

/* Generate canonical lens contour (+X = outer temple side, -X = inner nose side) */
static int gen_canon_rect_pts(float hw_top, float hw_bot, float hh, float r, float *lx, float *ly) {
    int idx = 0;
    const int arc = 3;
    float ox_t = hw_top - r, ox_b = hw_bot - r, oy = hh - r;
    float cx[4] = { ox_t, -ox_t, -ox_b, ox_b };
    float cy[4] = { oy, oy, -oy, -oy };
    float a0[4] = { 0.0f, PI_F * 0.5f, PI_F, PI_F * 1.5f };
    for (int q = 0; q < 4; ++q) {
        for (int k = 0; k <= arc; ++k) {
            float a = a0[q] + ((float)k / (float)arc) * (PI_F * 0.5f);
            lx[idx] = cx[q] + cosf(a) * r;
            ly[idx] = cy[q] + sinf(a) * r;
            idx++;
        }
    }
    return idx;
}

static Mat4 lens_frame_xf(const Mat4 *head_xf, float es, float ex, float gy, float gz) {
    return mat4_mul(*head_xf, mat4_mul(mat4_translate(es * ex, gy, gz),
                                       mat4_rot_xyz(0.0f, -es * 0.14f, -es * 0.02f)));
}

static Vec3 lens_to_head(float es, float ex, float gy, float gz, Vec3 local_p) {
    Mat4 m = mat4_mul(mat4_translate(es * ex, gy, gz), mat4_rot_xyz(0.0f, -es * 0.14f, -es * 0.02f));
    return mat4_pt(&m, local_p);
}

static void draw_eyewear_instance(const Mat4 *head_xf, int style, int color_idx, float eye_y, float eye_spread, float anim_t) {
    if (style <= GLASSES_NONE || style >= GLASSES_STYLE_COUNT || anim_t <= 0.02f) return;
    if (color_idx < 0 || color_idx >= GCOL_COUNT) color_idx = 0;
    const GlassesColorSpec *gc = &GLASSES_COLORS[color_idx];
    uint32_t frame_col = gc->frame;
    uint32_t accent_col = gc->accent;
    uint32_t arm_col = scale_col(frame_col, 0.90f);
    uint32_t side_col = scale_col(frame_col, 0.82f);
    uint32_t metal_col = (color_idx == GCOL_SILVER || color_idx == GCOL_GOLD || color_idx == GCOL_ROSE_GOLD)
                         ? accent_col : RGBX(0xcfd6e0);

    float drop = (1.0f - anim_t) * 0.42f;
    float ex = 0.365f * eye_spread;
    float gy = eye_y - (style == GLASSES_SUNGLASSES ? 0.015f : 0.030f) + drop;
    float gz = 0.675f;

    if (style == GLASSES_SUNGLASSES) {
        Vec3 bl = lens_to_head(-1.0f, ex, gy, gz, v3(+0.22f, 0.06f, 0.018f));
        Vec3 br = lens_to_head(+1.0f, ex, gy, gz, v3(-0.22f, 0.06f, 0.018f));
        Vec3 bm = v3(0.0f, (bl.y + br.y) * 0.5f + 0.01f, (bl.z + br.z) * 0.5f + 0.02f);
        Vec3 bpts[3] = { bl, bm, br };
        build_wire_path(bpts, 3, 0, 0.028f, 0.028f, 3, 0.042f, frame_col);
        draw_mesh(head_xf, CULL_NONE, 1.48f, NULL, 0);

        for (int side_i = 0; side_i < 2; ++side_i) {
            float es = side_i ? 1.0f : -1.0f;
            Mat4 frame_xf = lens_frame_xf(head_xf, es, ex, gy, gz);
            build_rounded_lens(0.54f, 0.42f, 0.105f, 0.038f, frame_col);
            draw_mesh(&frame_xf, CULL_BACK, 1.45f, NULL, 0);

            Mat4 lens_xf = mat4_mul(frame_xf, mat4_translate(0.0f, 0.0f, 0.008f));
            build_rounded_lens(0.47f, 0.35f, 0.085f, 0.040f, gc->tint);
            draw_mesh(&lens_xf, CULL_BACK, 1.55f, NULL, 0);

            Mat4 shine1 = mat4_mul(frame_xf, mat4_mul(mat4_translate(-0.08f, 0.03f, 0.052f), mat4_rot_xyz(0, 0, -0.62f)));
            build_box(0.036f, 0.22f, 0.008f, RGBX(0xdbe0ec));
            draw_mesh(&shine1, CULL_NONE, 1.65f, NULL, 0);

            Mat4 shine2 = mat4_mul(frame_xf, mat4_mul(mat4_translate(0.01f, -0.01f, 0.052f), mat4_rot_xyz(0, 0, -0.62f)));
            build_box(0.020f, 0.16f, 0.008f, RGBX(0xbec6d6));
            draw_mesh(&shine2, CULL_NONE, 1.65f, NULL, 0);

            Vec3 h_start = lens_to_head(es, ex, gy, gz, v3(es * 0.26f, 0.07f, 0.015f));
            Vec3 h_mid   = v3(es * 0.72f, h_start.y - 0.01f, 0.04f);
            Vec3 h_tip   = v3(es * 0.70f, h_start.y - 0.08f, -0.14f);
            mesh_reset();
            append_3d_bar(h_start, h_mid, 0.022f, 0.038f, arm_col, side_col);
            append_3d_bar(h_mid, h_tip, 0.024f, 0.038f, accent_col, accent_col);
            draw_mesh(head_xf, CULL_NONE, 1.44f, NULL, 0);
        }
        return;
    }

    Vec3 bridge_in_l = v3(0, 0, 0), bridge_in_r = v3(0, 0, 0);
    Vec3 hinge_l = v3(0, 0, 0), hinge_r = v3(0, 0, 0);

    for (int side_i = 0; side_i < 2; ++side_i) {
        float es = side_i ? 1.0f : -1.0f;
        Mat4 frame_xf = lens_frame_xf(head_xf, es, ex, gy, gz);
        float lx[28], ly[28];
        Vec3 pts[28];
        int npts = 0;

        Vec3 b_anchor = v3(0, 0, 0), h_anchor = v3(0, 0, 0);

        if (style == GLASSES_ROUND) {
            npts = 24;
            for (int k = 0; k < npts; ++k) {
                float a = ((float)k / (float)npts) * PI_F * 2.0f;
                lx[k] = cosf(a) * 0.205f;
                ly[k] = sinf(a) * 0.200f;
                pts[k] = v3(es * lx[k], ly[k], 0.0f);
            }
            build_poly_sheet(pts, npts, -0.005f, RGBX(0xdbefff));
            draw_mesh_ex(&frame_xf, CULL_NONE, 1.42f, NULL, 0, 0.11f);

            build_wire_path(pts, npts, 1, 0.015f, 0.015f, npts, 0.028f, frame_col);
            draw_mesh(&frame_xf, CULL_NONE, 1.52f, NULL, 0);

            b_anchor = v3(-es * 0.200f, 0.035f, 0.0f);
            h_anchor = v3(+es * 0.200f, 0.035f, 0.0f);
        } else if (style == GLASSES_HALF_BOTTOM) {
            /* Under-rim curved U-wire with crisp inner upturned tips & outer wings */
            npts = 15;
            for (int k = 0; k < npts; ++k) {
                float u = (float)k / (float)(npts - 1);
                float a = u * PI_F;
                lx[k] = cosf(a) * 0.238f;
                float yc = -sinf(a) * 0.168f;
                if (k == 0) yc += 0.018f;
                if (k == npts - 1) yc += 0.048f;
                ly[k] = yc;
                pts[k] = v3(es * lx[k], ly[k], 0.0f);
            }
            /* Soft semi-circular upper lens sheet */
            Vec3 sheet_pts[17];
            for (int k = 0; k < npts; ++k) sheet_pts[k] = pts[k];
            sheet_pts[15] = v3(-es * 0.220f, 0.130f, 0.0f);
            sheet_pts[16] = v3(+es * 0.220f, 0.130f, 0.0f);
            build_poly_sheet(sheet_pts, 17, -0.005f, RGBX(0xe2f0ff));
            draw_mesh_ex(&frame_xf, CULL_NONE, 1.42f, NULL, 0, 0.09f);

            build_wire_path(pts, npts, 0, 0.016f, 0.016f, npts, 0.026f, frame_col);
            draw_mesh(&frame_xf, CULL_NONE, 1.52f, NULL, 0);

            b_anchor = v3(-es * 0.228f, -0.005f, 0.0f);
            h_anchor = v3(pts[0].x, pts[0].y, 0.0f);
        } else {
            /* Rectangular-based optical styles: Classic full-rim, Top half-rim, Rimless, Browline */
            float hw_b = (style == GLASSES_BROWLINE) ? 0.208f : 0.214f;
            float cr   = (style == GLASSES_BROWLINE) ? 0.056f : 0.046f;
            npts = gen_canon_rect_pts(0.242f, hw_b, 0.172f, cr, lx, ly);
            for (int k = 0; k < npts; ++k) pts[k] = v3(es * lx[k], ly[k], 0.0f);

            build_poly_sheet(pts, npts, -0.005f, RGBX(0xddeeff));
            draw_mesh_ex(&frame_xf, CULL_NONE, 1.42f, NULL, 0, style == GLASSES_RIMLESS ? 0.14f : 0.11f);

            if (style == GLASSES_RECT) {
                /* Full rim with slightly thicker brow bar along top edge (indices 2..5) */
                build_wire_path(pts, npts, 1, 0.013f, 0.019f, 7, 0.028f, frame_col);
                draw_mesh(&frame_xf, CULL_NONE, 1.52f, NULL, 0);
                b_anchor = v3(-es * 0.238f, 0.082f, 0.0f);
                h_anchor = v3(+es * 0.238f, 0.082f, 0.0f);
            } else if (style == GLASSES_HALF_TOP) {
                /* Subtle crystal lower perimeter + solid upper half frame */
                build_wire_path(pts, npts, 1, 0.007f, 0.007f, npts, 0.014f, RGBX(0xdce6f2));
                draw_mesh_ex(&frame_xf, CULL_NONE, 1.46f, NULL, 0, 0.45f);

                Vec3 top_pts[10];
                int tn = 0;
                top_pts[tn++] = v3(+es * 0.235f, -0.015f, 0.0f);
                for (int k = 0; k <= 7; ++k) top_pts[tn++] = pts[k];
                top_pts[tn++] = v3(-es * 0.235f, -0.015f, 0.0f);
                build_wire_path(top_pts, tn, 0, 0.015f, 0.020f, tn, 0.028f, frame_col);
                draw_mesh(&frame_xf, CULL_NONE, 1.52f, NULL, 0);
                b_anchor = v3(-es * 0.236f, 0.078f, 0.0f);
                h_anchor = v3(+es * 0.236f, 0.078f, 0.0f);
            } else if (style == GLASSES_BROWLINE) {
                /* Clubmaster / Browline: thin metallic silver lower rim + bold thick top brow */
                Vec3 bot_pts[12];
                int bn = 0;
                for (int k = 7; k < npts; ++k) bot_pts[bn++] = pts[k];
                bot_pts[bn++] = pts[0];
                build_wire_path(bot_pts, bn, 0, 0.0095f, 0.0095f, bn, 0.020f, metal_col);
                draw_mesh(&frame_xf, CULL_NONE, 1.50f, NULL, 0);

                Vec3 brow_pts[10];
                int tn = 0;
                brow_pts[tn++] = v3(+es * 0.240f, 0.006f, 0.003f);
                for (int k = 0; k <= 7; ++k) brow_pts[tn++] = v3(pts[k].x, pts[k].y + 0.005f, pts[k].z + 0.003f);
                brow_pts[tn++] = v3(-es * 0.238f, 0.028f, 0.003f);
                build_wire_path(brow_pts, tn, 0, 0.020f, 0.024f, tn, 0.036f, frame_col);
                draw_mesh(&frame_xf, CULL_NONE, 1.53f, NULL, 0);

                Mat4 rivet = mat4_mul(frame_xf, mat4_translate(es * 0.210f, 0.116f, 0.026f));
                build_box(0.028f, 0.014f, 0.010f, metal_col);
                draw_mesh(&rivet, CULL_BACK, 1.56f, NULL, 0);

                b_anchor = v3(-es * 0.236f, 0.072f, 0.0f);
                h_anchor = v3(+es * 0.238f, 0.088f, 0.0f);
            } else {
                /* GLASSES_RIMLESS: crystal beveled edge + metal mounting brackets */
                build_wire_path(pts, npts, 1, 0.008f, 0.008f, npts, 0.016f, RGBX(0xdce7f5));
                draw_mesh_ex(&frame_xf, CULL_NONE, 1.48f, NULL, 0, 0.50f);

                b_anchor = v3(-es * 0.234f, 0.048f, 0.0f);
                h_anchor = v3(+es * 0.236f, 0.048f, 0.0f);

                /* Metallic endpiece & inner bridge mount brackets gripping the lens edge */
                mesh_reset();
                append_3d_bar(v3(h_anchor.x - es * 0.032f, h_anchor.y, 0.005f),
                              v3(h_anchor.x + es * 0.016f, h_anchor.y, 0.005f), 0.013f, 0.024f, frame_col, side_col);
                append_3d_bar(v3(b_anchor.x, b_anchor.y, 0.005f),
                              v3(b_anchor.x + es * 0.034f, b_anchor.y, 0.005f), 0.012f, 0.024f, frame_col, side_col);
                draw_mesh(&frame_xf, CULL_NONE, 1.54f, NULL, 0);
            }
        }

        /* Tiny subtle glare highlight in upper-outer corner (keeps pupils completely clear) */
        Mat4 glint = mat4_mul(frame_xf, mat4_mul(mat4_translate(es * 0.11f, 0.085f, 0.012f), mat4_rot_xyz(0, 0, -0.58f)));
        build_box(0.016f, 0.075f, 0.004f, RGBX(0xf4f9ff));
        draw_mesh_ex(&glint, CULL_NONE, 1.56f, NULL, 0, 0.28f);

        /* Subtle clear nose pad inside lower inner rim */
        if (style != GLASSES_ROUND) {
            Mat4 pad = mat4_mul(frame_xf, mat4_translate(-es * 0.195f, 0.015f, -0.010f));
            build_box(0.018f, 0.048f, 0.014f, RGBX(0xdbe2ea));
            draw_mesh_ex(&pad, CULL_BACK, 1.48f, NULL, 0, 0.72f);
        }

        Vec3 b_w = lens_to_head(es, ex, gy, gz, b_anchor);
        Vec3 h_w = lens_to_head(es, ex, gy, gz, h_anchor);
        if (side_i == 0) { bridge_in_l = b_w; hinge_l = h_w; }
        else             { bridge_in_r = b_w; hinge_r = h_w; }

        /* Connected temple arm: hinge -> gentle curve to side of head -> curved ear tip */
        Vec3 h_lug  = v3(h_w.x + es * 0.032f, h_w.y, h_w.z - 0.012f);
        Vec3 h_mid  = v3(es * 0.71f, h_w.y - 0.005f, 0.03f);
        Vec3 h_tip  = v3(es * 0.69f, h_w.y - 0.075f, -0.15f);
        uint32_t lug_col = (style == GLASSES_BROWLINE) ? metal_col : frame_col;
        mesh_reset();
        append_3d_bar(h_w, h_lug, 0.013f, 0.026f, lug_col, scale_col(lug_col, 0.82f));
        append_3d_bar(h_lug, h_mid, 0.012f, 0.024f, arm_col, side_col);
        append_3d_bar(h_mid, h_tip, 0.014f, 0.026f, accent_col, accent_col);
        draw_mesh(head_xf, CULL_NONE, 1.46f, NULL, 0);
    }

    /* Continuous 3-segment arched nose bridge connecting exact inner rims of both lenses */
    Vec3 mid = v3(0.0f, (bridge_in_l.y + bridge_in_r.y) * 0.5f + (style == GLASSES_HALF_BOTTOM ? 0.018f : 0.012f),
                  (bridge_in_l.z + bridge_in_r.z) * 0.5f + 0.026f);
    Vec3 bpts[3] = { bridge_in_l, mid, bridge_in_r };
    uint32_t bridge_col = (style == GLASSES_BROWLINE) ? metal_col : frame_col;
    float bridge_r = (style == GLASSES_BROWLINE) ? 0.011f : 0.013f;
    build_wire_path(bpts, 3, 0, bridge_r, bridge_r, 3, 0.024f, bridge_col);
    draw_mesh(head_xf, CULL_NONE, 1.54f, NULL, 0);
    (void)hinge_l; (void)hinge_r;
}

/* --- Festive headwear, scarves, and reindeer nose --- */

typedef struct {
    float x, y, z;
    float rx, rz;
} ConeCtrl;

static void sample_cone_ctrl(const ConeCtrl *pts, int npts, float t, ConeCtrl *out) {
    if (t <= 0.0f) { *out = pts[0]; return; }
    if (t >= 1.0f) { *out = pts[npts - 1]; return; }
    float f = t * (float)(npts - 1);
    int i1 = (int)f;
    if (i1 >= npts - 1) i1 = npts - 2;
    int i0 = i1 > 0 ? i1 - 1 : 0;
    int i2 = i1 + 1;
    int i3 = i1 + 2 < npts ? i1 + 2 : npts - 1;
    float u = f - (float)i1;
    float u2 = u * u, u3 = u2 * u;
    #define CR_INTERP(field) (0.5f * ( \
        (2.0f * pts[i1].field) + \
        (-pts[i0].field + pts[i2].field) * u + \
        (2.0f * pts[i0].field - 5.0f * pts[i1].field + 4.0f * pts[i2].field - pts[i3].field) * u2 + \
        (-pts[i0].field + 3.0f * pts[i1].field - 3.0f * pts[i2].field + pts[i3].field) * u3))
    out->x  = CR_INTERP(x);
    out->y  = CR_INTERP(y);
    out->z  = CR_INTERP(z);
    out->rx = CR_INTERP(rx);
    out->rz = CR_INTERP(rz);
    #undef CR_INTERP
    if (out->rx < 0.015f) out->rx = 0.015f;
    if (out->rz < 0.015f) out->rz = 0.015f;
}

static void eval_hat_arch(float phi, float y_front, float y_side, float *out_y, float *out_rx, float *out_rz) {
    float cp = cosf(phi);
    float front = cp > 0.0f ? cp : 0.0f;
    float w = front * front * (2.0f - front);
    float y = y_side + (y_front - y_side) * w;
    float sy = sqrtf(clampf(1.0f - (y / 0.66f) * (y / 0.66f), 0.06f, 1.0f));
    *out_y = y;
    *out_rx = 0.86f * sy;
    *out_rz = 0.70f * sy;
}

static void build_arched_cuff(
    float y_front, float y_side,
    float pad, float thick_r, float height_u,
    float fluff_amp, int fluff_freq,
    int n_stripes, int n_tube,
    const uint32_t *pal, int pal_len)
{
    mesh_reset();
    for (int st = 0; st < n_stripes; ++st) {
        uint32_t bc = pal[st % pal_len];
        uint32_t dc = scale_col(bc, 0.88f);
        for (int k = 0; k <= 1; ++k) {
            float phi = ((float)(st + k) / (float)n_stripes) * PI_F * 2.0f;
            float sp = sinf(phi), cp = cosf(phi);
            float ya, rx_h, rz_h;
            eval_hat_arch(phi, y_front, y_side, &ya, &rx_h, &rz_h);
            float fluff = fluff_amp * (0.65f * sinf(phi * (float)fluff_freq) + 0.35f * cosf(phi * (float)(fluff_freq + 5)));
            float crx = rx_h + pad;
            float crz = rz_h + pad;
            Vec3 r_dir = v3_norm(v3(sp * crz, 0.0f, cp * crx));
            int rbase = g.vcount;
            for (int j = 0; j <= n_tube; ++j) {
                float th = ((float)j / (float)n_tube) * PI_F * 2.0f;
                float ct = cosf(th), sth = sinf(th);
                float tr = thick_r + fluff * (0.5f + 0.5f * ct);
                float tu = height_u + fluff * 0.55f;
                float px = crx * sp + r_dir.x * (tr * ct);
                float pz = crz * cp + r_dir.z * (tr * ct);
                float py = ya + height_u * 0.55f + tu * sth;
                float sh = clampf(0.50f + 0.45f * sth + 0.25f * ct, 0.0f, 1.0f);
                add_v(v3(px, py, pz), (float)(st + k) / (float)n_stripes, (float)j / (float)n_tube, lerp_col(dc, bc, sh));
            }
            if (k == 1) {
                int pbase = rbase - (n_tube + 1);
                for (int j = 0; j < n_tube; ++j) {
                    int a = pbase + j, b = rbase + j, c = rbase + j + 1, d = pbase + j + 1;
                    add_tri(a, b, c);
                    add_tri(a, c, d);
                }
            }
        }
    }
}

static void build_arched_drooping_cone(
    const ConeCtrl *pts, int npts,
    float y_front, float y_side, float base_pad,
    int rings, int segs, uint32_t base_col, uint32_t fold_col)
{
    mesh_reset();
    for (int i = 0; i <= rings; ++i) {
        float t = (float)i / (float)rings;
        ConeCtrl c;
        sample_cone_ctrl(pts, npts, t, &c);
        float blend_arch = 1.0f - smoothstepf(0.0f, 0.34f, t);
        float fold_shade = 0.32f * sinf(t * PI_F);
        uint32_t rc = lerp_col(base_col, fold_col, fold_shade);
        int base = g.vcount;
        for (int j = 0; j <= segs; ++j) {
            /* phi = 0 is +Z front to match eval_hat_arch */
            float phi = ((float)j / (float)segs) * PI_F * 2.0f;
            float sp = sinf(phi), cp = cosf(phi);
            float ya, rx_h, rz_h;
            eval_hat_arch(phi, y_front, y_side, &ya, &rx_h, &rz_h);
            float bx = (rx_h + base_pad) * sp;
            float bz = (rz_h + base_pad) * cp;
            float by = ya + 0.05f;
            float cx_p = c.x + c.rx * sp;
            float cz_p = c.z + c.rz * cp;
            float cy_p = c.y;
            float vx = cx_p + (bx - cx_p) * blend_arch;
            float vy = cy_p + (by - cy_p) * blend_arch;
            float vz = cz_p + (bz - cz_p) * blend_arch;
            uint32_t vc = lerp_col(rc, fold_col, 0.14f * (1.0f - sp));
            add_v(v3(vx, vy, vz), (float)j / (float)segs, t, vc);
        }
        if (i > 0) {
            int prev = base - (segs + 1);
            for (int j = 0; j < segs; ++j) {
                int a = prev + j, b = prev + j + 1;
                int c_v = base + j + 1, d = base + j;
                add_tri(a, b, c_v);
                add_tri(a, c_v, d);
            }
        }
    }
}

static void build_tapered_tube(const Vec3 *pts, int npts, int segs, float r0, float r1, uint32_t col) {
    mesh_reset();
    int rings = (npts - 1) * 5;
    if (rings < 4) rings = 4;
    Vec3 up_ref = v3(0.0f, 0.0f, 1.0f);
    for (int i = 0; i <= rings; ++i) {
        float t = (float)i / (float)rings;
        float f = t * (float)(npts - 1);
        int i1 = (int)f;
        if (i1 >= npts - 1) i1 = npts - 2;
        int i0 = i1 > 0 ? i1 - 1 : 0;
        int i2 = i1 + 1;
        int i3 = i1 + 2 < npts ? i1 + 2 : npts - 1;
        float u = f - (float)i1;
        float u2 = u * u, u3 = u2 * u;
        Vec3 p;
        #define CR_P(f_c) (0.5f * ((2.0f * pts[i1].f_c) + (-pts[i0].f_c + pts[i2].f_c) * u + \
            (2.0f * pts[i0].f_c - 5.0f * pts[i1].f_c + 4.0f * pts[i2].f_c - pts[i3].f_c) * u2 + \
            (-pts[i0].f_c + 3.0f * pts[i1].f_c - 3.0f * pts[i2].f_c + pts[i3].f_c) * u3))
        p.x = CR_P(x); p.y = CR_P(y); p.z = CR_P(z);
        #undef CR_P
        float dt = 0.02f;
        float t_next = clampf(t + dt, 0.0f, 1.0f);
        float f2 = t_next * (float)(npts - 1);
        int j1 = (int)f2; if (j1 >= npts - 1) j1 = npts - 2;
        int j0 = j1 > 0 ? j1 - 1 : 0, j2 = j1 + 1, j3 = j1 + 2 < npts ? j1 + 2 : npts - 1;
        float v = f2 - (float)j1, v2 = v * v, v3_u = v2 * v;
        Vec3 p2;
        #define CR_P2(f_c) (0.5f * ((2.0f * pts[j1].f_c) + (-pts[j0].f_c + pts[j2].f_c) * v + \
            (2.0f * pts[j0].f_c - 5.0f * pts[j1].f_c + 4.0f * pts[j2].f_c - pts[j3].f_c) * v2 + \
            (-pts[j0].f_c + 3.0f * pts[j1].f_c - 3.0f * pts[j2].f_c + pts[j3].f_c) * v3_u))
        p2.x = CR_P2(x); p2.y = CR_P2(y); p2.z = CR_P2(z);
        #undef CR_P2
        Vec3 tang = v3_sub(p2, p);
        float tlen = sqrtf(tang.x * tang.x + tang.y * tang.y + tang.z * tang.z);
        if (tlen < 1e-5f) tang = v3(0.0f, 1.0f, 0.0f);
        else tang = v3(tang.x / tlen, tang.y / tlen, tang.z / tlen);
        if (fabsf(tang.x * up_ref.x + tang.y * up_ref.y + tang.z * up_ref.z) > 0.92f) {
            up_ref = v3(1.0f, 0.0f, 0.0f);
        }
        Vec3 side = v3_norm(v3_cross(up_ref, tang));
        Vec3 binorm = v3_cross(tang, side);
        float rad = r0 + (r1 - r0) * t;
        int base = g.vcount;
        for (int s = 0; s <= segs; ++s) {
            float a = ((float)s / (float)segs) * PI_F * 2.0f;
            float ca = cosf(a), sa = sinf(a);
            Vec3 vp = v3(
                p.x + (side.x * ca + binorm.x * sa) * rad,
                p.y + (side.y * ca + binorm.y * sa) * rad,
                p.z + (side.z * ca + binorm.z * sa) * rad
            );
            add_v(vp, (float)s / (float)segs, t, col);
        }
        if (i > 0) {
            int prev = base - (segs + 1);
            for (int s = 0; s < segs; ++s) {
                int a = prev + s, b = prev + s + 1;
                int c_v = base + s + 1, d = base + s;
                add_tri(a, c_v, b);
                add_tri(a, d, c_v);
            }
        }
    }
}

static void draw_scarf(const Mat4 *torso_xf, float neck_w, float shoulder_w, int style) {
    if (style <= SCARF_NONE || style >= SCARF_COUNT) return;

    /* Per-outfit collar ring sequence, 5-stripe hanging tail, and matching fringe color */
    static const uint32_t seq_santa[2]    = { 0xFFCC2424u, 0xFFF7F5F0u };
    static const uint32_t seq_elf[2]      = { 0xFF237D40u, 0xFFCC2424u };
    static const uint32_t seq_reindeer[6] = { 0xFF237D40u, 0xFF237D40u, 0xFF237D40u, 0xFFF7F5F0u, 0xFFD02828u, 0xFFF7F5F0u };
    static const uint32_t seq_frosty[2]   = { 0xFF8EC5E8u, 0xFFF7F8FCu };

    static const uint32_t tail_santa[5]    = { 0xFFF7F5F0u, 0xFFCC2424u, 0xFFF7F5F0u, 0xFFCC2424u, 0xFFCC2424u };
    static const uint32_t tail_elf[5]      = { 0xFFCC2424u, 0xFF237D40u, 0xFFCC2424u, 0xFF237D40u, 0xFF237D40u };
    static const uint32_t tail_reindeer[5] = { 0xFF237D40u, 0xFFF7F5F0u, 0xFFD02828u, 0xFFF7F5F0u, 0xFF237D40u };
    static const uint32_t tail_frosty[5]   = { 0xFFF7F8FCu, 0xFF8EC5E8u, 0xFFF7F8FCu, 0xFF8EC5E8u, 0xFF8EC5E8u };

    const uint32_t *seq = seq_santa;
    const uint32_t *tail_seq = tail_santa;
    int seq_len = 2, n_stripes = 26;
    uint32_t fringe_col = 0xFFBA1E1Eu;

    if (style == SCARF_ELF) {
        seq = seq_elf; tail_seq = tail_elf; seq_len = 2; n_stripes = 26; fringe_col = 0xFF1F7038u;
    } else if (style == SCARF_REINDEER) {
        seq = seq_reindeer; tail_seq = tail_reindeer; seq_len = 6; n_stripes = 36; fringe_col = 0xFF1F7038u;
    } else if (style == SCARF_FROSTY) {
        seq = seq_frosty; tail_seq = tail_frosty; seq_len = 2; n_stripes = 26; fringe_col = 0xFF7CB7DFu;
    }

    /* 1. Plush body-hugging curved neck warmer (conforms tightly to actual cat neck/shoulders) */
    mesh_reset();
    static const float prof_v[6]   = { 0.00f, 0.22f, 0.50f, 0.78f, 1.00f, 0.00f };
    static const float prof_pad[6] = { 0.012f, 0.095f, 0.072f, 0.098f, 0.012f, 0.012f };
    static const float prof_shd[6] = { 0.78f, 0.99f, 0.85f, 0.97f, 0.76f, 0.78f };

    for (int st = 0; st < n_stripes; ++st) {
        uint32_t col = seq[st % seq_len];
        for (int k = 0; k <= 1; ++k) {
            float phi = ((float)(st + k) / (float)n_stripes) * PI_F * 2.0f;
            float sp = sinf(phi), cp = cosf(phi);
            float drape = 0.5f + 0.5f * cp;
            float y_top = 1.72f - 0.075f * drape;
            float y_bot = 1.47f - 0.140f * drape;
            int rbase = g.vcount;
            for (int p = 0; p < 6; ++p) {
                float py = y_top + (y_bot - y_top) * prof_v[p];
                float rx, rz, zc;
                eval_body_slice(py, neck_w, shoulder_w, &rx, &rz, &zc);
                float crx = rx + prof_pad[p];
                float crz = rz + prof_pad[p];
                Vec3 pos = v3(sp * crx, py, zc + cp * crz);
                float side_sh = clampf(0.88f + 0.12f * cp, 0.72f, 1.0f);
                uint32_t vc = scale_col(col, prof_shd[p] * side_sh);
                add_v(pos, (float)(st + k) / (float)n_stripes, prof_v[p], vc);
            }
            if (k == 1) {
                int pbase = rbase - 6;
                for (int p = 0; p < 5; ++p) {
                    int a = pbase + p, b = rbase + p, c = rbase + p + 1, d = pbase + p + 1;
                    add_tri(a, b, c);
                    add_tri(a, c, d);
                }
            }
        }
    }
    draw_mesh(torso_xf, CULL_NONE, 0.0f, NULL, 1);

    /* 2. Wide, flat draped striped tail arching cleanly over the chest & right upper arm */
    mesh_reset();
    const int tail_stripes = 5;
    const int w_segs = 14;
    for (int st = 0; st < tail_stripes; ++st) {
        uint32_t sc = tail_seq[st];
        uint32_t dark_sc = scale_col(sc, 0.84f);
        for (int k = 0; k < 2; ++k) {
            float t = (float)(st + k) / (float)tail_stripes;
            float cy = 1.52f - t * 0.48f;
            float rx, rz, zc;
            eval_body_slice(cy, neck_w, shoulder_w, &rx, &rz, &zc);
            float cx = 0.27f + t * 0.14f;
            float hw = 0.165f + t * 0.030f;
            int base = g.vcount;
            for (int j = 0; j <= w_segs; ++j) {
                float a = ((float)j / (float)w_segs) * PI_F * 2.0f;
                float u_x = cosf(a);
                float u_z = sinf(a);
                float px = cx + hw * u_x;
                float nx = clampf(px / (rx > 0.05f ? rx : 0.05f), -0.94f, 0.94f);
                float z_surf = zc + rz * sqrtf(1.0f - nx * nx);
                /* Arm mesh reaches z ~0.68..0.74 around x=0.15..0.38; clear it where overlapping, hug chest outside */
                float arm_dx = (px - 0.26f) / 0.24f;
                float arm_bulge = clampf(1.0f - arm_dx * arm_dx, 0.0f, 1.0f);
                float z_clear = 0.62f + 0.09f * t + 0.07f * arm_bulge;
                float z_base = (z_surf + 0.08f) > z_clear ? (z_surf + 0.08f) : z_clear;
                float pz = z_base + (u_z > 0.0f ? 0.038f * u_z : 0.014f * u_z);
                uint32_t vc = (u_z < 0.0f) ? dark_sc : sc;
                add_v(v3(px, cy, pz), (float)j / (float)w_segs, t, vc);
            }
            if (k == 1) {
                int prev = base - (w_segs + 1);
                for (int j = 0; j < w_segs; ++j) {
                    int a = prev + j, b = prev + j + 1, c_v = base + j + 1, d = base + j;
                    add_tri(a, b, c_v);
                    add_tri(a, c_v, d);
                }
            }
        }
    }
    draw_mesh(torso_xf, CULL_NONE, 0.0f, NULL, 1);

    /* 3. 7 neat matching fringe tassels anchored cleanly at tail bottom */
    mesh_reset();
    float bot_y = 1.04f;
    float rx_b, rz_b, zc_b;
    eval_body_slice(bot_y, neck_w, shoulder_w, &rx_b, &rz_b, &zc_b);
    for (int f = 0; f < 7; ++f) {
        float u = ((float)f - 3.0f) * 0.056f;
        float bx = 0.41f + u;
        float nx = clampf(bx / (rx_b > 0.05f ? rx_b : 0.05f), -0.94f, 0.94f);
        float z_surf = zc_b + rz_b * sqrtf(1.0f - nx * nx);
        float arm_dx = (bx - 0.26f) / 0.24f;
        float arm_bulge = clampf(1.0f - arm_dx * arm_dx, 0.0f, 1.0f);
        float z_clear = 0.71f + 0.07f * arm_bulge;
        float bz = ((z_surf + 0.08f) > z_clear ? (z_surf + 0.08f) : z_clear) + 0.014f;
        append_3d_bar(v3(bx, bot_y + 0.015f, bz), v3(bx + 0.016f, bot_y - 0.11f, bz + 0.010f),
                      0.012f, 0.015f, fringe_col, scale_col(fringe_col, 0.80f));
    }
    draw_mesh(torso_xf, CULL_NONE, 0.0f, NULL, 1);
}

static void draw_reindeer_nose(const Mat4 *head_xf, int enabled) {
    if (!enabled) return;
    /* Plump glossy cherry-red Rudolph nose sitting neatly below glasses bridge */
    build_sphere(1.0f, 18, 12, 0xFFDC1E1Eu, 0, PI_F * 2.0f, 0, PI_F);
    Mat4 nose_xf = mat4_mul(*head_xf, mat4_mul(mat4_translate(0.0f, 0.025f, 0.720f), mat4_scale(0.112f, 0.100f, 0.095f)));
    draw_mesh(&nose_xf, CULL_BACK, 0.1f, NULL, 0);

    build_sphere(1.0f, 10, 8, 0xFFFFBABAu, 0, PI_F * 2.0f, 0, PI_F);
    Mat4 shine_xf = mat4_mul(*head_xf, mat4_mul(mat4_translate(-0.036f, 0.062f, 0.802f), mat4_scale(0.030f, 0.024f, 0.022f)));
    draw_mesh(&shine_xf, CULL_BACK, 0.2f, NULL, 0);
}

static void draw_headwear(const Mat4 *head_xf, int style) {
    if (style <= HAT_NONE || style >= HAT_COUNT) return;

    if (style == HAT_SANTA) {
        static const uint32_t santa_cuff[1] = { 0xFFF7F5F0u };
        static const ConeCtrl santa_cone[7] = {
            { 0.00f, 0.45f, -0.02f, 0.72f, 0.57f },
            { 0.04f, 0.72f, -0.03f, 0.59f, 0.47f },
            { 0.24f, 0.96f, -0.04f, 0.42f, 0.34f },
            { 0.58f, 1.04f, -0.04f, 0.26f, 0.22f },
            { 0.89f, 0.81f, -0.02f, 0.15f, 0.13f },
            { 1.03f, 0.45f,  0.02f, 0.07f, 0.07f },
            { 1.06f, 0.25f,  0.04f, 0.02f, 0.02f }
        };
        /* Relaxed curving red cap + arched brow/temple white cuff that clears glasses + big cheek pom-pom */
        build_arched_drooping_cone(santa_cone, 7, 0.45f, 0.31f, 0.03f, 20, 24, 0xFFCC2222u, 0xFFA21717u);
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        build_arched_cuff(0.45f, 0.31f, 0.035f, 0.095f, 0.120f, 0.016f, 10, 28, 10, santa_cuff, 1);
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        build_sphere(1.0f, 16, 12, 0xFFF7F5F0u, 0, PI_F * 2.0f, 0, PI_F);
        Mat4 pom_xf = mat4_mul(*head_xf, mat4_mul(mat4_translate(1.08f, 0.17f, 0.05f), mat4_scale(0.195f, 0.195f, 0.195f)));
        draw_mesh(&pom_xf, CULL_BACK, 0.0f, NULL, 0);
    }
    else if (style == HAT_ELF) {
        static const ConeCtrl elf_cone[7] = {
            {  0.00f, 0.44f, -0.02f, 0.72f, 0.57f },
            {  0.01f, 0.73f, -0.03f, 0.58f, 0.46f },
            {  0.18f, 1.00f, -0.04f, 0.39f, 0.32f },
            {  0.54f, 1.07f, -0.04f, 0.22f, 0.19f },
            {  0.88f, 0.84f, -0.01f, 0.11f, 0.10f },
            {  1.03f, 0.50f,  0.02f, 0.05f, 0.05f },
            {  1.06f, 0.33f,  0.04f, 0.02f, 0.02f }
        };
        /* Forest-green elf cap curving naturally rightward */
        build_arched_drooping_cone(elf_cone, 7, 0.44f, 0.30f, 0.025f, 20, 24, 0xFF227B3Eu, 0xFF195C2Eu);
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        /* Sculpted conformal crimson zigzag trim clearing glasses frames cleanly */
        mesh_reset();
        const int n_teeth = 10;
        uint32_t red_hi = 0xFFD82828u, red_lo = 0xFFB01C1Cu;
        for (int t = 0; t < n_teeth; ++t) {
            float p_c = ((float)t / (float)n_teeth) * PI_F * 2.0f;
            float p_l = (((float)t - 0.5f) / (float)n_teeth) * PI_F * 2.0f;
            float p_r = (((float)t + 0.5f) / (float)n_teeth) * PI_F * 2.0f;
            float y_l, rxl, rzl, y_c, rxc, rzc, y_r, rxr, rzr;
            eval_hat_arch(p_l, 0.44f, 0.30f, &y_l, &rxl, &rzl);
            eval_hat_arch(p_c, 0.44f, 0.30f, &y_c, &rxc, &rzc);
            eval_hat_arch(p_r, 0.44f, 0.30f, &y_r, &rxr, &rzr);

            float pad_b = 0.055f;
            float pad_v = 0.055f;
            float pad_p = 0.036f;
            Vec3 bl = v3((rxl + pad_b) * sinf(p_l), y_l, (rzl + pad_b) * cosf(p_l));
            Vec3 bm = v3((rxc + pad_b) * sinf(p_c), y_c, (rzc + pad_b) * cosf(p_c));
            Vec3 br = v3((rxr + pad_b) * sinf(p_r), y_r, (rzr + pad_b) * cosf(p_r));

            Vec3 vl_top = v3((rxl + pad_v) * sinf(p_l), y_l + 0.11f, (rzl + pad_v) * cosf(p_l));
            Vec3 vr_top = v3((rxr + pad_v) * sinf(p_r), y_r + 0.11f, (rzr + pad_v) * cosf(p_r));
            Vec3 pk     = v3((rxc + pad_p) * sinf(p_c), y_c + 0.29f, (rzc + pad_p) * cosf(p_c));

            int i_bl = add_v(bl, 0.0f, 0.0f, red_lo);
            int i_bm = add_v(bm, 0.5f, 0.0f, red_lo);
            int i_br = add_v(br, 1.0f, 0.0f, red_lo);
            int i_lt = add_v(vl_top, 0.0f, 0.45f, red_hi);
            int i_rt = add_v(vr_top, 1.0f, 0.45f, red_hi);
            int i_pk = add_v(pk, 0.5f, 1.0f, red_hi);

            add_tri(i_bl, i_bm, i_lt);
            add_tri(i_bm, i_rt, i_br);
            add_tri(i_lt, i_bm, i_pk);
            add_tri(i_bm, i_rt, i_pk);
        }
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        /* Prominent gold jingle bell beside right cheek */
        build_sphere(1.0f, 16, 12, 0xFFEBB632u, 0, PI_F * 2.0f, 0, PI_F);
        Mat4 bell_xf = mat4_mul(*head_xf, mat4_mul(mat4_translate(1.07f, 0.25f, 0.04f), mat4_scale(0.148f, 0.148f, 0.148f)));
        draw_mesh(&bell_xf, CULL_BACK, 0.0f, NULL, 0);

        mesh_reset();
        append_3d_bar(v3(0.98f, 0.19f, 0.165f), v3(1.15f, 0.21f, 0.165f), 0.015f, 0.02f, 0xFF4A3008u, 0xFF332005u);
        draw_mesh(head_xf, CULL_NONE, 0.1f, NULL, 1);

        build_sphere(1.0f, 8, 6, 0xFF4A3008u, 0, PI_F * 2.0f, 0, PI_F);
        Mat4 slit_dot = mat4_mul(*head_xf, mat4_mul(mat4_translate(1.07f, 0.20f, 0.178f), mat4_scale(0.028f, 0.028f, 0.020f)));
        draw_mesh(&slit_dot, CULL_BACK, 0.15f, NULL, 0);

        build_sphere(1.0f, 10, 8, 0xFFFFF6C8u, 0, PI_F * 2.0f, 0, PI_F);
        Mat4 bell_hi = mat4_mul(*head_xf, mat4_mul(mat4_translate(1.015f, 0.305f, 0.155f), mat4_scale(0.038f, 0.032f, 0.024f)));
        draw_mesh(&bell_hi, CULL_BACK, 0.15f, NULL, 0);
    }
    else if (style == HAT_REINDEER) {
        /* Crimson + gold trim headband arching cleanly over upper brow above glasses */
        static const Vec3 band_pts[7] = {
            { -0.54f, 0.42f, 0.15f },
            { -0.40f, 0.51f, 0.23f },
            { -0.20f, 0.58f, 0.27f },
            {  0.00f, 0.61f, 0.28f },
            {  0.20f, 0.58f, 0.27f },
            {  0.40f, 0.51f, 0.23f },
            {  0.54f, 0.42f, 0.15f }
        };
        Vec3 band_hi[7], band_gold[7];
        for (int i = 0; i < 7; ++i) {
            float sx_p = band_pts[i].x / 0.86f;
            float sy_p = band_pts[i].y / 0.66f;
            float sz_p = band_pts[i].z / 0.70f;
            float r = sqrtf(sx_p * sx_p + sy_p * sy_p + sz_p * sz_p);
            float sc = (r > 1e-4f) ? (1.032f / r) : 1.0f;
            band_hi[i] = v3(band_pts[i].x * sc, band_pts[i].y * sc, band_pts[i].z * sc);
            band_gold[i] = v3(band_pts[i].x * sc * 0.99f, band_pts[i].y * sc - 0.032f, band_pts[i].z * sc + 0.012f);
        }
        build_tapered_tube(band_hi, 7, 10, 0.042f, 0.042f, 0xFFB82222u);
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        build_tapered_tube(band_gold, 7, 8, 0.018f, 0.018f, 0xFFE6AC38u);
        draw_mesh(head_xf, CULL_NONE, 0.05f, NULL, 1);

        /* V-spreading chunky rounded cartoon reindeer antlers matching reference pose */
        for (int side = -1; side <= 1; side += 2) {
            float sx = (float)side;
            Vec3 stem[4] = {
                { sx * 0.20f, 0.58f,  0.03f },
                { sx * 0.34f, 0.82f,  0.00f },
                { sx * 0.48f, 1.02f, -0.01f },
                { sx * 0.54f, 1.15f,  0.01f }
            };
            build_tapered_tube(stem, 4, 12, 0.068f, 0.050f, 0xFF965A30u);
            draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

            Vec3 tine_in[3] = {
                { sx * 0.32f, 0.78f, 0.00f },
                { sx * 0.24f, 0.94f, 0.04f },
                { sx * 0.20f, 1.07f, 0.06f }
            };
            build_tapered_tube(tine_in, 3, 10, 0.054f, 0.046f, 0xFF965A30u);
            draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

            Vec3 tine_out[3] = {
                { sx * 0.41f, 0.89f, -0.01f },
                { sx * 0.56f, 0.94f, -0.01f },
                { sx * 0.65f, 1.04f,  0.01f }
            };
            build_tapered_tube(tine_out, 3, 10, 0.054f, 0.045f, 0xFF965A30u);
            draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

            const Vec3 tips[3] = { stem[3], tine_in[2], tine_out[2] };
            const float cap_r[3] = { 0.052f, 0.048f, 0.047f };
            build_sphere(1.0f, 10, 8, 0xFF9C6036u, 0, PI_F * 2.0f, 0, PI_F);
            for (int ti = 0; ti < 3; ++ti) {
                Mat4 tx = mat4_mul(*head_xf, mat4_mul(mat4_translate(tips[ti].x, tips[ti].y, tips[ti].z), mat4_scale(cap_r[ti], cap_r[ti], cap_r[ti])));
                draw_mesh(&tx, CULL_BACK, 0.0f, NULL, 0);
            }
        }
    }
    else if (style == HAT_BEANIE) {
        static const uint32_t frosty_cuff[2] = { 0xFFF7F8FCu, 0xFFEAEFF6u };

        /* 1. Arched white ribbed folded cuff clearing top of glasses frames */
        build_arched_cuff(0.45f, 0.31f, 0.030f, 0.088f, 0.115f, 0.0f, 1, 28, 10, frosty_cuff, 2);
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        /* 2. Soft low-rounded pastel sky-blue knit dome with 8 subtle seam ribs */
        mesh_reset();
        const int segs = 32;
        const int rings = 12;
        uint32_t sky_col = 0xFF96CBEAu;
        uint32_t top_col = 0xFFB0DAF4u;
        uint32_t seam_col = 0xFF74ABD2u;
        for (int i = 0; i <= rings; ++i) {
            float t = (float)i / (float)rings;
            float ang = t * (PI_F * 0.5f);
            float ca = cosf(ang), sa = sinf(ang);
            int base = g.vcount;
            for (int j = 0; j <= segs; ++j) {
                float phi = ((float)j / (float)segs) * PI_F * 2.0f;
                float sp = sinf(phi), cp = cosf(phi);
                float ya, rx_h, rz_h;
                eval_hat_arch(phi, 0.45f, 0.31f, &ya, &rx_h, &rz_h);
                float bx = (rx_h + 0.025f) * sp;
                float bz = (rz_h + 0.025f) * cp;
                float by = ya + 0.05f;

                float r_scale = 0.96f * ca + 0.04f;
                float vx_d = 0.77f * r_scale * sp;
                float vz_d = -0.01f + 0.61f * r_scale * cp;
                float vy_d = 0.44f + 0.50f * sa;

                float b_w = 1.0f - smoothstepf(0.0f, 0.40f, t);
                float vx = vx_d + (bx - vx_d) * b_w;
                float vy = vy_d + (by - vy_d) * b_w;
                float vz = vz_d + (bz - vz_d) * b_w;
                if (i == rings) { vx = 0.0f; vz = -0.01f; vy = 0.94f; }

                float seam_p = fabsf(sinf(phi * 4.0f));
                float is_seam = seam_p < 0.14f ? (1.0f - seam_p / 0.14f) : 0.0f;
                uint32_t vc = lerp_col(sky_col, top_col, t * 0.65f);
                vc = lerp_col(vc, seam_col, is_seam * (1.0f - t * 0.45f) * 0.72f);
                add_v(v3(vx, vy, vz), (float)j / (float)segs, t, vc);
            }
            if (i > 0) {
                int prev = base - (segs + 1);
                for (int j = 0; j < segs; ++j) {
                    int a = prev + j, b = prev + j + 1, c_v = base + j + 1, d = base + j;
                    add_tri(a, b, c_v);
                    add_tri(a, c_v, d);
                }
            }
        }
        draw_mesh(head_xf, CULL_NONE, 0.0f, NULL, 1);

        /* 3. Big fluffy white crown pom-pom */
        build_sphere(1.0f, 16, 12, 0xFFF7F8FCu, 0, PI_F * 2.0f, 0, PI_F);
        Mat4 pom_xf = mat4_mul(*head_xf, mat4_mul(mat4_translate(0.0f, 1.04f, -0.01f), mat4_scale(0.215f, 0.205f, 0.215f)));
        draw_mesh(&pom_xf, CULL_BACK, 0.0f, NULL, 0);
    }
}

static void draw_eyewear(const Mat4 *head_xf, const MisoState *s, float eye_y, float eye_spread) {
    if (s->opts.glasses_style != GLASSES_NONE && s->glasses_t < 0.90f) {
        draw_eyewear_instance(head_xf, s->opts.glasses_style, s->opts.glasses_color, eye_y, eye_spread, 1.0f);
    }
    if (s->glasses_t > 0.02f) {
        draw_eyewear_instance(head_xf, GLASSES_SUNGLASSES, GCOL_BLACK, eye_y, eye_spread, s->glasses_t);
    }
}

void miso_render_trim(int free_cache) {
    if (free_cache) {
        for (int i = 0; i < GLYPH_CACHE_MAX; ++i) {
            if (g.glyph_cache[i].alpha) {
                free(g.glyph_cache[i].alpha);
                g.glyph_cache[i].alpha = NULL;
                g.glyph_cache[i].text[0] = 0;
                g.glyph_cache[i].font_px = 0;
            }
        }
        g.glyph_count = 0;
        g.glyph_next = 0;
        free(g.rec_verts);   g.rec_verts = NULL;   g.rec_vcap = g.rec_vcount = 0;
        free(g.rec_indices); g.rec_indices = NULL; g.rec_icap = g.rec_icount = 0;
        free(g.batches);     g.batches = NULL;     g.batch_cap = g.batch_count = 0;
    }
}

void miso_render_shutdown(void) {
    miso_render_trim(1);
    free(g.color);      g.color = NULL;
    free(g.depth);      g.depth = NULL;
    free(g.alpha_copy); g.alpha_copy = NULL;
    g.rw = g.rh = g.band_h = g.out_w = g.out_h = 0;
}

/* --- Main scene render --- */
void miso_render_scene(uint32_t *destination, int width, int height, const MisoState *s, uint64_t now) {
    int rw = width * 2;
    int rh = height * 2;
    int band_h = rh < BAND_SSAA_H ? rh : BAND_SSAA_H;
    if (g.rw != rw || g.band_h != band_h) {
        free(g.color);
        free(g.depth);
        g.color = (uint32_t *)malloc((size_t)rw * (size_t)band_h * sizeof(uint32_t));
        g.depth = (uint16_t *)malloc((size_t)rw * (size_t)band_h * sizeof(uint16_t));
        g.band_h = band_h;
    }
    g.rw = rw;
    g.rh = rh;
    if (g.out_w != width || g.out_h != height) {
        free(g.alpha_copy);
        g.alpha_copy = (uint8_t *)malloc((size_t)width * (size_t)height);
        g.out_w = width;
        g.out_h = height;
    }
    if (!g.color || !g.depth || !g.alpha_copy) return;

    int coat_idx = s->opts.coat;
    if (coat_idx < 0 || coat_idx >= COAT_COUNT) coat_idx = 0;
    const CoatSpec *coat = &COATS[coat_idx];
    ensure_coat_textures(coat_idx);

    int eye_idx = s->opts.eye_color;
    if (eye_idx < 0 || eye_idx >= EYE_COUNT) eye_idx = EYE_DEFAULT;
    uint32_t eye_l = eye_idx == EYE_DEFAULT ? coat->eye  : EYE_SPECS[eye_idx].left;
    uint32_t eye_r = eye_idx == EYE_DEFAULT ? coat->eye2 : EYE_SPECS[eye_idx].right;
    uint32_t shut_l = coat->shut;
    uint32_t shut_r = coat->shut;

    g.rec_vcount = 0;
    g.rec_icount = 0;
    g.batch_count = 0;
    if (++g.frame_id == 0) g.frame_id = 1;

    setup_camera(s->spin, rw, rh, s->opts.hat_style != HAT_NONE);

    const float body_w = 0.86f, body_h = 0.98f, neck_w = 1.31f, shoulder_w = 1.15f;
    const float head_size = 0.86f, head_w = 0.94f, head_h = 1.01f;
    const float ear_size = 1.05f, ear_spread = 0.95f;
    const float eye_size = 1.20f, eye_spread = 0.90f, eye_y = 0.31f, eye_tilt = -0.08f;
    const float foot_size = 0.89f, tail_thick = 0.73f, leg_thick = 0.97f;
    int asleep = (s->sleep_at_ms && now > s->sleep_at_ms);

    float breath = sinf(s->phase);
    float bounce_p = (s->bounce_at_ms && now >= s->bounce_at_ms) ? (float)(now - s->bounce_at_ms) / 420.0f : 2.0f;
    float bounce = (bounce_p < 1.0f) ? sinf(PI_F * bounce_p) : 0.0f;
    float jolt = (s->jolt_at_ms && now >= s->jolt_at_ms) ? 0.03f * expf(-(float)(now - s->jolt_at_ms) / 55.0f) : 0.0f;

    float y_squash = 1.0f - 0.16f * s->low;
    float body_sx = body_w * (1.0f + breath * 0.012f - bounce * 0.03f);
    float body_sy = body_h * y_squash * (1.0f + breath * 0.012f + bounce * 0.05f - s->thump * 0.012f);
    float body_sz = 1.0f + breath * 0.02f;

    float shear_x = s->sx + s->thump * s->thump_side * 0.012f;
    float shear_z = s->fwd;
    Mat4 shear_m = {{
        1, 0, 0, 0,
        shear_x, 1.0f - shear_z * shear_z * 0.35f, shear_z, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    }};

    /* 1. Keyboard: pure 2-tier sculpted housing, recessed switch plate, and tapered mechanical keycaps */
    float bx = s->opts.left_mouse ? 0.2825f : -0.2825f;
    if (s->opts.show_keyboard) {
        Mat4 kb_base = mat4_translate(bx, -jolt, 1.358f);
        build_chamfer_slab(2.94f, 1.04f, 0.11f, 2.86f, 0.99f, 0.095f, -0.004f, 0.102f,
                           RGBX(0x282a25), RGBX(0x1f211c));
        draw_mesh(&kb_base, CULL_BACK, 0.0f, NULL, 1);

        Mat4 kb_well = mat4_translate(bx, 0.056f - jolt, 1.362f);
        build_chamfer_slab(2.74f, 0.89f, 0.05f, 2.74f, 0.89f, 0.05f, 0.0f, 0.022f,
                           RGBX(0x141512), RGBX(0x141512));
        draw_mesh(&kb_well, CULL_BACK, 0.05f, NULL, 0);

        const MisoKeyDef *kdefs = miso_key_defs();
        uint32_t glow_col = RGBX(0xb8d668);
        for (int k = 0; k < MISO_KEY_COUNT; ++k) {
            const MisoKeyDef *kd = &kdefs[k];
            uint32_t base_col = kd->kind == KEY_ACCENT ? RGBX(0xf4b35b) :
                               (kd->kind == KEY_MOD ? RGBX(0xe8e5da) : RGBX(0xfcfbf6));
            uint32_t top_col = lerp_col(base_col, glow_col, s->keys[k].glow);
            float ky = 0.058f - (s->keys[k].down ? 0.044f : 0.0f) - jolt;
            float kw = kd->width * 0.18f - 0.028f;
            float kd_z = 0.18f - 0.028f;
            float top_w = kw - 0.036f;
            float top_d = kd_z - 0.040f;
            if (top_w < 0.06f) top_w = kw * 0.72f;
            if (top_d < 0.06f) top_d = kd_z * 0.72f;
            Mat4 km = mat4_translate(bx + kd->ox, ky, kd->z);
            build_chamfer_slab(kw, kd_z, 0.030f, top_w, top_d, 0.022f, -0.005f, 0.092f,
                               top_col, top_col);
            draw_mesh(&km, CULL_BACK, 0.12f, NULL, 1);

            if (s->opts.show_cap_letters) {
                const wchar_t *klabel = s->key_labels[k][0] ? s->key_labels[k] : kd->label;
                if (kd->scan == 0x39 && !kd->extended) klabel = L"\x2014"; /* clean minimalist spacebar dash */
                else if (!kd->printable && kd->scan == 0x0e) klabel = L"\x2190";
                else if (!kd->printable && kd->scan == 0x0f) klabel = L"TAB";
                else if (!kd->printable && kd->scan == 0x3a) klabel = L"CAPS";
                else if (!kd->printable && kd->scan == 0x1c) klabel = L"ENTER";
                else if (!kd->printable && (kd->scan == 0x2a || kd->scan == 0x36)) klabel = L"SHIFT";
                else if (!kd->printable && kd->scan == 0x1d) klabel = L"CTRL";
                else if (!kd->printable && (kd->scan == 0x5b || kd->scan == 0x5c)) klabel = L"WIN";
                else if (!kd->printable && kd->scan == 0x38) klabel = L"ALT";

                uint8_t *ga = NULL;
                int gw = 0, gh = 0;
                int fpx = 22;
                if (get_glyph_bitmap_ex(klabel, fpx, 1, &ga, &gw, &gh)) {
                    float avail_w = top_w * (wcslen(klabel) > 1 ? 0.80f : 0.70f);
                    float avail_h = top_d * 0.62f;
                    float aspect_g = (float)gw / (float)(gh > 0 ? gh : 1);
                    float pw = avail_h * aspect_g;
                    float ph = avail_h;
                    if (pw > avail_w) {
                        pw = avail_w;
                        ph = pw / aspect_g;
                    }
                    float hx = pw * 0.5f, hz = ph * 0.5f;
                    mesh_reset();
                    add_v(v3(-hx, 0.0935f, -hz - 0.005f), 0.0f, 0.0f, 0);
                    add_v(v3( hx, 0.0935f, -hz - 0.005f), 1.0f, 0.0f, 0);
                    add_v(v3( hx, 0.0935f,  hz - 0.005f), 1.0f, 1.0f, 0);
                    add_v(v3(-hx, 0.0935f,  hz - 0.005f), 0.0f, 1.0f, 0);
                    add_tri(0, 1, 2);
                    add_tri(0, 2, 3);
                    uint32_t ink = kd->kind == KEY_ACCENT ? RGBX(0x523714) : RGBX(0x4c483f);
                    draw_mesh_cap(&km, CULL_NONE, 0.28f, ga, gw, gh, ink);
                }
            }
        }
    }

    /* 2. Mouse */
    float mouse_sign = s->opts.left_mouse ? 1.0f : -1.0f;
    float mx = (-1.795f + 0.2825f) * mouse_sign +
               (mouse_sign > 0 ? (s->wig_x < 0.05f ? s->wig_x : 0.05f) : (s->wig_x > -0.05f ? s->wig_x : -0.05f));
    float mz = 1.08f + s->wig_z;
    int has_mouse_active = s->opts.show_mouse && !asleep && s->last_mouse_ms && (now >= s->last_mouse_ms) && (now - s->last_mouse_ms < 1600);
    if (s->opts.show_mouse) {
        Mat4 mpos = mat4_translate(mx, 0.1f, mz);
        int mid_glow = s->mouse_down && has_mouse_active && ((s->btn_mask & 4) || !(s->btn_mask & 3));
        uint32_t m_col = mid_glow ? RGBX(0xf2b25c) : RGBX(0xfbfbf3);
        Mat4 ms = mat4_mul(mpos, mat4_scale(0.70f, 0.42f, 1.20f));
        build_sphere(0.30f, 20, 14, m_col, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&ms, CULL_BACK, 0.0f, NULL, 0);

        Mat4 mo = mat4_mul(mpos, mat4_scale(0.77f, 0.47f, 1.27f));
        build_sphere(0.30f, 20, 14, RGBX(0x1c1d1a), 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&mo, CULL_FRONT, 0.0f, NULL, 0);

        if (s->mouse_down && has_mouse_active && (s->btn_mask & 1)) {
            build_sphere(0.303f, 12, 8, RGBX(0xf2b25c), PI_F * 0.5f, PI_F * 0.5f, 0.0f, 1.5f);
            draw_mesh(&ms, CULL_NONE, 0.4f, NULL, 0);
        }
        if (s->mouse_down && has_mouse_active && (s->btn_mask & 2)) {
            build_sphere(0.303f, 12, 8, RGBX(0xf2b25c), 0.0f, PI_F * 0.5f, 0.0f, 1.5f);
            draw_mesh(&ms, CULL_NONE, 0.4f, NULL, 0);
        }

        Mat4 seam = mat4_translate(mx, 0.215f, mz + 0.24f);
        build_box(0.018f, 0.02f, 0.16f, RGBX(0x1c1d1a));
        draw_mesh(&seam, CULL_BACK, 0.4f, NULL, 0);

        int wheel_active = s->last_wheel_ms && (now >= s->last_wheel_ms) && (now - s->last_wheel_ms < 260);
        float wheel_sy = wheel_active ? 1.4f : 1.0f;
        float wheel_rx = (wheel_active && now >= s->wheel_at_ms)
            ? sinf(clampf((float)(now - s->wheel_at_ms) / 170.0f, 0.0f, 1.0f) * PI_F) * 0.4f * (float)s->wheel_dir : 0.0f;
        Mat4 wm = mat4_mul(mat4_translate(mx, 0.222f, mz + 0.16f),
                           mat4_mul(mat4_rot_xyz(wheel_rx, 0, 0), mat4_scale(1.0f, wheel_sy, 1.0f)));
        build_box(0.048f, 0.036f, 0.10f, RGBX(0xf2b25c));
        draw_mesh(&wm, CULL_BACK, 0.5f, NULL, 0);
    }

    /* 3. Cat body, back feet, and tail */
    Mat4 body_root = mat4_translate(0.0f, 0.0f, 0.08f);
    Mat4 torso_xf = mat4_mul(body_root, mat4_mul(shear_m, mat4_scale(body_sx, body_sy, body_sz)));
    build_body_mesh(neck_w, shoulder_w);
    draw_mesh(&torso_xf, CULL_NONE, 0.0f, g.body_tex, 0);
    draw_scarf(&torso_xf, neck_w, shoulder_w, s->opts.scarf_style);

    for (int side_i = 0; side_i < 2; ++side_i) {
        float side = side_i ? 1.0f : -1.0f;
        Mat4 fp = mat4_mul(body_root, mat4_mul(mat4_translate(side * 0.6f * body_w, 0.10f, 0.25f),
                           mat4_scale(foot_size, foot_size, foot_size)));
        Mat4 fl = mat4_mul(fp, mat4_mul(mat4_translate(0, -0.012f, 0.022f), mat4_scale(0.216f, 0.118f, 0.325f)));
        build_sphere(1.0f, 18, 12, coat->line, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&fl, CULL_FRONT, 0.0f, NULL, 0);
        Mat4 fc = mat4_mul(fp, mat4_scale(0.20f, 0.11f, 0.31f));
        build_sphere(1.0f, 18, 12, coat->patch, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&fc, CULL_BACK, 0.0f, NULL, 0);
    }

    {
        static const Vec3 awake_pts[6] = {
            {0.30f, 0.36f, -0.75f}, {0.82f, 0.20f, -0.64f}, {1.16f, 0.30f, -0.50f},
            {1.30f, 0.58f, -0.42f}, {1.46f, 0.80f, -0.37f}, {1.66f, 0.87f, -0.35f}
        };
        static const Vec3 sleep_pts[6] = {
            {0.30f, 0.36f, -0.75f}, {0.84f, 0.15f, -0.62f}, {1.22f, 0.12f, -0.42f},
            {1.44f, 0.12f, -0.10f}, {1.46f, 0.12f,  0.26f}, {1.30f, 0.12f,  0.52f}
        };
        float td = s->tail_down * s->tail_down * (3.0f - 2.0f * s->tail_down);
        float amp = s->tail_amp;
        float lift = s->tail_lift;
        float ph = s->tail_phase;
        Vec3 tpts[6];
        for (int i = 0; i < 6; ++i) {
            tpts[i] = v3_lerp(awake_pts[i], sleep_pts[i], td);
            float t = (float)i / 5.0f;
            float env = t * (0.35f + 0.65f * t) * (1.0f - td * 0.90f);
            float w1 = sinf(ph - t * 2.4f);
            float w2 = sinf(ph * 1.7f - t * 3.8f) * 0.28f;
            float w3 = cosf(ph * 0.85f - t * 2.0f);
            tpts[i].x += (w1 + w2) * amp * 0.34f * env;
            tpts[i].y += lift * t * (1.0f - td) + fabsf(w1) * amp * 0.11f * env +
                         sinf(s->phase) * 0.018f * t;
            tpts[i].z += w3 * amp * 0.16f * env;
        }
        float tail_rz = (sinf(ph * 0.5f) * 0.07f * amp + sinf(s->phase * 0.7f) * 0.03f) * (1.0f - td);
        Mat4 tail_xf = mat4_mul(body_root, mat4_rot_xyz(0, 0, tail_rz));
        build_catmull_tube(tpts, 6, v3(0, 0, 1), tail_thick, coat->tail);
        draw_mesh(&tail_xf, CULL_BACK, 0.0f, NULL, 0);
    }

    /* 4. Front legs & paws */
    for (int h = 0; h < 2; ++h) {
        float side = h == HAND_L ? -1.0f : 1.0f;
        Vec3 shoulder = v3(side * 0.25f, 1.5f * body_h, 0.19f);
        shoulder.x += shear_x * shoulder.y;
        shoulder.z += shear_z * shoulder.y;
        shoulder.y = shoulder.y * (1.0f - shear_z * shear_z * 0.35f) * y_squash + breath * 0.02f + bounce * 0.06f;

        Vec3 paw_p = v3(s->paws[h].pos[0], s->paws[h].pos[1], s->paws[h].pos[2]);
        Vec3 elbow_end = v3(paw_p.x, paw_p.y + 0.05f * foot_size, paw_p.z - 0.1f * foot_size);
        float dx = elbow_end.x - shoulder.x, dz = elbow_end.z - shoulder.z;
        float dy = shoulder.y - elbow_end.y;
        float drop = clampf(1.0f - dy / 1.25f, 0.0f, 1.0f);
        float span = hypotf(dx, dz);
        Vec3 ctrl = v3(
            shoulder.x + dx * 0.5f + side * (0.10f * drop + 0.04f * span),
            elbow_end.y + dy * (0.5f - 0.35f * drop) + 0.16f * span,
            shoulder.z + dz * 0.5f + 0.08f + 0.45f * drop + 0.10f * span
        );
        float reach_t = smoothstepf(0.6f, 1.0f, span);
        float high_t = smoothstepf(0.25f, 0.7f, paw_p.y);
        float ctrl_z_min = elbow_end.z + 0.32f;
        if (ctrl_z_min > ctrl.z) ctrl.z = lerpf(ctrl_z_min, ctrl.z, reach_t > high_t ? reach_t : high_t);

        Mat4 id = mat4_identity();
        float rim_thick = lerpf(0.022f, 0.012f, reach_t > high_t ? reach_t : high_t);

        build_quad_tube(shoulder, ctrl, elbow_end, v3(1, 0, 0), leg_core_rad, 0.16f * leg_thick, leg_color, coat);
        draw_mesh(&id, CULL_BACK, 0.0f, NULL, 1);

        build_quad_tube(shoulder, ctrl, elbow_end, v3(1, 0, 0), leg_rim_rad, rim_thick, leg_line_color, coat);
        draw_mesh(&id, CULL_FRONT, 0.0f, NULL, 0);

        float r0 = leg_core_rad(0.0f, 0.16f * leg_thick) * 1.02f;
        Mat4 sr = mat4_mul(mat4_translate(shoulder.x, shoulder.y, shoulder.z), mat4_scale(r0, r0, r0));
        build_sphere(1.0f, 16, 12, coat->leg_top, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&sr, CULL_BACK, 0.0f, NULL, 0);

        Mat4 fp = mat4_mul(mat4_translate(paw_p.x, paw_p.y, paw_p.z), mat4_scale(foot_size, foot_size, foot_size));
        Mat4 fl = mat4_mul(fp, mat4_mul(mat4_translate(0, -0.012f - 0.024f * high_t, 0.022f * (1.0f - high_t)),
                           mat4_scale(0.216f - 0.01f * high_t, 0.118f, 0.325f - 0.01f * high_t)));
        build_sphere(1.0f, 18, 12, coat->line, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&fl, CULL_FRONT, 0.0f, NULL, 0);
        Mat4 fc = mat4_mul(fp, mat4_scale(0.20f, 0.11f, 0.31f));
        build_sphere(1.0f, 18, 12, coat->patch, 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&fc, CULL_BACK, 0.0f, NULL, 0);
    }

    /* 5. Head, ears, eyes, whiskers, tabby marks, mouth/tongue, sunglasses */
    float head_y = (2.3f * body_h + 0.02f) * y_squash + breath * 0.018f + bounce * 0.09f -
                   (asleep ? 0.14f : 0.0f) - s->thump * 0.02f;
    float head_z = 0.1f - shear_z * 0.5f;
    Mat4 un_shear = {{
        1, 0, 0, 0,
        -shear_x, 1, -shear_z, 0,
        0, 0, 1, 0,
        shear_x * head_y, 0, shear_z * head_y, 1
    }};
    Mat4 head_xf = mat4_mul(
        body_root,
        mat4_mul(shear_m,
        mat4_mul(un_shear,
        mat4_mul(mat4_translate(0.0f, head_y, head_z),
        mat4_mul(mat4_rot_xyz(s->nod + s->thump * 0.05f, s->turn + s->shake, s->tilt),
                 mat4_scale(head_size * head_w, head_size * head_h, head_size)))))
    );

    Mat4 head_ball = mat4_mul(head_xf, mat4_scale(0.86f, 0.66f, 0.70f));
    build_sphere(1.0f, 32, 22, 0xFFFFFFFFu, 0, PI_F * 2.0f, 0, PI_F);
    draw_mesh(&head_ball, CULL_BACK, 0.0f, g.head_tex, 0);

    int hide_ears = (s->opts.hat_style == HAT_SANTA || s->opts.hat_style == HAT_ELF || s->opts.hat_style == HAT_BEANIE);
    float ear_tw = s->ear_tw;
    float ear_breath = sinf(s->phase * 0.9f) * 0.025f * (asleep ? 0.4f : 1.0f);
    float happy_ear = s->lid_dir < 0.0f ? 0.2f * smoothstepf(0.5f, 1.0f, s->lid) : 0.0f;
    if (!hide_ears) {
        for (int ei = 0; ei < 2; ++ei) {
            float es = ei ? 1.0f : -1.0f;
            float rz = es < 0 ? (0.24f + happy_ear + ear_tw + ear_breath) : (-0.24f - happy_ear - ear_tw * 0.5f - ear_breath);
            Mat4 em = mat4_mul(head_xf, mat4_mul(mat4_translate(es * 0.46f * ear_spread, 0.30f, -0.04f),
                               mat4_mul(mat4_rot_xyz(0, 0, rz), mat4_scale(ear_size, ear_size, ear_size))));
            Mat4 eo = mat4_mul(em, mat4_scale(1.0f, 1.0f, 0.5f));
            build_ear_outer(coat->ear);
            draw_mesh(&eo, CULL_NONE, 0.0f, NULL, 0);
            build_ear_inner(coat->inner);
            draw_mesh(&em, CULL_NONE, 0.3f, NULL, 0);
        }
    }

    if (!hide_ears && (coat->pattern & PAT_TABBY)) {
        static const float fx[3] = { -0.2f, 0.0f, 0.2f };
        for (int i = 0; i < 3; ++i) {
            float cy = clampf(eye_y + 0.3f, 0.34f, 0.5f) - fabsf(fx[i]) * 0.25f;
            build_head_decal(fx[i] * 0.8f, cy, 0.04f, 0.09f, 0.0f, 0.006f, coat->stripe);
            draw_mesh(&head_xf, CULL_NONE, 0.4f, NULL, 0);
        }
    }

    float ex = 0.37f * eye_spread;
    float ew = 0.205f * eye_size;
    float eh = ew * 0.74f;
    float lid = s->lid;
    float ldir = s->lid_dir;
    int is_happy_lid = ldir < 0.0f;
    int is_shut = lid > 0.7f;
    float pupil_scale = ((s->last_key_ms && now >= s->last_key_ms && now - s->last_key_ms < 1000) ? 1.25f : 1.0f) * s->pupil;

    for (int side_i = 0; side_i < 2; ++side_i) {
        float es = side_i ? 1.0f : -1.0f;
        uint32_t iris_col = side_i == 0 ? eye_l : eye_r;
        uint32_t shut_col = side_i == 0 ? shut_l : shut_r;
        float cur_eh = eh * lerpf(1.0f, is_happy_lid ? 0.7f : 0.3f, smoothstepf(0.0f, 0.8f, lid));
        float close_drop = is_happy_lid ? (ldir * cur_eh * 0.42f - eh * 0.32f) : (ldir * cur_eh * 0.7f - eh * 0.56f);
        float cur_ey = eye_y + close_drop * smoothstepf(0.35f, 0.7f, lid);
        float iris_w = ew * (is_shut ? (is_happy_lid ? 0.8f : 0.92f) : 1.0f);
        build_head_decal(es * ex, cur_ey, iris_w, cur_eh, es * eye_tilt, 0.008f, is_shut ? shut_col : iris_col);
        draw_mesh(&head_xf, CULL_NONE, 0.5f, NULL, 0);

        if (lid < 0.45f) {
            float prx = ew * 0.30f * pupil_scale;
            float lim_x = ew * 0.9f - prx; if (lim_x < 0.0f) lim_x = 0.0f;
            float gx = clampf(s->gaze_x * ew * 0.42f, -lim_x, lim_x);
            float hchord = cur_eh * sqrtf(clampf(1.0f - powf((fabsf(gx) + prx * 0.7f) / ew, 2.0f), 0.0f, 1.0f));
            float pry = ew * 0.62f < hchord * 0.68f ? ew * 0.62f : hchord * 0.68f;
            float lim_y = hchord - pry; if (lim_y < 0.0f) lim_y = 0.0f;
            float gy = clampf(-s->gaze_y * eh * 0.34f, -lim_y, lim_y);
            build_head_decal(es * ex + gx, cur_ey + gy, prx, pry, es * eye_tilt * 0.5f, 0.013f, RGBX(0x0b0b0b));
            draw_mesh(&head_xf, CULL_NONE, 0.8f, NULL, 0);
        }
        if (is_shut) {
            build_head_decal(es * ex, cur_ey + ldir * cur_eh * (is_happy_lid ? 0.32f : 0.6f),
                             ew * (is_happy_lid ? 0.8f : 1.08f), cur_eh, es * eye_tilt, 0.018f, coat->lid);
            draw_mesh(&head_xf, CULL_NONE, 1.1f, NULL, 0);
        }
        float blush = is_happy_lid ? smoothstepf(0.5f, 1.0f, lid) : 0.0f;
        if (blush > 0.02f) {
            build_head_decal(es * ex * 1.38f, eye_y - ew * 1.58f, ew * 0.44f * blush, ew * 0.24f * blush, 0.0f, 0.019f, RGBX(0xf08f9c));
            draw_mesh(&head_xf, CULL_NONE, 1.2f, NULL, 0);
        }
    }

    if (s->act == ACT_YAWN && s->act_until_ms > now) {
        float yp = clampf(1.0f - (float)(s->act_until_ms - now) / 1900.0f, 0.0f, 1.0f);
        float yt = powf(sinf(yp * PI_F), 0.7f);
        if (yt > 0.04f) {
            build_head_decal(0.0f, -0.29f - 0.05f * yt, 0.03f + 0.085f * yt, 0.01f + 0.14f * yt, 0.0f, 0.012f, RGBX(0xd8667c));
            draw_mesh(&head_xf, CULL_NONE, 0.9f, NULL, 0);
        }
    }

    if (s->act == ACT_LICK && s->paws[s->opts.left_mouse ? HAND_R : HAND_L].mode == PAW_LICK) {
        float lt = sinf((float)now / 140.0f);
        float ts = s->opts.left_mouse ? 1.0f : -1.0f;
        Mat4 tm = mat4_mul(head_xf, mat4_mul(mat4_translate(ts * 0.05f, -0.35f - 0.05f * lt, 0.65f),
                           mat4_scale(0.068f, 0.092f + 0.03f * lt, 0.055f)));
        build_sphere(1.0f, 12, 10, RGBX(0xf08a98), 0, PI_F * 2.0f, 0, PI_F);
        draw_mesh(&tm, CULL_BACK, 0.2f, NULL, 0);
    }

    for (int side_i = 0; side_i < 2; ++side_i) {
        float ws = side_i ? 1.0f : -1.0f;
        for (int wi = 0; wi < 3; ++wi) {
            float wx = ws * 0.40f;
            float wy = eye_y * 0.35f - 0.20f + 0.08f - (float)wi * 0.085f;
            float wz = 0.70f * sqrtf(clampf(1.0f - (wx / 0.86f) * (wx / 0.86f) - (wy / 0.66f) * (wy / 0.66f), 0.03f, 1.0f)) + 0.008f;
            Mat4 wm = mat4_mul(head_xf, mat4_mul(mat4_translate(wx, wy, wz),
                               mat4_mul(mat4_rot_xyz(0, -ws * 0.52f, ws * (0.20f - (float)wi * 0.20f)),
                                        mat4_scale(0.78f, 0.78f, 0.78f))));
            Vec3 wp0 = v3(0, 0, 0), wp1 = v3(ws * 0.24f, 0.005f, 0), wp2 = v3(ws * 0.44f, -0.075f, 0);
            mesh_reset();
            for (int seg = 0; seg < 6; ++seg) {
                float t0 = (float)seg / 6.0f, t1 = (float)(seg + 1) / 6.0f;
                float u0 = 1.0f - t0, u1 = 1.0f - t1;
                Vec3 a = v3_add(v3_add(v3_mul(wp0, u0 * u0), v3_mul(wp1, 2.0f * u0 * t0)), v3_mul(wp2, t0 * t0));
                Vec3 b = v3_add(v3_add(v3_mul(wp0, u1 * u1), v3_mul(wp1, 2.0f * u1 * t1)), v3_mul(wp2, t1 * t1));
                uint32_t wc = seg < 3 ? coat->whisker : coat->whisker_out;
                Vec3 d = v3_norm(v3_sub(b, a));
                Vec3 n = v3_norm(v3_cross(d, v3(0, 0, 1)));
                if (v3_dot(n, n) < 0.1f) n = v3(0, 1, 0);
                Vec3 o = v3_mul(n, 0.010f);
                Vec3 oz = v3(0, 0, 0.010f);
                int idx = g.vcount;
                add_v(v3_add(a, o), 0, 0, wc); add_v(v3_sub(a, o), 0, 0, wc);
                add_v(v3_sub(b, o), 0, 0, wc); add_v(v3_add(b, o), 0, 0, wc);
                add_v(v3_add(a, oz), 0, 0, wc); add_v(v3_sub(a, oz), 0, 0, wc);
                add_v(v3_sub(b, oz), 0, 0, wc); add_v(v3_add(b, oz), 0, 0, wc);
                add_tri(idx, idx+1, idx+2); add_tri(idx, idx+2, idx+3);
                add_tri(idx+4, idx+5, idx+6); add_tri(idx+4, idx+6, idx+7);
            }
            draw_mesh(&wm, CULL_NONE, 0.0f, NULL, 0);
        }
    }

    /* Wearable glasses, privacy shades, red nose & festive headwear */
    draw_eyewear(&head_xf, s, eye_y, eye_spread);
    draw_reindeer_nose(&head_xf, s->opts.reindeer_nose);
    draw_headwear(&head_xf, s->opts.hat_style);

    /* 6. Banded 2x2 SSAA rasterization & resolve down to premultiplied BGRA output */
    for (int oy0 = 0; oy0 < height; oy0 += BAND_OUT_H) {
        int oy1 = oy0 + BAND_OUT_H;
        if (oy1 > height) oy1 = height;
        int sy0 = oy0 * 2;
        int sy1 = oy1 * 2 - 1;
        int band_rows = (oy1 - oy0) * 2;

        memset(g.color, 0, (size_t)rw * (size_t)band_rows * sizeof(uint32_t));
        memset(g.depth, 0xFF, (size_t)rw * (size_t)band_rows * sizeof(uint16_t));
        for (int bi = 0; bi < g.batch_count; ++bi) {
            const DrawBatch *b = &g.batches[bi];
            if (b->max_y < sy0 || b->min_y > sy1) continue;
            raster_batch_band(b, rw, sy0, sy1);
        }

        for (int y = oy0; y < oy1; ++y) {
            const uint32_t *r0 = g.color + ((y - oy0) * 2) * rw;
            const uint32_t *r1 = r0 + rw;
            uint32_t *out = destination + y * width;
            uint8_t *ac = g.alpha_copy + y * width;
            for (int x = 0; x < width; ++x) {
                uint32_t p00 = r0[x * 2], p10 = r0[x * 2 + 1], p01 = r1[x * 2], p11 = r1[x * 2 + 1];
                unsigned a00 = p00 >> 24, a10 = p10 >> 24, a01 = p01 >> 24, a11 = p11 >> 24;
                unsigned a_sum = a00 + a10 + a01 + a11;
                if (a_sum == 0) {
                    out[x] = 0;
                    ac[x] = 0;
                    continue;
                }
                unsigned r = (((p00 >> 16) & 255u) * a00 + ((p10 >> 16) & 255u) * a10 +
                              ((p01 >> 16) & 255u) * a01 + ((p11 >> 16) & 255u) * a11 + 510u) / 1020u;
                unsigned gr = (((p00 >> 8) & 255u) * a00 + ((p10 >> 8) & 255u) * a10 +
                               ((p01 >> 8) & 255u) * a01 + ((p11 >> 8) & 255u) * a11 + 510u) / 1020u;
                unsigned bl = ((p00 & 255u) * a00 + (p10 & 255u) * a10 +
                               (p01 & 255u) * a01 + (p11 & 255u) * a11 + 510u) / 1020u;
                unsigned a = (a_sum + 2u) >> 2;
                out[x] = (a << 24) | (r << 16) | (gr << 8) | bl;
                ac[x] = (uint8_t)a;
            }
        }
    }

    /* 7. Crisp sticker rim outline pass */
    unsigned rim_r = coat->pale ? 0xb5u : 0xf1u;
    unsigned rim_g = coat->pale ? 0xb1u : 0xeeu;
    unsigned rim_b = coat->pale ? 0xa2u : 0xe2u;
    float rim_strength = coat->pale ? 0.72f : 1.0f;
    static const int ox[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
    static const int oy[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    int wide_rim = width >= 380;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint32_t c = destination[y * width + x];
            unsigned ca = c >> 24;
            if (ca == 255) continue;
            unsigned max_a = 0;
            for (int d = 0; d < 8; ++d) {
                int nx = x + ox[d], ny = y + oy[d];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    unsigned na = g.alpha_copy[ny * width + nx];
                    if (na > max_a) max_a = na;
                }
                if (wide_rim) {
                    int nx2 = x + ox[d] * 2, ny2 = y + oy[d] * 2;
                    if (nx2 >= 0 && nx2 < width && ny2 >= 0 && ny2 < height) {
                        unsigned na2 = (unsigned)(g.alpha_copy[ny2 * width + nx2] * 220u / 255u);
                        if (na2 > max_a) max_a = na2;
                    }
                }
            }
            if (max_a == 0) continue;
            max_a = (unsigned)((float)max_a * rim_strength);
            unsigned inv_ca = 255u - ca;
            unsigned add_a = (max_a * inv_ca + 127u) / 255u;
            unsigned r = ((c >> 16) & 255u) + (rim_r * add_a + 127u) / 255u;
            unsigned gr = ((c >> 8) & 255u) + (rim_g * add_a + 127u) / 255u;
            unsigned bl = (c & 255u) + (rim_b * add_a + 127u) / 255u;
            unsigned na = ca + add_a;
            if (r > na) r = na;
            if (gr > na) gr = na;
            if (bl > na) bl = na;
            destination[y * width + x] = (na << 24) | (r << 16) | (gr << 8) | bl;
        }
    }

    /* 8. Floating key popups (chips) */
    float ui_scale = (float)width / (float)MISO_WIDTH;
    if (s->opts.show_chips && !miso_privacy_active(s)) {
        for (int i = 0; i < MISO_MAX_CHIPS; ++i) {
            const MisoChip *ch = &s->chips[i];
            if (!ch->active) continue;
            float fade = (ch->gone_ms && now >= ch->gone_ms) ? clampf((float)(now - ch->gone_ms) / 240.0f, 0.0f, 1.0f) : 0.0f;
            float born_age = (now >= ch->born_ms) ? (float)(now - ch->born_ms) : 0.0f;
            float op = clampf(born_age / 80.0f, 0.0f, 1.0f) * (1.0f - fade);
            float sx, sy, sz, iw;
            project_point(v3(ch->world_x, 0.75f, ch->world_z), &sx, &sy, &sz, &iw);
            draw_rounded_chip(destination, width, height, sx * 0.5f, sy * 0.5f - fade * 10.0f * ui_scale,
                              ch->label, ui_scale, op);
        }
    }

    /* 9. Custom cat nameplate below keyboard */
    if (s->opts.show_name && s->opts.cat_name[0]) {
        float sx, sy, sz, iw;
        project_point(v3(bx, -0.06f, 2.02f), &sx, &sy, &sz, &iw);
        int name_px = (int)(10.5f * ui_scale + 0.5f);
        if (name_px < 9) name_px = 9;
        draw_rounded_pill(destination, width, height, sx * 0.5f, sy * 0.5f + 8.0f * ui_scale,
                          s->opts.cat_name, name_px, ui_scale * 0.85f, 0.92f,
                          34, 35, 31, 241, 238, 226, 250, 248, 240);
    }

    /* 10. Sleeping Zzz */
    if (asleep) {
        Vec3 head_wpos = mat4_pt(&head_xf, v3(0.76f, 0.72f, 0.0f));
        float sx, sy, sz, iw;
        project_point(head_wpos, &sx, &sy, &sz, &iw);
        float base_x = sx * 0.5f;
        float base_y = sy * 0.5f;
        uint64_t sleep_elapsed = now - s->sleep_at_ms;
        for (int zi = 0; zi < 3; ++zi) {
            float t = (float)((sleep_elapsed + (uint64_t)zi * 700u) % 2100u) / 2100.0f;
            float alpha = sinf(t * PI_F);
            int px = (int)(base_x + (float)zi * 8.0f * ui_scale + t * 5.0f * ui_scale);
            int py = (int)(base_y - t * 26.0f * ui_scale);
            int z_sz = (int)((11.0f + (float)zi * 2.5f) * ui_scale);
            draw_glyph(destination, width, height, px + 1, py + 1, L"Z", z_sz, 40, 36, 32, alpha * 0.75f);
            draw_glyph(destination, width, height, px, py, L"Z", z_sz, 248, 246, 238, alpha);
        }
    }

    /* 11. Cute cat speech bubble */
    if (!asleep && !miso_privacy_active(s) && s->speech[0] &&
        now >= s->speech_at_ms && now < s->speech_until_ms) {
        float age = (float)(now - s->speech_at_ms);
        float rem = (float)(s->speech_until_ms - now);
        float fade_in = clampf(age / 160.0f, 0.0f, 1.0f);
        float fade_out = clampf(rem / 320.0f, 0.0f, 1.0f);
        float op = fade_in * fade_out;
        float pop_rise = (1.0f - fade_in) * 5.0f * ui_scale + (1.0f - fade_out) * 4.0f * ui_scale;
        Vec3 head_top = mat4_pt(&head_xf, v3(0.0f, 1.05f, 0.05f));
        float sx, sy, sz, iw;
        project_point(head_top, &sx, &sy, &sz, &iw);
        float hx = sx * 0.5f;
        float hy = sy * 0.5f - 16.0f * ui_scale - pop_rise;
        draw_speech_bubble(destination, width, height, hx, hy, hx, s->speech, ui_scale, op);
    }
}
