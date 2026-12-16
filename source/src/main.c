#define COBJMACROS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>
#include <initguid.h>
#include <uiautomation.h>
#include <wchar.h>
#include <string.h>
#include <math.h>
#include "miso.h"

static const WCHAR CLASS_NAME[] = L"MisoDesktopOverlay";
static const WCHAR SETTINGS_KEY[] = L"Software\\MisoDesktop";
static const WCHAR SETTINGS_VALUE[] = L"WindowSettings";
static const WCHAR RUN_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const WCHAR STARTUP_APPROVED_KEY[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
static const WCHAR STARTUP_VALUE[] = L"MisoDesktop";

#define SETTINGS_MAGIC_V2 0x4D495332u
#define SETTINGS_MAGIC_V3 0x4D495333u
#define SETTINGS_MAGIC_V4 0x4D495334u
#define SETTINGS_MAGIC_V5 0x4D495335u
#define SETTINGS_MAGIC_V6 0x4D495336u

enum {
    TIMER_ID = 1,
    CMD_TOGGLE_REACTIONS = 10,
    CMD_RESET_POSITION,
    CMD_EXIT_MISO,
    CMD_SIZE_SMALL,
    CMD_SIZE_MEDIUM,
    CMD_SIZE_LARGE,
    CMD_TOGGLE_CHIPS,
    CMD_TOGGLE_CAPS,
    CMD_TOGGLE_KEYBOARD,
    CMD_TOGGLE_MOUSE,
    CMD_TOGGLE_LEFT_MOUSE,
    CMD_TOGGLE_CURSOR,
    CMD_TOGGLE_SOUND,
    CMD_TOGGLE_AUTO_PW,
    CMD_TOGGLE_MANUAL_PW,
    CMD_PRIV_GLASSES,
    CMD_PRIV_EYES,
    CMD_TOGGLE_SHOW_NAME,
    CMD_RENAME_CAT,
    CMD_PET_MISO,
    CMD_SPIN_MISO,
    CMD_SLEEP_MISO,
    CMD_TOGGLE_SAYINGS,
    CMD_SAY_HELLO,
    CMD_TOGGLE_STARTUP,
    CMD_OPEN_TELEGRAM,
    CMD_SLEEP_BASE = 60,
    CMD_EYE_BASE = 80,
    CMD_COAT_BASE = 110,
    CMD_GSTYLE_BASE = 160,
    CMD_GCOL_BASE = 190,
    CMD_OUTFIT_NONE = 220,
    CMD_OUTFIT_SANTA,
    CMD_OUTFIT_ELF,
    CMD_OUTFIT_REINDEER,
    CMD_OUTFIT_FROSTY,
    CMD_TOGGLE_REINDEER_NOSE = 230,
    CMD_HAT_BASE = 240,
    CMD_SCARF_BASE = 260
};

static const uint64_t SLEEP_DURATIONS[5] = { 20000, 60000, 120000, 300000, 0 };
static const WCHAR *const SLEEP_LABELS[5] = {
    L"20 seconds", L"1 minute", L"2 minutes", L"5 minutes", L"Never"
};

typedef struct {
    int32_t x;
    int32_t y;
    int32_t size;
} LegacySettings;

typedef struct {
    uint32_t magic;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t coat;
    int32_t show_keyboard;
    int32_t show_mouse;
    int32_t left_mouse;
    int32_t show_chips;
    int32_t show_cap_letters;
    int32_t follow_cursor;
    int32_t sleep_idx;
} SettingsV2;

typedef struct {
    uint32_t magic;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t coat;
    int32_t eye_color;
    int32_t show_keyboard;
    int32_t show_mouse;
    int32_t left_mouse;
    int32_t show_chips;
    int32_t show_cap_letters;
    int32_t follow_cursor;
    int32_t sleep_idx;
    int32_t sound_enabled;
    int32_t auto_password;
    int32_t privacy_style;
    int32_t show_name;
    WCHAR cat_name[MISO_NAME_MAX];
} SettingsV3;

typedef struct {
    uint32_t magic;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t coat;
    int32_t eye_color;
    int32_t show_keyboard;
    int32_t show_mouse;
    int32_t left_mouse;
    int32_t show_chips;
    int32_t show_cap_letters;
    int32_t follow_cursor;
    int32_t sleep_idx;
    int32_t sound_enabled;
    int32_t auto_password;
    int32_t privacy_style;
    int32_t show_name;
    WCHAR cat_name[MISO_NAME_MAX];
    int32_t show_sayings;
} SettingsV4;

typedef struct {
    uint32_t magic;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t coat;
    int32_t eye_color;
    int32_t show_keyboard;
    int32_t show_mouse;
    int32_t left_mouse;
    int32_t show_chips;
    int32_t show_cap_letters;
    int32_t follow_cursor;
    int32_t sleep_idx;
    int32_t sound_enabled;
    int32_t auto_password;
    int32_t privacy_style;
    int32_t show_name;
    WCHAR cat_name[MISO_NAME_MAX];
    int32_t show_sayings;
    int32_t glasses_style;
    int32_t glasses_color;
} SettingsV5;

typedef struct {
    uint32_t magic;
    int32_t x;
    int32_t y;
    int32_t size;
    int32_t coat;
    int32_t eye_color;
    int32_t show_keyboard;
    int32_t show_mouse;
    int32_t left_mouse;
    int32_t show_chips;
    int32_t show_cap_letters;
    int32_t follow_cursor;
    int32_t sleep_idx;
    int32_t sound_enabled;
    int32_t auto_password;
    int32_t privacy_style;
    int32_t show_name;
    WCHAR cat_name[MISO_NAME_MAX];
    int32_t show_sayings;
    int32_t glasses_style;
    int32_t glasses_color;
    int32_t hat_style;
    int32_t scarf_style;
    int32_t reindeer_nose;
} Settings;

typedef struct {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    uint32_t *pixels;
    int width;
    int height;
} Surface;

static struct {
    HWND window;
    Surface surface;
    Settings settings;
    MisoState state;
    POINT drag_offset;
    POINT press_pos;
    HKL last_hkl;
    int reactions;
    int press_down;
    int dragging;
    int ready;
    int timer_ms;
    int rub_last_x;
    int rub_dir;
    int rub_flips;
    uint64_t rub_window_ms;
    HANDLE pw_thread;
    HANDLE pw_wake_event;
    volatile LONG pw_stopping;
    volatile LONG pw_detected;
    volatile LONG pw_armed;
    HWND last_fg;
    uint64_t last_trim_ms;
    uint64_t last_zcheck_ms;
    int trim_stage;
    int was_asleep;
    int in_modal;
} app;

static void trim_working_set(void) {
    HeapCompact(GetProcessHeap(), 0);
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

/* --- Dynamic DPI helpers for Windows 7/8/10/11 (32-bit and 64-bit) --- */
static void enable_dpi_awareness(void) {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef BOOL (WINAPI *FnSetDpiCtx)(HANDLE);
        typedef BOOL (WINAPI *FnSetDpiOld)(void);
        FnSetDpiCtx set_ctx = (FnSetDpiCtx)(void *)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (set_ctx && set_ctx((HANDLE)(intptr_t)-4)) return;
        FnSetDpiOld set_old = (FnSetDpiOld)(void *)GetProcAddress(u32, "SetProcessDPIAware");
        if (set_old) set_old();
    }
}

static UINT window_dpi(HWND window) {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef UINT (WINAPI *FnGetDpi)(HWND);
        FnGetDpi get_dpi = (FnGetDpi)(void *)GetProcAddress(u32, "GetDpiForWindow");
        if (get_dpi) {
            UINT d = get_dpi(window);
            if (d) return d;
        }
    }
    HDC dc = GetDC(NULL);
    UINT dpi = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96u;
    if (dc) ReleaseDC(NULL, dc);
    return dpi ? dpi : 96u;
}

static const WCHAR *cat_title(void) {
    return app.settings.cat_name[0] ? app.settings.cat_name : L"Miso";
}

/* --- Settings persistence --- */
static void apply_options_from_settings(void) {
    MisoOptions *o = &app.state.opts;
    o->coat = (app.settings.coat >= 0 && app.settings.coat < COAT_COUNT) ? app.settings.coat : COAT_TUXEDO;
    o->eye_color = (app.settings.eye_color >= 0 && app.settings.eye_color < EYE_COUNT) ? app.settings.eye_color : EYE_DEFAULT;
    o->glasses_style = (app.settings.glasses_style >= 0 && app.settings.glasses_style < GLASSES_STYLE_COUNT) ? app.settings.glasses_style : GLASSES_NONE;
    o->glasses_color = (app.settings.glasses_color >= 0 && app.settings.glasses_color < GCOL_COUNT) ? app.settings.glasses_color : GCOL_BLACK;
    o->hat_style = (app.settings.hat_style >= 0 && app.settings.hat_style < HAT_COUNT) ? app.settings.hat_style : HAT_NONE;
    o->scarf_style = (app.settings.scarf_style >= 0 && app.settings.scarf_style < SCARF_COUNT) ? app.settings.scarf_style : SCARF_NONE;
    o->reindeer_nose = app.settings.reindeer_nose != 0;
    o->show_keyboard = app.settings.show_keyboard != 0;
    o->show_mouse = app.settings.show_mouse != 0;
    o->left_mouse = app.settings.left_mouse != 0;
    o->show_chips = app.settings.show_chips != 0;
    o->show_cap_letters = app.settings.show_cap_letters != 0;
    o->follow_cursor = app.settings.follow_cursor != 0;
    o->sound_enabled = app.settings.sound_enabled != 0;
    o->auto_password = app.settings.auto_password != 0;
    o->privacy_style = (app.settings.privacy_style == PRIVACY_CLOSE_EYES) ? PRIVACY_CLOSE_EYES : PRIVACY_GLASSES;
    o->show_name = app.settings.show_name != 0;
    o->show_sayings = app.settings.show_sayings != 0;
    wcsncpy(o->cat_name, cat_title(), MISO_NAME_MAX - 1);
    o->cat_name[MISO_NAME_MAX - 1] = 0;

    int si = app.settings.sleep_idx;
    if (si < 0 || si >= 5) si = 0;
    o->sleep_ms = SLEEP_DURATIONS[si];

    miso_sound_set_enabled(app.reactions && o->sound_enabled);
}

static void default_settings(void) {
    memset(&app.settings, 0, sizeof(app.settings));
    app.settings.magic = SETTINGS_MAGIC_V6;
    app.settings.x = INT32_MIN;
    app.settings.y = 0;
    app.settings.size = CMD_SIZE_MEDIUM;
    app.settings.coat = COAT_TUXEDO;
    app.settings.eye_color = EYE_DEFAULT;
    app.settings.show_keyboard = 1;
    app.settings.show_mouse = 1;
    app.settings.left_mouse = 1;
    app.settings.show_chips = 1;
    app.settings.show_cap_letters = 0;
    app.settings.follow_cursor = 1;
    app.settings.sleep_idx = 0;
    app.settings.sound_enabled = 1;
    app.settings.auto_password = 1;
    app.settings.privacy_style = PRIVACY_GLASSES;
    app.settings.show_name = 1;
    wcscpy(app.settings.cat_name, L"Miso");
    app.settings.show_sayings = 1;
    app.settings.glasses_style = GLASSES_NONE;
    app.settings.glasses_color = GCOL_BLACK;
    app.settings.hat_style = HAT_NONE;
    app.settings.scarf_style = SCARF_NONE;
    app.settings.reindeer_nose = 0;
}

static void load_settings(void) {
    default_settings();
    Settings buf;
    DWORD size = sizeof(buf);
    LSTATUS status = RegGetValueW(HKEY_CURRENT_USER, SETTINGS_KEY, SETTINGS_VALUE, RRF_RT_REG_BINARY, NULL, &buf, &size);
    if (status == ERROR_SUCCESS && size == sizeof(LegacySettings)) {
        const LegacySettings *leg = (const LegacySettings *)&buf;
        if (leg->size >= CMD_SIZE_SMALL && leg->size <= CMD_SIZE_LARGE) {
            app.settings.x = leg->x;
            app.settings.y = leg->y;
            app.settings.size = leg->size;
        }
    } else if (status == ERROR_SUCCESS && size == sizeof(SettingsV2) && buf.magic == SETTINGS_MAGIC_V2) {
        const SettingsV2 *v2 = (const SettingsV2 *)&buf;
        if (v2->size >= CMD_SIZE_SMALL && v2->size <= CMD_SIZE_LARGE) {
            app.settings.x = v2->x;
            app.settings.y = v2->y;
            app.settings.size = v2->size;
            app.settings.coat = v2->coat;
            app.settings.show_keyboard = v2->show_keyboard;
            app.settings.show_mouse = v2->show_mouse;
            app.settings.left_mouse = v2->left_mouse;
            app.settings.show_chips = v2->show_chips;
            app.settings.show_cap_letters = v2->show_cap_letters;
            app.settings.follow_cursor = v2->follow_cursor;
            app.settings.sleep_idx = v2->sleep_idx;
        }
    } else if (status == ERROR_SUCCESS && size == sizeof(SettingsV3) && buf.magic == SETTINGS_MAGIC_V3) {
        const SettingsV3 *v3 = (const SettingsV3 *)&buf;
        if (v3->size >= CMD_SIZE_SMALL && v3->size <= CMD_SIZE_LARGE) {
            memcpy(&app.settings, v3, sizeof(SettingsV3));
            app.settings.magic = SETTINGS_MAGIC_V6;
            app.settings.cat_name[MISO_NAME_MAX - 1] = 0;
            if (!app.settings.cat_name[0]) wcscpy(app.settings.cat_name, L"Miso");
            app.settings.show_sayings = 1;
            app.settings.glasses_style = GLASSES_NONE;
            app.settings.glasses_color = GCOL_BLACK;
            app.settings.hat_style = HAT_NONE;
            app.settings.scarf_style = SCARF_NONE;
            app.settings.reindeer_nose = 0;
        }
    } else if (status == ERROR_SUCCESS && size == sizeof(SettingsV4) && buf.magic == SETTINGS_MAGIC_V4) {
        const SettingsV4 *v4 = (const SettingsV4 *)&buf;
        if (v4->size >= CMD_SIZE_SMALL && v4->size <= CMD_SIZE_LARGE) {
            memcpy(&app.settings, v4, sizeof(SettingsV4));
            app.settings.magic = SETTINGS_MAGIC_V6;
            app.settings.cat_name[MISO_NAME_MAX - 1] = 0;
            if (!app.settings.cat_name[0]) wcscpy(app.settings.cat_name, L"Miso");
            app.settings.glasses_style = GLASSES_NONE;
            app.settings.glasses_color = GCOL_BLACK;
            app.settings.hat_style = HAT_NONE;
            app.settings.scarf_style = SCARF_NONE;
            app.settings.reindeer_nose = 0;
        }
    } else if (status == ERROR_SUCCESS && size == sizeof(SettingsV5) && buf.magic == SETTINGS_MAGIC_V5) {
        const SettingsV5 *v5 = (const SettingsV5 *)&buf;
        if (v5->size >= CMD_SIZE_SMALL && v5->size <= CMD_SIZE_LARGE) {
            memcpy(&app.settings, v5, sizeof(SettingsV5));
            app.settings.magic = SETTINGS_MAGIC_V6;
            app.settings.cat_name[MISO_NAME_MAX - 1] = 0;
            if (!app.settings.cat_name[0]) wcscpy(app.settings.cat_name, L"Miso");
            app.settings.hat_style = HAT_NONE;
            app.settings.scarf_style = SCARF_NONE;
            app.settings.reindeer_nose = 0;
        }
    } else if (status == ERROR_SUCCESS && size == sizeof(Settings) && buf.magic == SETTINGS_MAGIC_V6) {
        if (buf.size >= CMD_SIZE_SMALL && buf.size <= CMD_SIZE_LARGE) {
            app.settings = buf;
            app.settings.cat_name[MISO_NAME_MAX - 1] = 0;
            if (!app.settings.cat_name[0]) wcscpy(app.settings.cat_name, L"Miso");
        }
    }
    apply_options_from_settings();
}

static void save_settings(HWND window) {
    RECT rect;
    if (GetWindowRect(window, &rect)) {
        app.settings.magic = SETTINGS_MAGIC_V6;
        app.settings.x = rect.left;
        app.settings.y = rect.top;
        RegSetKeyValueW(HKEY_CURRENT_USER, SETTINGS_KEY, SETTINGS_VALUE, REG_BINARY, &app.settings, sizeof(app.settings));
    }
}

/* --- Windows logon startup management (HKCU\...\Run + StartupApproved) --- */
static int current_exe_path(WCHAR *out, DWORD cap) {
    if (!out || cap < 4) return 0;
    DWORD len = GetModuleFileNameW(NULL, out, cap);
    if (len == 0 || len >= cap) {
        out[0] = 0;
        return 0;
    }
    out[len] = 0;
    return 1;
}

static void extract_startup_exe_path(const WCHAR *cmd, WCHAR *out, DWORD cap) {
    if (!out || cap == 0) return;
    out[0] = 0;
    if (!cmd) return;
    while (*cmd == L' ' || *cmd == L'\t') cmd++;
    if (!*cmd) return;

    DWORD i = 0;
    if (*cmd == L'"') {
        cmd++;
        while (*cmd && *cmd != L'"' && i + 1 < cap) out[i++] = *cmd++;
        out[i] = 0;
        return;
    }

    for (const WCHAR *p = cmd; *p; ++p) {
        if (p[0] == L'.' &&
            (p[1] == L'e' || p[1] == L'E') &&
            (p[2] == L'x' || p[2] == L'X') &&
            (p[3] == L'e' || p[3] == L'E') &&
            (p[4] == 0 || p[4] == L' ' || p[4] == L'\t')) {
            size_t len = (size_t)((p + 4) - cmd);
            if (len >= cap) len = cap - 1;
            memcpy(out, cmd, len * sizeof(WCHAR));
            out[len] = 0;
            return;
        }
    }

    while (*cmd && *cmd != L' ' && *cmd != L'\t' && i + 1 < cap) out[i++] = *cmd++;
    out[i] = 0;
}

static int paths_equal_ci(const WCHAR *a, const WCHAR *b) {
    if (!a || !b || !a[0] || !b[0]) return 0;
    WCHAR la[1024], lb[1024];
    size_t na = wcslen(a), nb = wcslen(b);
    if (na >= 1024 || nb >= 1024) return 0;
    memcpy(la, a, (na + 1) * sizeof(WCHAR));
    memcpy(lb, b, (nb + 1) * sizeof(WCHAR));
    CharLowerBuffW(la, (DWORD)na);
    CharLowerBuffW(lb, (DWORD)nb);
    return wcscmp(la, lb) == 0;
}

static int is_startup_enabled(void) {
    WCHAR cur_exe[1024] = {0};
    if (!current_exe_path(cur_exe, 1024)) return 0;

    WCHAR cmd[1200] = {0};
    DWORD size = sizeof(cmd);
    if (RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, STARTUP_VALUE, RRF_RT_REG_SZ, NULL, cmd, &size) != ERROR_SUCCESS) {
        return 0;
    }
    cmd[(sizeof(cmd) / sizeof(cmd[0])) - 1] = 0;

    WCHAR reg_exe[1024] = {0};
    extract_startup_exe_path(cmd, reg_exe, 1024);
    if (!paths_equal_ci(reg_exe, cur_exe)) return 0;

    BYTE approved[32] = {0};
    DWORD ap_size = sizeof(approved);
    if (RegGetValueW(HKEY_CURRENT_USER, STARTUP_APPROVED_KEY, STARTUP_VALUE, RRF_RT_REG_BINARY, NULL, approved, &ap_size) == ERROR_SUCCESS &&
        ap_size >= 1 && (approved[0] & 0x01u) != 0) {
        return 0;
    }
    return 1;
}

static int set_startup_enabled(int enable) {
    HKEY ap_key = NULL;
    if (enable) {
        WCHAR exe_path[1024] = {0};
        if (!current_exe_path(exe_path, 1024)) return 0;
        WCHAR cmd[1100] = {0};
        int n = swprintf(cmd, 1100, L"\"%ls\" --startup", exe_path);
        if (n <= 0 || n >= 1100) return 0;

        HKEY run_key = NULL;
        LSTATUS st = RegCreateKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, NULL, REG_OPTION_NON_VOLATILE,
                                     KEY_SET_VALUE, NULL, &run_key, NULL);
        if (st != ERROR_SUCCESS) return 0;
        DWORD bytes = (DWORD)((wcslen(cmd) + 1) * sizeof(WCHAR));
        st = RegSetValueExW(run_key, STARTUP_VALUE, 0, REG_SZ, (const BYTE *)cmd, bytes);
        RegCloseKey(run_key);
        if (st != ERROR_SUCCESS) return 0;

        /* Mark enabled explicitly in StartupApproved\Run so Windows Task Manager / Settings show Enabled immediately. */
        static const BYTE enabled_blob[12] = { 0x02, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        if (RegCreateKeyExW(HKEY_CURRENT_USER, STARTUP_APPROVED_KEY, 0, NULL, REG_OPTION_NON_VOLATILE,
                            KEY_SET_VALUE, NULL, &ap_key, NULL) == ERROR_SUCCESS) {
            RegSetValueExW(ap_key, STARTUP_VALUE, 0, REG_BINARY, enabled_blob, sizeof(enabled_blob));
            RegCloseKey(ap_key);
        }
        return 1;
    }

    HKEY run_key = NULL;
    LSTATUS st = RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_SET_VALUE, &run_key);
    if (st == ERROR_SUCCESS) {
        st = RegDeleteValueW(run_key, STARTUP_VALUE);
        RegCloseKey(run_key);
        if (st != ERROR_SUCCESS && st != ERROR_FILE_NOT_FOUND) return 0;
    } else if (st != ERROR_FILE_NOT_FOUND) {
        return 0;
    }
    if (RegOpenKeyExW(HKEY_CURRENT_USER, STARTUP_APPROVED_KEY, 0, KEY_SET_VALUE, &ap_key) == ERROR_SUCCESS) {
        RegDeleteValueW(ap_key, STARTUP_VALUE);
        RegCloseKey(ap_key);
    }
    return 1;
}

static int has_startup_arg(const WCHAR *cmd) {
    if (!cmd) return 0;
    const WCHAR *p = cmd;
    while (*p) {
        while (*p == L' ' || *p == L'\t') p++;
        if (!*p) break;
        const WCHAR *start = p;
        while (*p && *p != L' ' && *p != L'\t') p++;
        size_t len = (size_t)(p - start);
        if ((len == 9 && wcsncmp(start, L"--startup", 9) == 0) ||
            (len == 8 && wcsncmp(start, L"/startup", 8) == 0)) {
            return 1;
        }
    }
    return 0;
}

/* --- Multi-language keyboard layout translation --- */
static int is_special_non_char(unsigned scan, int extended) {
    if (extended) {
        switch (scan) {
            case 0x1c: case 0x1d: case 0x38: case 0x5b: case 0x5c:
            case 0x53: case 0x48: case 0x50: case 0x4b: case 0x4d:
            case 0x47: case 0x4f: case 0x49: case 0x51: case 0x52:
                return 1;
            default:
                return 0;
        }
    }
    switch (scan) {
        case 0x01: case 0x0e: case 0x0f: case 0x1c: case 0x1d:
        case 0x2a: case 0x36: case 0x38: case 0x39: case 0x3a:
            return 1;
        default:
            if ((scan >= 0x3b && scan <= 0x44) || scan == 0x57 || scan == 0x58) return 1;
            return 0;
    }
}

static int translate_key_to_label(unsigned vkey, unsigned scan, int extended, HKL hkl, int use_mods, wchar_t out[12]) {
    out[0] = 0;
    if (is_special_non_char(scan, extended)) return 0;
    if (vkey == VK_PROCESSKEY || vkey == 0) {
        vkey = MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, hkl);
    }
    if (!vkey) return 0;

    BYTE ks[256] = {0};
    if (use_mods) {
        if (GetAsyncKeyState(VK_SHIFT) & 0x8000) ks[VK_SHIFT] = 0x80;
        if (GetKeyState(VK_CAPITAL) & 0x0001) ks[VK_CAPITAL] = 0x01;
        /* Only include Ctrl+Alt when AltGr is active so Ctrl shortcuts still display the typed key. */
        if ((GetAsyncKeyState(VK_RMENU) & 0x8000) && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) {
            ks[VK_CONTROL] = 0x80;
            ks[VK_MENU] = 0x80;
        }
    }

    WCHAR wbuf[8] = {0};
    int rc = ToUnicodeEx(vkey, scan, ks, wbuf, 8, 0x04, hkl);
    if (rc <= 0) return 0;

    int pos = 0;
    for (int i = 0; i < rc && pos < 10; ++i) {
        WCHAR ch = wbuf[i];
        if (ch >= 0x21 && ch != 0x7f) out[pos++] = ch;
    }
    out[pos] = 0;
    if (pos == 0) return 0;

    /* Uppercase Latin/Cyrillic/Greek letters for clean readability while leaving Arabic/CJK intact. */
    CharUpperBuffW(out, (DWORD)pos);
    return 1;
}

typedef struct {
    HWND best_child;
    DWORD root_tid;
} HklEnumCtx;

static BOOL CALLBACK find_input_child_cb(HWND child, LPARAM lp) {
    HklEnumCtx *ctx = (HklEnumCtx *)lp;
    WCHAR cls[64] = {0};
    GetClassNameW(child, cls, 64);
    if (wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0 ||
        wcscmp(cls, L"InputSiteWindowClass") == 0) {
        DWORD ctid = GetWindowThreadProcessId(child, NULL);
        if (ctid && ctid != ctx->root_tid) {
            ctx->best_child = child;
            return FALSE;
        }
    }
    return TRUE;
}

static HKL foreground_hkl(void) {
    HWND fg = GetForegroundWindow();
    if (!fg) {
        HKL cur = GetKeyboardLayout(0);
        return cur ? cur : app.last_hkl;
    }

    DWORD fg_tid = GetWindowThreadProcessId(fg, NULL);
    DWORD target_tid = fg_tid;

    GUITHREADINFO gti = {0};
    gti.cbSize = sizeof(gti);
    if (GetGUIThreadInfo(0, &gti)) {
        HWND focus_hw = gti.hwndFocus ? gti.hwndFocus : (gti.hwndCaret ? gti.hwndCaret : gti.hwndActive);
        if (focus_hw) {
            DWORD ftid = GetWindowThreadProcessId(focus_hw, NULL);
            if (ftid) target_tid = ftid;
        }
    }

    /* Windows 11 UWP / Settings / Store host actual input thread inside child CoreWindow. */
    if (target_tid == fg_tid) {
        WCHAR cls[64] = {0};
        GetClassNameW(fg, cls, 64);
        if (wcscmp(cls, L"ApplicationFrameWindow") == 0 ||
            wcscmp(cls, L"Notepad") == 0) {
            HklEnumCtx ctx = { NULL, fg_tid };
            EnumChildWindows(fg, find_input_child_cb, (LPARAM)&ctx);
            if (ctx.best_child) {
                DWORD ctid = GetWindowThreadProcessId(ctx.best_child, NULL);
                if (ctid) target_tid = ctid;
            }
        }
    }

    HKL hkl = GetKeyboardLayout(target_tid);
    if (!hkl) hkl = GetKeyboardLayout(fg_tid);
    return hkl ? hkl : GetKeyboardLayout(0);
}

static void refresh_layout_labels(HKL hkl) {
    if (hkl == app.last_hkl) return;
    app.last_hkl = hkl;
    const MisoKeyDef *kdefs = miso_key_defs();
    for (int i = 0; i < MISO_KEY_COUNT; ++i) {
        if (!kdefs[i].printable) continue;
        UINT vk = MapVirtualKeyExW(kdefs[i].scan, MAPVK_VSC_TO_VK_EX, hkl);
        wchar_t lbl[12];
        if (translate_key_to_label(vk, kdefs[i].scan, kdefs[i].extended, hkl, 0, lbl)) {
            miso_set_key_label(&app.state, i, lbl);
        } else {
            miso_set_key_label(&app.state, i, kdefs[i].label);
        }
    }
}

/* --- Background password field detection via Win32 + Windows UI Automation --- */
static int contains_ci(const WCHAR *haystack, const WCHAR *needle) {
    if (!haystack || !needle) return 0;
    size_t nlen = wcslen(needle);
    for (const WCHAR *p = haystack; *p; ++p) {
        if (_wcsnicmp(p, needle, nlen) == 0) return 1;
    }
    return 0;
}

static int name_looks_like_password(const WCHAR *name) {
    if (!name || !name[0]) return 0;
    return contains_ci(name, L"password") || contains_ci(name, L"passcode") ||
           contains_ci(name, L"passphrase") || contains_ci(name, L"pin code") ||
           wcsstr(name, L"\x0643\x0644\x0645\x0629 \x0627\x0644\x0645\x0631\x0648\x0631") != NULL || /* كلمة المرور */
           wcsstr(name, L"\x0643\x0644\x0645\x0629 \x0627\x0644\x0633\x0631") != NULL; /* كلمة السر */
}

static int is_shell_or_ime_window(const WCHAR *cls) {
    return wcscmp(cls, L"Shell_TrayWnd") == 0 ||
           wcscmp(cls, L"Shell_InputSwitchTopLevelWindow") == 0 ||
           wcscmp(cls, L"Shell_InputSwitchDismissOverlayWindow") == 0 ||
           wcscmp(cls, L"TaskListThumbnailWnd") == 0 ||
           wcscmp(cls, L"Progman") == 0 ||
           wcscmp(cls, L"WorkerW") == 0;
}

static void release_uia(IUIAutomation **uia, HMODULE *ole32, HMODULE *oleaut32, int *com_init,
                        void (WINAPI *fn_couninit)(void)) {
    if (*uia) {
        IUIAutomation_Release(*uia);
        *uia = NULL;
    }
    if (*com_init && fn_couninit) {
        fn_couninit();
        *com_init = 0;
    }
    if (*oleaut32) {
        FreeLibrary(*oleaut32);
        *oleaut32 = NULL;
    }
    if (*ole32) {
        FreeLibrary(*ole32);
        *ole32 = NULL;
    }
}

static int check_focused_password_win32(HWND fg, HWND focus_hw, const WCHAR *cls) {
    if (!fg || fg == app.window || is_shell_or_ime_window(cls)) return 0;
    if (wcscmp(cls, L"Credential Dialog Xaml Host") == 0) return 1;

    if (focus_hw) {
        WCHAR fcls[64] = {0};
        GetClassNameW(focus_hw, fcls, 64);
        if (contains_ci(fcls, L"Edit")) {
            LONG_PTR style = GetWindowLongPtrW(focus_hw, GWL_STYLE);
            if (style & ES_PASSWORD) return 1;
            DWORD_PTR pw_char = 0;
            if (SendMessageTimeoutW(focus_hw, EM_GETPASSWORDCHAR, 0, 0, SMTO_ABORTIFHUNG, 25, &pw_char) && pw_char != 0) {
                return 1;
            }
        }
    }
    return -1;
}

static int check_focused_password_uia(IUIAutomation *uia, void (WINAPI *fn_sysfree)(BSTR)) {
    if (!uia) return 0;
    IUIAutomationElement *el = NULL;
    if (FAILED(IUIAutomation_GetFocusedElement(uia, &el)) || !el) return 0;

    int detected = 0;
    BOOL is_pw = FALSE;
    if (SUCCEEDED(IUIAutomationElement_get_CurrentIsPassword(el, &is_pw)) && is_pw) {
        detected = 1;
    } else {
        CONTROLTYPEID ct = 0;
        if (SUCCEEDED(IUIAutomationElement_get_CurrentControlType(el, &ct)) && ct == UIA_EditControlTypeId) {
            BSTR bname = NULL;
            if (SUCCEEDED(IUIAutomationElement_get_CurrentName(el, &bname)) && bname) {
                if (name_looks_like_password(bname)) detected = 1;
                if (fn_sysfree) fn_sysfree(bname);
            }
        }
    }
    IUIAutomationElement_Release(el);
    return detected;
}

static DWORD WINAPI password_thread_proc(LPVOID param) {
    (void)param;
    typedef HRESULT (WINAPI *FnCoInit)(LPVOID, DWORD);
    typedef HRESULT (WINAPI *FnCoCreate)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
    typedef void (WINAPI *FnCoUninit)(void);
    typedef void (WINAPI *FnSysFree)(BSTR);

    HMODULE ole32 = NULL, oleaut32 = NULL;
    FnCoInit fn_coinit = NULL;
    FnCoCreate fn_cocreate = NULL;
    FnCoUninit fn_couninit = NULL;
    FnSysFree fn_sysfree = NULL;
    IUIAutomation *uia = NULL;
    int com_init = 0;
    int uia_failed = 0;

    HWND last_fg = NULL;
    HWND last_focus = NULL;
    uint64_t last_uia_ms = 0;
    int last_det = 0;

    while (!app.pw_stopping) {
        DWORD wr = WaitForSingleObject(app.pw_wake_event, 350);
        if (app.pw_stopping) break;

        if (!app.settings.auto_password) {
            if (uia || com_init) {
                release_uia(&uia, &ole32, &oleaut32, &com_init, fn_couninit);
                fn_coinit = NULL; fn_cocreate = NULL; fn_couninit = NULL; fn_sysfree = NULL;
                uia_failed = 0;
                trim_working_set();
            }
            if (last_det) {
                last_det = 0;
                InterlockedExchange(&app.pw_detected, 0);
            }
            continue;
        }

        HWND fg = GetForegroundWindow();
        HWND focus_hw = NULL;
        WCHAR cls[64] = {0};
        if (fg && fg != app.window) {
            GetClassNameW(fg, cls, 64);
            DWORD tid = GetWindowThreadProcessId(fg, NULL);
            GUITHREADINFO gti = {0};
            gti.cbSize = sizeof(gti);
            if (tid && GetGUIThreadInfo(tid, &gti)) focus_hw = gti.hwndFocus;
        }

        uint64_t now = GetTickCount64();
        int focus_changed = (fg != last_fg || focus_hw != last_focus);
        int user_woke = (wr == WAIT_OBJECT_0) && (now - last_uia_ms >= 220);

        if (focus_changed || user_woke) {
            last_fg = fg;
            last_focus = focus_hw;
            last_uia_ms = now;
            int fast_res = check_focused_password_win32(fg, focus_hw, cls);
            if (fast_res >= 0) {
                last_det = fast_res;
            } else if (!InterlockedCompareExchange(&app.pw_armed, 0, 0)) {
                /* Defer COM/UIAutomation DLLs until real user click or keystroke arrives. */
                last_det = 0;
            } else {
                if (!uia && !uia_failed) {
                    if (!ole32) ole32 = LoadLibraryW(L"ole32.dll");
                    if (!oleaut32) oleaut32 = LoadLibraryW(L"oleaut32.dll");
                    if (ole32) {
                        fn_coinit = (FnCoInit)(void *)GetProcAddress(ole32, "CoInitializeEx");
                        fn_cocreate = (FnCoCreate)(void *)GetProcAddress(ole32, "CoCreateInstance");
                        fn_couninit = (FnCoUninit)(void *)GetProcAddress(ole32, "CoUninitialize");
                    }
                    if (oleaut32) {
                        fn_sysfree = (FnSysFree)(void *)GetProcAddress(oleaut32, "SysFreeString");
                    }
                    if (fn_coinit && fn_cocreate && SUCCEEDED(fn_coinit(NULL, COINIT_APARTMENTTHREADED))) {
                        com_init = 1;
                        if (FAILED(fn_cocreate(&CLSID_CUIAutomation, NULL, CLSCTX_INPROC_SERVER,
                                               &IID_IUIAutomation, (void **)&uia))) {
                            uia = NULL;
                            uia_failed = 1;
                        }
                    } else {
                        uia_failed = 1;
                    }
                    trim_working_set();
                }
                last_det = check_focused_password_uia(uia, fn_sysfree);
            }
            InterlockedExchange(&app.pw_detected, last_det);
        }
    }

    release_uia(&uia, &ole32, &oleaut32, &com_init, fn_couninit);
    return 0;
}

/* --- Window positioning, surface, and rendering --- */
static int clamp_int(int value, int lower, int upper) {
    if (upper < lower || value < lower) return lower;
    return value > upper ? upper : value;
}

static RECT work_area(HMONITOR monitor) {
    MONITORINFO info = {0};
    info.cbSize = sizeof(info);
    if (monitor && GetMonitorInfoW(monitor, &info) &&
        (info.rcWork.right - info.rcWork.left) >= 120 &&
        (info.rcWork.bottom - info.rcWork.top) >= 120) {
        return info.rcWork;
    }
    RECT rect = { 0, 0, 1024, 768 };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rect, 0);
    return rect;
}

static void move_pet(HWND window, int x, int y, RECT area) {
    if (area.right - area.left < 120 || area.bottom - area.top < 120) return;
    x = clamp_int(x, area.left, area.right - app.surface.width);
    y = clamp_int(y, area.top, area.bottom - app.surface.height);
    SetWindowPos(window, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

static void ensure_visible_topmost(HWND window, uint64_t now) {
    if (!app.ready || app.in_modal || app.dragging || !window) return;
    if (now && app.last_zcheck_ms && (now - app.last_zcheck_ms) < 450) return;
    app.last_zcheck_ms = now ? now : GetTickCount64();

    if (!(GetWindowLongPtrW(window, GWL_STYLE) & WS_VISIBLE)) {
        ShowWindow(window, SW_SHOWNOACTIVATE);
    }
    LONG_PTR ex = GetWindowLongPtrW(window, GWL_EXSTYLE);
    if (!(ex & WS_EX_LAYERED)) {
        SetWindowLongPtrW(window, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        ex |= WS_EX_LAYERED;
    }

    RECT wr = {0};
    if (GetWindowRect(window, &wr)) {
        RECT area = work_area(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST));
        int sw = app.surface.width, sh = app.surface.height;
        int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
        if ((area.right - area.left) >= 120 && (area.bottom - area.top) >= 120 &&
            (wr.right <= area.left + 16 || wr.left >= area.right - 16 ||
             wr.bottom <= area.top + 16 || wr.top >= area.bottom - 16 ||
             ww != sw || wh != sh)) {
            int nx = clamp_int(wr.left, area.left, area.right - sw);
            int ny = clamp_int(wr.top, area.top, area.bottom - sh);
            SetWindowPos(window, HWND_TOPMOST, nx, ny, sw, sh,
                         SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
            return;
        }
    }

    int need_raise = !(ex & WS_EX_TOPMOST);
    if (!need_raise) {
        HWND cur = window;
        for (int hops = 0; hops < 48; ++hops) {
            cur = GetWindow(cur, GW_HWNDPREV);
            if (!cur) break;
            if (!IsWindowVisible(cur)) continue;
            RECT cr = {0};
            if (!GetWindowRect(cur, &cr) || cr.right <= cr.left || cr.bottom <= cr.top) continue;
            LONG_PTR cex = GetWindowLongPtrW(cur, GWL_EXSTYLE);
            if (!(cex & WS_EX_TOPMOST)) {
                need_raise = 1;
                break;
            }
            WCHAR ccls[32] = {0};
            GetClassNameW(cur, ccls, 32);
            if (wcscmp(ccls, L"WorkerW") == 0 || wcscmp(ccls, L"Progman") == 0) {
                need_raise = 1;
                break;
            }
        }
    }
    if (need_raise) {
        SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
    }
}

static void release_surface(Surface *surface) {
    if (surface->previous) SelectObject(surface->dc, surface->previous);
    if (surface->bitmap) DeleteObject(surface->bitmap);
    if (surface->dc) DeleteDC(surface->dc);
    *surface = (Surface){0};
}

static int size_surface(HWND window) {
    static const int sizes[] = { 240, MISO_WIDTH, 420 };
    UINT dpi = window_dpi(window);
    int width = clamp_int(sizes[app.settings.size - CMD_SIZE_SMALL] * (int)dpi / 96, 180, 900);
    int height = (width * MISO_HEIGHT + MISO_WIDTH / 2) / MISO_WIDTH;
    if (app.surface.width == width && app.surface.height == height) return 1;

    Surface surface = {0};
    surface.dc = CreateCompatibleDC(NULL);
    if (!surface.dc) return 0;
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = NULL;
    surface.bitmap = CreateDIBSection(surface.dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!surface.bitmap || !pixels) {
        release_surface(&surface);
        return 0;
    }
    surface.previous = SelectObject(surface.dc, surface.bitmap);
    if (!surface.previous) {
        release_surface(&surface);
        return 0;
    }
    surface.pixels = pixels;
    surface.width = width;
    surface.height = height;
    release_surface(&app.surface);
    app.surface = surface;
    return 1;
}

static void update_cursor_tracking(HWND window, uint64_t now) {
    POINT cursor;
    RECT rect;
    if (!GetCursorPos(&cursor) || !GetWindowRect(window, &rect)) return;
    int w = rect.right - rect.left;
    int h = rect.bottom - rect.top;
    if (w <= 0 || h <= 0) return;

    float nx = ((float)(cursor.x - rect.left) / (float)w) * 2.0f - 1.0f;
    float ny = ((float)(cursor.y - rect.top)  / (float)h) * 2.0f - 1.0f;
    miso_pointer(&app.state, now, 1, nx, ny);

    if (!app.dragging && nx > -0.35f && nx < 0.40f && ny > -0.62f && ny < 0.08f) {
        int dx = cursor.x - app.rub_last_x;
        if (dx > 4 || dx < -4) {
            int dir = dx > 0 ? 1 : -1;
            app.rub_last_x = cursor.x;
            if (now - app.rub_window_ms > 1200) {
                app.rub_flips = 0;
                app.rub_window_ms = now;
                app.rub_dir = dir;
            } else if (dir != app.rub_dir) {
                app.rub_dir = dir;
                app.rub_flips++;
                app.rub_window_ms = now;
                if (app.rub_flips >= 3) {
                    miso_pet_pulse(&app.state, now, nx > 0.0f ? 1 : -1, 1600);
                }
            }
        }
    } else {
        app.rub_last_x = cursor.x;
        app.rub_flips = 0;
    }
}

static int is_async_vk_down(unsigned vk) {
    return (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}

static int draw_frame(HWND window) {
    uint64_t now = GetTickCount64();
    HWND fg = GetForegroundWindow();
    int fg_changed = (app.last_fg != NULL && fg != app.last_fg);
    app.last_fg = fg;
    refresh_layout_labels(foreground_hkl());
    int pw = (int)InterlockedCompareExchange(&app.pw_detected, 0, 0);
    miso_set_password_detected(&app.state, pw, now);
    miso_sync_held_keys(&app.state, now, is_async_vk_down, fg_changed);
    update_cursor_tracking(window, now);
    miso_step(&app.state, now);
    miso_render_scene(app.surface.pixels, app.surface.width, app.surface.height, &app.state, now);

    SIZE size = { app.surface.width, app.surface.height };
    POINT source = {0, 0};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL drawn = UpdateLayeredWindow(window, NULL, NULL, &size, app.surface.dc, &source, 0, &blend, ULW_ALPHA);
    if (!drawn && app.ready) {
        LONG_PTR ex = GetWindowLongPtrW(window, GWL_EXSTYLE);
        if (!(ex & WS_EX_LAYERED)) SetWindowLongPtrW(window, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        app.surface.width = 0;
        if (size_surface(window)) {
            miso_render_scene(app.surface.pixels, app.surface.width, app.surface.height, &app.state, now);
            size = (SIZE){ app.surface.width, app.surface.height };
            drawn = UpdateLayeredWindow(window, NULL, NULL, &size, app.surface.dc, &source, 0, &blend, ULW_ALPHA);
        }
    }
    ensure_visible_topmost(window, now);

    int next_ms = miso_recommended_interval_ms(&app.state, now);
    if (next_ms != app.timer_ms) {
        app.timer_ms = next_ms;
        SetTimer(window, TIMER_ID, (UINT)next_ms, NULL);
    }

    int is_asleep = (app.state.sleep_at_ms && now > app.state.sleep_at_ms);
    if (is_asleep && !app.was_asleep) {
        miso_render_trim(1);
        trim_working_set();
        app.last_trim_ms = now;
    } else if (app.trim_stage == 0 && now - app.state.started_at >= 1800) {
        trim_working_set();
        app.last_trim_ms = now;
        app.trim_stage = 1;
    } else if (app.trim_stage == 1 && next_ms >= 28 && now - app.state.started_at >= 5200) {
        miso_render_trim(1);
        trim_working_set();
        app.last_trim_ms = now;
        app.trim_stage = 2;
    } else if (next_ms >= 45 && app.last_trim_ms && now - app.last_trim_ms >= 15000) {
        trim_working_set();
        app.last_trim_ms = now;
    }
    app.was_asleep = is_asleep;
    return drawn;
}

static int use_reactions(HWND window, int enable) {
    HWND target = enable ? window : NULL;
    DWORD flags = enable ? RIDEV_INPUTSINK : RIDEV_REMOVE;
    RAWINPUTDEVICE devices[] = {{1, 2, flags, target}, {1, 6, flags, target}};
    if (!RegisterRawInputDevices(devices, 2, sizeof(devices[0]))) return 0;
    app.reactions = enable;
    miso_reset(&app.state, GetTickCount64());
    app.last_hkl = NULL;
    refresh_layout_labels(foreground_hkl());
    miso_sound_set_enabled(app.reactions && app.settings.sound_enabled);
    return 1;
}

static void read_input(HRAWINPUT handle) {
    RAWINPUT input;
    UINT size = sizeof(input);
    UINT read = GetRawInputData(handle, RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER));
    if (read == (UINT)-1 || read < sizeof(input.header)) return;
    uint64_t now = GetTickCount64();

    if (input.header.dwType == RIM_TYPEKEYBOARD && read >= sizeof(input.header) + sizeof(RAWKEYBOARD)) {
        RAWKEYBOARD key = input.data.keyboard;
        if (key.MakeCode != 0xff && key.VKey != 0xff && !(key.Flags & RI_KEY_E1)) {
            int down = !(key.Flags & RI_KEY_BREAK);
            int ext = (key.Flags & RI_KEY_E0) != 0;
            wchar_t typed_lbl[12] = {0};
            HKL hkl = foreground_hkl();
            refresh_layout_labels(hkl);
            if (down) {
                translate_key_to_label(key.VKey, key.MakeCode, ext, hkl, 1, typed_lbl);
                /* Only trigger password UIA recheck on navigation/Tab/Enter or printable keys, never Shift/Alt/Win. */
                if (!is_special_non_char(key.MakeCode, ext) ||
                    key.VKey == VK_TAB || key.VKey == VK_RETURN) {
                    InterlockedExchange(&app.pw_armed, 1);
                    if (app.pw_wake_event) SetEvent(app.pw_wake_event);
                }
            }
            miso_key(&app.state, now, key.MakeCode, ext, down, key.VKey, typed_lbl);
        }
    } else if (input.header.dwType == RIM_TYPEMOUSE && read >= sizeof(input.header) + sizeof(RAWMOUSE)) {
        RAWMOUSE mouse = input.data.mouse;
        int dx = (mouse.usFlags & MOUSE_MOVE_ABSOLUTE) ? 0 : mouse.lLastX;
        int dy = (mouse.usFlags & MOUSE_MOVE_ABSOLUTE) ? 0 : mouse.lLastY;
        WORD btn = mouse.usButtonFlags;
        int down_mask = ((btn & RI_MOUSE_LEFT_BUTTON_DOWN) != 0) |
                        (((btn & RI_MOUSE_RIGHT_BUTTON_DOWN) != 0) << 1) |
                        (((btn & RI_MOUSE_MIDDLE_BUTTON_DOWN) != 0) << 2);
        int up_mask = ((btn & RI_MOUSE_LEFT_BUTTON_UP) != 0) |
                      (((btn & RI_MOUSE_RIGHT_BUTTON_UP) != 0) << 1) |
                      (((btn & RI_MOUSE_MIDDLE_BUTTON_UP) != 0) << 2);
        int wheel = (btn & RI_MOUSE_WHEEL) ? (int)(int16_t)mouse.usButtonData : 0;
        if (down_mask & 1) {
            InterlockedExchange(&app.pw_armed, 1);
            if (app.pw_wake_event) SetEvent(app.pw_wake_event);
        }
        if (dx || dy || down_mask || up_mask || wheel) {
            miso_mouse(&app.state, now, dx, dy, down_mask, up_mask, wheel);
        }
    }
}

/* --- In-memory modal Rename Dialog --- */
enum { ID_RENAME_EDIT = 101, ID_RENAME_RESET = 102 };

static INT_PTR CALLBACK rename_dlg_proc(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam) {
    (void)lparam;
    switch (msg) {
        case WM_INITDIALOG: {
            SetDlgItemTextW(dlg, ID_RENAME_EDIT, cat_title());
            SendDlgItemMessageW(dlg, ID_RENAME_EDIT, EM_LIMITTEXT, MISO_NAME_MAX - 1, 0);
            SendDlgItemMessageW(dlg, ID_RENAME_EDIT, EM_SETSEL, 0, -1);
            return TRUE;
        }
        case WM_COMMAND:
            if (LOWORD(wparam) == IDOK) {
                WCHAR buf[MISO_NAME_MAX] = {0};
                GetDlgItemTextW(dlg, ID_RENAME_EDIT, buf, MISO_NAME_MAX);
                /* Trim leading & trailing spaces */
                WCHAR *s = buf;
                while (*s == L' ' || *s == L'\t') s++;
                size_t len = wcslen(s);
                while (len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t')) s[--len] = 0;
                if (len > 0) {
                    wcsncpy(app.settings.cat_name, s, MISO_NAME_MAX - 1);
                    app.settings.cat_name[MISO_NAME_MAX - 1] = 0;
                } else {
                    wcscpy(app.settings.cat_name, L"Miso");
                }
                EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (LOWORD(wparam) == ID_RENAME_RESET) {
                SetDlgItemTextW(dlg, ID_RENAME_EDIT, L"Miso");
                return TRUE;
            }
            if (LOWORD(wparam) == IDCANCEL) {
                EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
    }
    return FALSE;
}

static void push_word(BYTE **p, WORD v) {
    memcpy(*p, &v, sizeof(v));
    *p += sizeof(v);
}

static void push_dword(BYTE **p, DWORD v) {
    memcpy(*p, &v, sizeof(v));
    *p += sizeof(v);
}

static void align_dword(BYTE **p, const BYTE *base) {
    while (((*p - base) & 3) != 0) *(*p)++ = 0;
}

static void push_wstr(BYTE **p, const WCHAR *s) {
    size_t bytes = (wcslen(s) + 1) * sizeof(WCHAR);
    memcpy(*p, s, bytes);
    *p += bytes;
}

static void add_dlg_item(BYTE **p, const BYTE *base, DWORD style, short x, short y, short cx, short cy,
                         WORD id, WORD cls_atom, const WCHAR *text) {
    align_dword(p, base);
    push_dword(p, style | WS_CHILD | WS_VISIBLE);
    push_dword(p, 0);
    push_word(p, (WORD)x);
    push_word(p, (WORD)y);
    push_word(p, (WORD)cx);
    push_word(p, (WORD)cy);
    push_word(p, id);
    push_word(p, 0xFFFF);
    push_word(p, cls_atom);
    push_wstr(p, text);
    push_word(p, 0);
}

static void open_rename_dialog(HWND owner) {
    BYTE buf[1024];
    memset(buf, 0, sizeof(buf));
    BYTE *p = buf;

    /* DLGTEMPLATE */
    push_dword(&p, WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | DS_SETFONT);
    push_dword(&p, 0);
    push_word(&p, 5); /* 5 child items */
    push_word(&p, 0); push_word(&p, 0);
    push_word(&p, 200); push_word(&p, 74);
    push_word(&p, 0); /* menu */
    push_word(&p, 0); /* class */
    push_wstr(&p, L"Rename Cat");
    push_word(&p, 9);
    push_wstr(&p, L"Segoe UI");

    add_dlg_item(&p, buf, SS_LEFT, 10, 10, 180, 12, 200, 0x0082, L"Choose a custom name for your cat:");
    add_dlg_item(&p, buf, ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 10, 25, 180, 14, ID_RENAME_EDIT, 0x0081, L"");
    add_dlg_item(&p, buf, BS_DEFPUSHBUTTON | WS_TABSTOP, 10, 48, 54, 15, IDOK, 0x0080, L"Save");
    add_dlg_item(&p, buf, BS_PUSHBUTTON | WS_TABSTOP, 73, 48, 54, 15, ID_RENAME_RESET, 0x0080, L"Reset");
    add_dlg_item(&p, buf, BS_PUSHBUTTON | WS_TABSTOP, 136, 48, 54, 15, IDCANCEL, 0x0080, L"Cancel");

    app.in_modal = 1;
    INT_PTR dlg_res = DialogBoxIndirectParamW(GetModuleHandleW(NULL), (LPCDLGTEMPLATEW)buf, owner, rename_dlg_proc, 0);
    app.in_modal = 0;
    app.last_zcheck_ms = 0;
    if (dlg_res == IDOK) {
        apply_options_from_settings();
        SetWindowTextW(owner, cat_title());
        draw_frame(owner);
        save_settings(owner);
    } else {
        ensure_visible_topmost(owner, 0);
    }
}

/* --- Window positioning & menu --- */
static void reset_position(HWND window) {
    HMONITOR monitor = MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY);
    RECT area = work_area(monitor);
    move_pet(window, area.right - app.surface.width - 12, area.bottom - app.surface.height + 2, area);
}

static void fit_position(HWND window, int anchor_right) {
    RECT location;
    if (!GetWindowRect(window, &location)) return;
    RECT area = work_area(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST));
    int x = anchor_right ? location.right - app.surface.width : location.left;
    int y = anchor_right ? location.bottom - app.surface.height : location.top;
    move_pet(window, x, y, area);
}

enum { OMENU_SWATCH = 1, OMENU_TELEGRAM = 2, OMENU_GLASSES = 3 };

typedef struct {
    int type;
    const WCHAR *label;
    int kind;
    uint32_t c1, c2, c3;
} OwnerMenuItem;

static struct {
    OwnerMenuItem items[104];
    int count;
    HFONT font;
    int dpi;
} app_menu;

static HFONT create_system_menu_font(int dpi) {
    NONCLIENTMETRICSW ncm = {0};
    ncm.cbSize = sizeof(ncm);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef BOOL (WINAPI *FnSysParamDpi)(UINT, UINT, PVOID, UINT, UINT);
        FnSysParamDpi fn = (FnSysParamDpi)(void *)GetProcAddress(u32, "SystemParametersInfoForDpi");
        if (fn && fn(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, (UINT)dpi)) {
            return CreateFontIndirectW(&ncm.lfMenuFont);
        }
    }
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) {
        return CreateFontIndirectW(&ncm.lfMenuFont);
    }
    return CreateFontW(-((12 * dpi) / 96), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

static void add_owner_item(HMENU sub, UINT id, int checked, int type, const WCHAR *label,
                           int kind, uint32_t c1, uint32_t c2, uint32_t c3) {
    if (app_menu.count >= (int)(sizeof(app_menu.items) / sizeof(app_menu.items[0]))) {
        AppendMenuW(sub, MF_STRING | (checked ? MF_CHECKED : 0), (uintptr_t)id, label);
        return;
    }
    OwnerMenuItem *it = &app_menu.items[app_menu.count++];
    it->type = type;
    it->label = label;
    it->kind = kind;
    it->c1 = c1;
    it->c2 = c2;
    it->c3 = c3;
    AppendMenuW(sub, MF_OWNERDRAW | (checked ? MF_CHECKED : 0), (uintptr_t)id, (LPCWSTR)(uintptr_t)it);
}

static uint32_t lerp_rgb_px(uint32_t bg, uint32_t fg, float a) {
    if (a <= 0.0f) return bg;
    if (a >= 1.0f) return fg;
    unsigned ia = (unsigned)(a * 255.0f + 0.5f), ib = 255u - ia;
    unsigned r = (((fg >> 16) & 255u) * ia + ((bg >> 16) & 255u) * ib + 127u) / 255u;
    unsigned g = (((fg >> 8) & 255u) * ia + ((bg >> 8) & 255u) * ib + 127u) / 255u;
    unsigned b = ((fg & 255u) * ia + (bg & 255u) * ib + 127u) / 255u;
    return (r << 16) | (g << 8) | b;
}

static void draw_menu_glyph_dib(HDC hdc, int cx, int cy, int size, COLORREF bg_ref,
                                int is_heart, int kind, uint32_t c1, uint32_t c2, uint32_t c3) {
    if (size < 6 || size > 48) return;
    uint32_t bg = ((uint32_t)GetRValue(bg_ref) << 16) | ((uint32_t)GetGValue(bg_ref) << 8) | (uint32_t)GetBValue(bg_ref);
    uint32_t bg_lum = ((bg >> 16) & 255u) * 30u + ((bg >> 8) & 255u) * 59u + (bg & 255u) * 11u;
    uint32_t rim_col = (bg_lum > 12800u) ? 0x626266u : 0xB8B8C0u;

    HDC mdc = CreateCompatibleDC(hdc);
    if (!mdc) return;
    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(mdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        DeleteDC(mdc);
        return;
    }
    HGDIOBJ old = SelectObject(mdc, bmp);
    uint32_t *px = (uint32_t *)bits;
    float half = (float)size * 0.5f;
    float rad = half - 1.1f;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            uint32_t sum_r = 0, sum_g = 0, sum_b = 0;
            for (int sy = 0; sy < 2; ++sy) {
                for (int sx = 0; sx < 2; ++sx) {
                    float fx = ((float)x + ((float)sx + 0.5f) * 0.5f) - half;
                    float fy = ((float)y + ((float)sy + 0.5f) * 0.5f) - half;
                    uint32_t sample = bg;
                    if (is_heart) {
                        float hx = fx / (half * 0.80f);
                        float hy = -fy / (half * 0.80f) + 0.14f;
                        float eq = hx * hx + hy * hy - 0.85f;
                        float v = eq * eq * eq - hx * hx * hy * hy * hy * 1.15f;
                        if (v <= 0.0f) sample = 0xE22A42u;
                    } else {
                        float d2 = fx * fx + fy * fy;
                        if (d2 <= rad * rad) {
                            float inner_r = rad - 1.0f;
                            if (d2 >= inner_r * inner_r) {
                                sample = rim_col;
                            } else if (kind == 1) {
                                sample = (fx < 0.0f ? c1 : c2) & 0xFFFFFFu;
                            } else if (kind == 2) {
                                if (fy < 0.0f && fx < 0.0f) sample = c1 & 0xFFFFFFu;
                                else if (fy < 0.1f && fx >= 0.0f) sample = c2 & 0xFFFFFFu;
                                else sample = c3 & 0xFFFFFFu;
                            } else if (kind == 3) {
                                float dot_r = inner_r * 0.45f;
                                sample = ((d2 <= dot_r * dot_r) ? c2 : c1) & 0xFFFFFFu;
                            } else {
                                sample = c1 & 0xFFFFFFu;
                            }
                        }
                    }
                    sum_r += (sample >> 16) & 255u;
                    sum_g += (sample >> 8) & 255u;
                    sum_b += sample & 255u;
                }
            }
            px[y * size + x] = ((sum_r >> 2) << 16) | ((sum_g >> 2) << 8) | (sum_b >> 2);
        }
    }
    (void)lerp_rgb_px;
    BitBlt(hdc, cx - size / 2, cy - size / 2, size, size, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
}

static void draw_glasses_menu_icon(HDC hdc, int cx, int cy, int w, int h, COLORREF bg_ref, int style, uint32_t col) {
    if (w < 12 || h < 8 || w > 96 || h > 48) return;
    uint32_t bg = ((uint32_t)GetRValue(bg_ref) << 16) | ((uint32_t)GetGValue(bg_ref) << 8) | (uint32_t)GetBValue(bg_ref);
    uint32_t bg_lum = ((bg >> 16) & 255u) * 30u + ((bg >> 8) & 255u) * 59u + (bg & 255u) * 11u;
    uint32_t fcol = col & 0xFFFFFFu;
    uint32_t f_lum = ((fcol >> 16) & 255u) * 30u + ((fcol >> 8) & 255u) * 59u + (fcol & 255u) * 11u;
    /* Ensure frame stays legible against highlighted blue or dark/light menu backgrounds */
    if ((bg_lum < 12800u && f_lum < 7000u) || (bg_lum > 20000u && f_lum > 21500u)) {
        fcol = (bg_lum < 12800u) ? 0xEAEAEFu : 0x525258u;
    }

    HDC mdc = CreateCompatibleDC(hdc);
    if (!mdc) return;
    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(mdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        DeleteDC(mdc);
        return;
    }
    HGDIOBJ old = SelectObject(mdc, bmp);
    uint32_t *px = (uint32_t *)bits;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint32_t sr = 0, sg = 0, sb = 0;
            for (int sy = 0; sy < 2; ++sy) {
                for (int sx = 0; sx < 2; ++sx) {
                    /* Normalized coords: nx in [-1.7, 1.7], ny in [-0.7, 0.7] */
                    float nx = (((float)x + ((float)sx + 0.5f) * 0.5f) / (float)w - 0.5f) * 3.4f;
                    float ny = (((float)y + ((float)sy + 0.5f) * 0.5f) / (float)h - 0.5f) * 1.4f;
                    uint32_t sample = bg;

                    if (style == GLASSES_NONE) {
                        /* Small subtle crossed circle icon */
                        float d = hypotf(nx * 0.9f, ny);
                        if (d <= 0.44f && d >= 0.34f) sample = lerp_rgb_px(bg, fcol, 0.55f);
                        else if (d < 0.34f && fabsf(nx * 0.9f + ny) < 0.055f) sample = lerp_rgb_px(bg, fcol, 0.55f);
                    } else {
                        float ax = fabsf(nx);
                        float lx = ax - 0.78f; /* center of right/left lens at +-0.78 */
                        float ly = ny;
                        int is_round = (style == GLASSES_ROUND);
                        float lens_d;
                        if (is_round) {
                            lens_d = hypotf(lx * 1.0f, ly * 1.08f) - 0.49f;
                        } else {
                            float dx = fabsf(lx) - 0.42f; if (dx < 0.0f) dx = 0.0f;
                            float dy = fabsf(ly) - 0.30f; if (dy < 0.0f) dy = 0.0f;
                            lens_d = hypotf(dx, dy) - 0.14f;
                        }

                        /* Translucent crystal lens fill or dark shades fill */
                        if (lens_d <= 0.0f) {
                            if (style == GLASSES_SUNGLASSES) {
                                uint32_t shade = 0x181A22u;
                                float diag = lx + ly;
                                if (fabsf(diag + 0.14f) < 0.055f || fabsf(diag - 0.06f) < 0.035f) shade = 0xDCE4F2u;
                                sample = shade;
                            } else {
                                sample = lerp_rgb_px(bg, 0x9AC8F5u, 0.28f);
                            }
                        }

                        /* Nose bridge & outer temple arms */
                        uint32_t metal = (fcol == 0xD8B25Au || fcol == 0xD69288u)
                                         ? (bg_lum > 18000u ? 0xB88C34u : 0xF2D282u)
                                         : (bg_lum > 18000u ? 0x8B94A2u : 0xDDE5F0u);
                        float bridge_y = (style == GLASSES_HALF_BOTTOM) ? 0.12f :
                                         (style == GLASSES_RIMLESS)     ? -0.05f : -0.22f;
                        if (ax <= 0.30f && fabsf(ny - bridge_y) <= 0.065f) {
                            sample = (style == GLASSES_BROWLINE) ? metal : fcol;
                        }
                        if (ax >= 1.32f && ax <= 1.62f && fabsf(ny - (style == GLASSES_HALF_BOTTOM ? -0.02f : -0.18f)) <= 0.065f) {
                            sample = fcol;
                        }

                        /* Style-specific frame stroke along perimeter */
                        if (style == GLASSES_RECT || style == GLASSES_ROUND || style == GLASSES_SUNGLASSES) {
                            if (lens_d >= -0.085f && lens_d <= 0.045f) sample = fcol;
                        } else if (style == GLASSES_HALF_TOP) {
                            if (lens_d >= -0.085f && lens_d <= 0.045f) {
                                if (ny <= 0.06f) sample = fcol;
                                else sample = lerp_rgb_px(bg, 0x8EB8E0u, 0.55f);
                            }
                        } else if (style == GLASSES_HALF_BOTTOM) {
                            if (lens_d >= -0.085f && lens_d <= 0.045f && ny >= -0.04f) sample = fcol;
                        } else if (style == GLASSES_BROWLINE) {
                            if (ny <= -0.02f && lens_d >= -0.125f && lens_d <= 0.065f) sample = fcol;
                            else if (ny > -0.02f && lens_d >= -0.055f && lens_d <= 0.030f) sample = metal;
                            if (fabsf(lx - 0.46f) <= 0.055f && fabsf(ny + 0.26f) <= 0.045f) sample = metal;
                        } else if (style == GLASSES_RIMLESS) {
                            if (lens_d >= -0.045f && lens_d <= 0.025f) sample = lerp_rgb_px(bg, 0x7BAAD6u, 0.65f);
                            /* Inner & outer tiny metallic mounts */
                            if ((fabsf(lx + 0.52f) <= 0.08f || fabsf(lx - 0.52f) <= 0.08f) && fabsf(ny + 0.05f) <= 0.065f) {
                                sample = fcol;
                            }
                        }
                    }

                    sr += (sample >> 16) & 255u;
                    sg += (sample >> 8) & 255u;
                    sb += sample & 255u;
                }
            }
            px[y * w + x] = ((sr >> 2) << 16) | ((sg >> 2) << 8) | (sb >> 2);
        }
    }
    BitBlt(hdc, cx - w / 2, cy - h / 2, w, h, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
}

static void measure_owner_menu(HWND window, MEASUREITEMSTRUCT *mis) {
    if (!mis || mis->CtlType != ODT_MENU || !mis->itemData) return;
    const OwnerMenuItem *it = (const OwnerMenuItem *)(uintptr_t)mis->itemData;
    int dpi = app_menu.dpi ? app_menu.dpi : 96;
    HDC hdc = GetDC(window);
    HGDIOBJ old = app_menu.font ? SelectObject(hdc, app_menu.font) : NULL;
    SIZE sz = {0};
    if (it->type == OMENU_TELEGRAM) {
        const WCHAR *t = L"Made with     by @MrNasN in Telegram";
        GetTextExtentPoint32W(hdc, t, (int)wcslen(t), &sz);
    } else if (it->label) {
        GetTextExtentPoint32W(hdc, it->label, (int)wcslen(it->label), &sz);
    }
    if (old) SelectObject(hdc, old);
    ReleaseDC(window, hdc);

    int left_gut = 26 * dpi / 96;
    int right_pad = (it->type == OMENU_GLASSES) ? (56 * dpi / 96) :
                    ((it->type == OMENU_SWATCH) ? (36 * dpi / 96) : (14 * dpi / 96));
    int min_h = 24 * dpi / 96;
    int h = (int)sz.cy + 8 * dpi / 96;
    mis->itemWidth = (UINT)(left_gut + sz.cx + right_pad);
    mis->itemHeight = (UINT)(h > min_h ? h : min_h);
}

static void draw_owner_menu(const DRAWITEMSTRUCT *dis) {
    if (!dis || dis->CtlType != ODT_MENU || !dis->itemData) return;
    const OwnerMenuItem *it = (const OwnerMenuItem *)(uintptr_t)dis->itemData;
    int dpi = app_menu.dpi ? app_menu.dpi : 96;
    int sel = (dis->itemState & ODS_SELECTED) != 0;
    int chk = (dis->itemState & ODS_CHECKED) != 0;

    COLORREF bg_col = sel ? GetSysColor(COLOR_HIGHLIGHT) : GetSysColor(COLOR_MENU);
    COLORREF fg_col = sel ? GetSysColor(COLOR_HIGHLIGHTTEXT) : GetSysColor(COLOR_MENUTEXT);
    HBRUSH bg_br = CreateSolidBrush(bg_col);
    FillRect(dis->hDC, &dis->rcItem, bg_br);
    DeleteObject(bg_br);

    HGDIOBJ old_font = app_menu.font ? SelectObject(dis->hDC, app_menu.font) : NULL;
    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, fg_col);

    int cy = (dis->rcItem.top + dis->rcItem.bottom) / 2;
    int left_gut = 26 * dpi / 96;
    if (chk) {
        int pen_w = (dpi >= 144) ? 2 : 1;
        HPEN pen = CreatePen(PS_SOLID, pen_w, fg_col);
        HGDIOBJ op = SelectObject(dis->hDC, pen);
        int cx0 = dis->rcItem.left + 8 * dpi / 96;
        int s = 3 * dpi / 96;
        if (s < 2) s = 2;
        MoveToEx(dis->hDC, cx0, cy, NULL);
        LineTo(dis->hDC, cx0 + s, cy + s);
        LineTo(dis->hDC, cx0 + s * 3, cy - s);
        SelectObject(dis->hDC, op);
        DeleteObject(pen);
    }

    if (it->type == OMENU_TELEGRAM) {
        const WCHAR *p1 = L"Made with ";
        const WCHAR *p2 = L" by @MrNasN in Telegram";
        RECT tr1 = dis->rcItem;
        tr1.left += left_gut;
        SIZE s1 = {0};
        GetTextExtentPoint32W(dis->hDC, p1, (int)wcslen(p1), &s1);
        DrawTextW(dis->hDC, p1, -1, &tr1, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        int hsz = 14 * dpi / 96;
        int hx = tr1.left + s1.cx + hsz / 2 + 2 * dpi / 96;
        draw_menu_glyph_dib(dis->hDC, hx, cy, hsz, bg_col, 1, 0, 0, 0, 0);
        RECT tr2 = dis->rcItem;
        tr2.left = hx + hsz / 2 + 2 * dpi / 96;
        DrawTextW(dis->hDC, p2, -1, &tr2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    } else if (it->type == OMENU_GLASSES && it->label) {
        int gw = 34 * dpi / 96;
        int gh = 15 * dpi / 96;
        int gx = dis->rcItem.right - 10 * dpi / 96 - gw / 2;
        RECT tr = dis->rcItem;
        tr.left += left_gut;
        tr.right = gx - gw / 2 - 8 * dpi / 96;
        DrawTextW(dis->hDC, it->label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        draw_glasses_menu_icon(dis->hDC, gx, cy, gw, gh, bg_col, it->kind, it->c1);
    } else if (it->label) {
        int sw_sz = 14 * dpi / 96;
        int sw_x = dis->rcItem.right - 10 * dpi / 96 - sw_sz / 2;
        RECT tr = dis->rcItem;
        tr.left += left_gut;
        tr.right = sw_x - sw_sz / 2 - 8 * dpi / 96;
        DrawTextW(dis->hDC, it->label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (it->type == OMENU_SWATCH) {
            draw_menu_glyph_dib(dis->hDC, sw_x, cy, sw_sz, bg_col, 0, it->kind, it->c1, it->c2, it->c3);
        }
    }

    if (old_font) SelectObject(dis->hDC, old_font);
}

static void open_menu(HWND window) {
    POINT cursor;
    if (!GetCursorPos(&cursor)) return;
    HMENU menu = CreatePopupMenu();
    HMENU coats = CreatePopupMenu();
    HMENU eyes = CreatePopupMenu();
    HMENU glasses = CreatePopupMenu();
    HMENU gcolors = CreatePopupMenu();
    HMENU outfits = CreatePopupMenu();
    HMENU hats = CreatePopupMenu();
    HMENU scarves = CreatePopupMenu();
    HMENU privacy = CreatePopupMenu();
    HMENU sizes = CreatePopupMenu();
    HMENU sleeps = CreatePopupMenu();
    if (!menu || !coats || !eyes || !glasses || !gcolors || !outfits || !hats || !scarves || !privacy || !sizes || !sleeps) {
        if (menu) DestroyMenu(menu);
        if (coats) DestroyMenu(coats);
        if (eyes) DestroyMenu(eyes);
        if (glasses) DestroyMenu(glasses);
        if (gcolors) DestroyMenu(gcolors);
        if (outfits) DestroyMenu(outfits);
        if (hats) DestroyMenu(hats);
        if (scarves) DestroyMenu(scarves);
        if (privacy) DestroyMenu(privacy);
        if (sizes) DestroyMenu(sizes);
        if (sleeps) DestroyMenu(sleeps);
        return;
    }

    app_menu.count = 0;
    app_menu.dpi = (int)window_dpi(window);
    app_menu.font = create_system_menu_font(app_menu.dpi);

    AppendMenuW(menu, MF_STRING | (app.reactions ? MF_CHECKED : 0), CMD_TOGGLE_REACTIONS, L"React to keyboard and mouse");
    AppendMenuW(menu, MF_STRING | (app.settings.sound_enabled ? MF_CHECKED : 0), CMD_TOGGLE_SOUND, L"Mechanical keyboard sounds");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);

    for (int i = 0; i < COAT_COUNT; ++i) {
        if (i == 15) AppendMenuW(coats, MF_SEPARATOR, 0, NULL);
        uint32_t c1, c2, c3; int kind;
        miso_coat_swatch(i, &c1, &c2, &c3, &kind);
        add_owner_item(coats, (UINT)(CMD_COAT_BASE + i), app.settings.coat == i,
                       OMENU_SWATCH, miso_coat_name(i), kind, c1, c2, c3);
    }
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)coats, L"Coat color")) DestroyMenu(coats);

    for (int i = 0; i < EYE_COUNT; ++i) {
        if (i == 1) AppendMenuW(eyes, MF_SEPARATOR, 0, NULL);
        uint32_t lcol, rcol;
        miso_eye_swatch(i, app.settings.coat, &lcol, &rcol);
        add_owner_item(eyes, (UINT)(CMD_EYE_BASE + i), app.settings.eye_color == i,
                       OMENU_SWATCH, miso_eye_name(i), (lcol != rcol) ? 1 : 0, lcol, rcol, lcol);
    }
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)eyes, L"Eye color")) DestroyMenu(eyes);

    uint32_t gcol_c1 = 0x222329u, gcol_c2 = 0x3a3c46u;
    miso_glasses_swatch(app.settings.glasses_color, &gcol_c1, &gcol_c2);
    for (int i = 0; i < GLASSES_STYLE_COUNT; ++i) {
        if (i == 1) AppendMenuW(glasses, MF_SEPARATOR, 0, NULL);
        add_owner_item(glasses, (UINT)(CMD_GSTYLE_BASE + i), app.settings.glasses_style == i,
                       OMENU_GLASSES, miso_glasses_style_name(i), i, gcol_c1, gcol_c2, gcol_c1);
    }
    AppendMenuW(glasses, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < GCOL_COUNT; ++i) {
        uint32_t c1, c2;
        miso_glasses_swatch(i, &c1, &c2);
        add_owner_item(gcolors, (UINT)(CMD_GCOL_BASE + i), app.settings.glasses_color == i,
                       OMENU_SWATCH, miso_glasses_color_name(i), (i == GCOL_TORTOISE) ? 1 : 0, c1, c2, c1);
    }
    if (!AppendMenuW(glasses, MF_POPUP, (uintptr_t)gcolors, L"Glasses color")) DestroyMenu(gcolors);
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)glasses, L"Glasses")) DestroyMenu(glasses);

    int outfit_none = (app.settings.hat_style == HAT_NONE && app.settings.scarf_style == SCARF_NONE && !app.settings.reindeer_nose);
    int outfit_santa = (app.settings.hat_style == HAT_SANTA && app.settings.scarf_style == SCARF_SANTA && !app.settings.reindeer_nose);
    int outfit_elf = (app.settings.hat_style == HAT_ELF && app.settings.scarf_style == SCARF_ELF && !app.settings.reindeer_nose);
    int outfit_reindeer = (app.settings.hat_style == HAT_REINDEER && app.settings.scarf_style == SCARF_REINDEER && app.settings.reindeer_nose);
    int outfit_frosty = (app.settings.hat_style == HAT_BEANIE && app.settings.scarf_style == SCARF_FROSTY && !app.settings.reindeer_nose);

    AppendMenuW(outfits, MF_STRING | (outfit_none ? MF_CHECKED : 0), CMD_OUTFIT_NONE, L"None (No outfit)");
    AppendMenuW(outfits, MF_STRING | (outfit_santa ? MF_CHECKED : 0), CMD_OUTFIT_SANTA, L"Classic Santa");
    AppendMenuW(outfits, MF_STRING | (outfit_elf ? MF_CHECKED : 0), CMD_OUTFIT_ELF, L"Christmas Elf");
    AppendMenuW(outfits, MF_STRING | (outfit_reindeer ? MF_CHECKED : 0), CMD_OUTFIT_REINDEER, L"Cute Reindeer");
    AppendMenuW(outfits, MF_STRING | (outfit_frosty ? MF_CHECKED : 0), CMD_OUTFIT_FROSTY, L"Frosty Winter");
    AppendMenuW(outfits, MF_SEPARATOR, 0, NULL);

    for (int i = 0; i < HAT_COUNT; ++i) {
        if (i == 1) AppendMenuW(hats, MF_SEPARATOR, 0, NULL);
        uint32_t c1, c2, c3; int kind;
        miso_hat_swatch(i, &c1, &c2, &c3, &kind);
        add_owner_item(hats, (UINT)(CMD_HAT_BASE + i), app.settings.hat_style == i,
                       OMENU_SWATCH, miso_hat_name(i), kind, c1, c2, c3);
    }
    if (!AppendMenuW(outfits, MF_POPUP, (uintptr_t)hats, L"Hat (Mix & Match)")) DestroyMenu(hats);

    for (int i = 0; i < SCARF_COUNT; ++i) {
        if (i == 1) AppendMenuW(scarves, MF_SEPARATOR, 0, NULL);
        uint32_t c1, c2, c3; int kind;
        miso_scarf_swatch(i, &c1, &c2, &c3, &kind);
        add_owner_item(scarves, (UINT)(CMD_SCARF_BASE + i), app.settings.scarf_style == i,
                       OMENU_SWATCH, miso_scarf_name(i), kind, c1, c2, c3);
    }
    if (!AppendMenuW(outfits, MF_POPUP, (uintptr_t)scarves, L"Scarf (Mix & Match)")) DestroyMenu(scarves);

    AppendMenuW(outfits, MF_SEPARATOR, 0, NULL);
    AppendMenuW(outfits, MF_STRING | (app.settings.reindeer_nose ? MF_CHECKED : 0), CMD_TOGGLE_REINDEER_NOSE, L"Red reindeer nose");
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)outfits, L"Festive outfits")) DestroyMenu(outfits);

    AppendMenuW(privacy, MF_STRING | (app.settings.auto_password ? MF_CHECKED : 0), CMD_TOGGLE_AUTO_PW, L"Auto-detect password fields");
    AppendMenuW(privacy, MF_STRING | (app.state.opts.manual_privacy ? MF_CHECKED : 0), CMD_TOGGLE_MANUAL_PW, L"Privacy mode now");
    AppendMenuW(privacy, MF_SEPARATOR, 0, NULL);
    AppendMenuW(privacy, MF_STRING | (app.settings.privacy_style == PRIVACY_GLASSES ? MF_CHECKED : 0), CMD_PRIV_GLASSES, L"Put on black sunglasses");
    AppendMenuW(privacy, MF_STRING | (app.settings.privacy_style == PRIVACY_CLOSE_EYES ? MF_CHECKED : 0), CMD_PRIV_EYES, L"Close eyes");
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)privacy, L"Password privacy")) DestroyMenu(privacy);

    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (app.settings.show_chips ? MF_CHECKED : 0), CMD_TOGGLE_CHIPS, L"Show key popups");
    AppendMenuW(menu, MF_STRING | (app.settings.show_cap_letters ? MF_CHECKED : 0), CMD_TOGGLE_CAPS, L"Show keycap letters");
    AppendMenuW(menu, MF_STRING | (app.settings.show_name ? MF_CHECKED : 0), CMD_TOGGLE_SHOW_NAME, L"Show cat name tag");
    AppendMenuW(menu, MF_STRING | (app.settings.show_sayings ? MF_CHECKED : 0), CMD_TOGGLE_SAYINGS, L"Allow random cat sayings");
    AppendMenuW(menu, MF_STRING | (app.settings.show_keyboard ? MF_CHECKED : 0), CMD_TOGGLE_KEYBOARD, L"Show keyboard");
    AppendMenuW(menu, MF_STRING | (app.settings.show_mouse ? MF_CHECKED : 0), CMD_TOGGLE_MOUSE, L"Show mouse");
    AppendMenuW(menu, MF_STRING | (app.settings.left_mouse ? MF_CHECKED : 0), CMD_TOGGLE_LEFT_MOUSE, L"Mouse on left side");
    AppendMenuW(menu, MF_STRING | (app.settings.follow_cursor ? MF_CHECKED : 0), CMD_TOGGLE_CURSOR, L"Follow cursor everywhere");

    for (int i = 0; i < 5; ++i) {
        AppendMenuW(sleeps, MF_STRING | (app.settings.sleep_idx == i ? MF_CHECKED : 0),
                    (uintptr_t)(CMD_SLEEP_BASE + i), SLEEP_LABELS[i]);
    }
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)sleeps, L"Sleep after")) DestroyMenu(sleeps);

    AppendMenuW(sizes, MF_STRING | (app.settings.size == CMD_SIZE_SMALL ? MF_CHECKED : 0), CMD_SIZE_SMALL, L"Small");
    AppendMenuW(sizes, MF_STRING | (app.settings.size == CMD_SIZE_MEDIUM ? MF_CHECKED : 0), CMD_SIZE_MEDIUM, L"Medium");
    AppendMenuW(sizes, MF_STRING | (app.settings.size == CMD_SIZE_LARGE ? MF_CHECKED : 0), CMD_SIZE_LARGE, L"Large");
    if (!AppendMenuW(menu, MF_POPUP, (uintptr_t)sizes, L"Size")) DestroyMenu(sizes);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (is_startup_enabled() ? MF_CHECKED : 0), CMD_TOGGLE_STARTUP, L"Start with Windows");

    WCHAR pet_lbl[48], ren_lbl[48], quit_lbl[48];
    swprintf(pet_lbl, 48, L"Pet %.31ls", cat_title());
    swprintf(ren_lbl, 48, L"Rename (%.24ls)...", cat_title());
    swprintf(quit_lbl, 48, L"Quit %.31ls", cat_title());

    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, CMD_PET_MISO, pet_lbl);
    AppendMenuW(menu, MF_STRING, CMD_SAY_HELLO, L"Say something");
    AppendMenuW(menu, MF_STRING, CMD_RENAME_CAT, ren_lbl);
    AppendMenuW(menu, MF_STRING, CMD_SPIN_MISO, L"Spin around");
    AppendMenuW(menu, MF_STRING, CMD_SLEEP_MISO, L"Take a nap");
    AppendMenuW(menu, MF_STRING, CMD_RESET_POSITION, L"Reset position");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, CMD_EXIT_MISO, quit_lbl);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    add_owner_item(menu, CMD_OPEN_TELEGRAM, 0, OMENU_TELEGRAM, NULL, 0, 0, 0, 0);

    HWND previous = GetForegroundWindow();
    SetForegroundWindow(window);
    app.in_modal = 1;
    UINT selected = (UINT)TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, cursor.x, cursor.y, 0, window, NULL);
    app.in_modal = 0;
    PostMessageW(window, 0, 0, 0);
    DestroyMenu(menu);
    if (app_menu.font) { DeleteObject(app_menu.font); app_menu.font = NULL; }
    app_menu.count = 0;
    if (previous && previous != window && GetForegroundWindow() == window) SetForegroundWindow(previous);
    app.last_zcheck_ms = 0;
    ensure_visible_topmost(window, 0);

    if (selected == CMD_EXIT_MISO) {
        DestroyWindow(window);
    } else if (selected == CMD_OPEN_TELEGRAM) {
        HMODULE sh = LoadLibraryW(L"shell32.dll");
        if (sh) {
            typedef HINSTANCE (WINAPI *FnShellExecW)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
            FnShellExecW fn_exec = (FnShellExecW)(void *)GetProcAddress(sh, "ShellExecuteW");
            if (fn_exec) fn_exec(window, L"open", L"https://t.me/MrNasN", NULL, NULL, SW_SHOWNORMAL);
            FreeLibrary(sh);
        }
    } else if (selected == CMD_RESET_POSITION) {
        reset_position(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_REACTIONS) {
        if (!use_reactions(window, !app.reactions)) {
            MessageBoxW(window, L"Windows could not change input monitoring.", cat_title(), MB_OK | MB_ICONERROR);
        } else {
            apply_options_from_settings();
        }
    } else if (selected >= CMD_SIZE_SMALL && selected <= CMD_SIZE_LARGE) {
        int previous_size = app.settings.size;
        app.settings.size = (int)selected;
        if (!size_surface(window)) {
            app.settings.size = previous_size;
            return;
        }
        fit_position(window, 1);
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_COAT_BASE && selected < CMD_COAT_BASE + COAT_COUNT) {
        app.settings.coat = (int)(selected - CMD_COAT_BASE);
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_EYE_BASE && selected < CMD_EYE_BASE + EYE_COUNT) {
        app.settings.eye_color = (int)(selected - CMD_EYE_BASE);
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_GSTYLE_BASE && selected < CMD_GSTYLE_BASE + GLASSES_STYLE_COUNT) {
        app.settings.glasses_style = (int)(selected - CMD_GSTYLE_BASE);
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_GCOL_BASE && selected < CMD_GCOL_BASE + GCOL_COUNT) {
        app.settings.glasses_color = (int)(selected - CMD_GCOL_BASE);
        if (app.settings.glasses_style == GLASSES_NONE) app.settings.glasses_style = GLASSES_RECT;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_OUTFIT_NONE) {
        app.settings.hat_style = HAT_NONE;
        app.settings.scarf_style = SCARF_NONE;
        app.settings.reindeer_nose = 0;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_OUTFIT_SANTA) {
        app.settings.hat_style = HAT_SANTA;
        app.settings.scarf_style = SCARF_SANTA;
        app.settings.reindeer_nose = 0;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_OUTFIT_ELF) {
        app.settings.hat_style = HAT_ELF;
        app.settings.scarf_style = SCARF_ELF;
        app.settings.reindeer_nose = 0;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_OUTFIT_REINDEER) {
        app.settings.hat_style = HAT_REINDEER;
        app.settings.scarf_style = SCARF_REINDEER;
        app.settings.reindeer_nose = 1;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_OUTFIT_FROSTY) {
        app.settings.hat_style = HAT_BEANIE;
        app.settings.scarf_style = SCARF_FROSTY;
        app.settings.reindeer_nose = 0;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_REINDEER_NOSE) {
        app.settings.reindeer_nose = !app.settings.reindeer_nose;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_HAT_BASE && selected < CMD_HAT_BASE + HAT_COUNT) {
        app.settings.hat_style = (int)(selected - CMD_HAT_BASE);
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_SCARF_BASE && selected < CMD_SCARF_BASE + SCARF_COUNT) {
        app.settings.scarf_style = (int)(selected - CMD_SCARF_BASE);
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected >= CMD_SLEEP_BASE && selected < CMD_SLEEP_BASE + 5) {
        app.settings.sleep_idx = (int)(selected - CMD_SLEEP_BASE);
        apply_options_from_settings();
        save_settings(window);
    } else if (selected == CMD_TOGGLE_SOUND) {
        app.settings.sound_enabled = !app.settings.sound_enabled;
        apply_options_from_settings();
        save_settings(window);
    } else if (selected == CMD_TOGGLE_AUTO_PW) {
        app.settings.auto_password = !app.settings.auto_password;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_MANUAL_PW) {
        app.state.opts.manual_privacy = !app.state.opts.manual_privacy;
        miso_set_password_detected(&app.state, app.state.password_detected, GetTickCount64());
        draw_frame(window);
    } else if (selected == CMD_PRIV_GLASSES) {
        app.settings.privacy_style = PRIVACY_GLASSES;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_PRIV_EYES) {
        app.settings.privacy_style = PRIVACY_CLOSE_EYES;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_SHOW_NAME) {
        app.settings.show_name = !app.settings.show_name;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_SAYINGS) {
        app.settings.show_sayings = !app.settings.show_sayings;
        apply_options_from_settings();
        if (!app.settings.show_sayings) miso_say(&app.state, GetTickCount64(), NULL, 0);
        else miso_say_random(&app.state, GetTickCount64(), 1);
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_SAY_HELLO) {
        miso_say_random(&app.state, GetTickCount64(), 0);
        draw_frame(window);
    } else if (selected == CMD_RENAME_CAT) {
        open_rename_dialog(window);
    } else if (selected == CMD_TOGGLE_CHIPS) {
        app.settings.show_chips = !app.settings.show_chips;
        apply_options_from_settings();
        save_settings(window);
    } else if (selected == CMD_TOGGLE_CAPS) {
        app.settings.show_cap_letters = !app.settings.show_cap_letters;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_KEYBOARD) {
        app.settings.show_keyboard = !app.settings.show_keyboard;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_MOUSE) {
        app.settings.show_mouse = !app.settings.show_mouse;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_LEFT_MOUSE) {
        app.settings.left_mouse = !app.settings.left_mouse;
        apply_options_from_settings();
        draw_frame(window);
        save_settings(window);
    } else if (selected == CMD_TOGGLE_CURSOR) {
        app.settings.follow_cursor = !app.settings.follow_cursor;
        apply_options_from_settings();
        save_settings(window);
    } else if (selected == CMD_TOGGLE_STARTUP) {
        int want = !is_startup_enabled();
        if (!set_startup_enabled(want)) {
            MessageBoxW(window, L"Windows could not update the startup setting.", cat_title(), MB_OK | MB_ICONERROR);
        } else {
            miso_say(&app.state, GetTickCount64(), want ? L"I'll start with Windows!" : L"Startup turned off.", 3200);
            draw_frame(window);
        }
    } else if (selected == CMD_PET_MISO) {
        miso_pet_pulse(&app.state, GetTickCount64(), -1, 2800);
        draw_frame(window);
    } else if (selected == CMD_SPIN_MISO) {
        miso_trigger_spin(&app.state);
        draw_frame(window);
    } else if (selected == CMD_SLEEP_MISO) {
        miso_trigger_sleep(&app.state, GetTickCount64());
        draw_frame(window);
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    POINT cursor;
    RECT rect;
    switch (message) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_INPUT:
            if (app.reactions) read_input((HRAWINPUT)lparam);
            return DefWindowProcW(window, message, wparam, lparam);
        case WM_TIMER:
            if (wparam == TIMER_ID && app.ready) draw_frame(window);
            return 0;
        case WM_LBUTTONDOWN:
            if (GetCursorPos(&cursor) && GetWindowRect(window, &rect)) {
                app.press_down = 1;
                app.dragging = 0;
                app.press_pos = cursor;
                app.drag_offset = (POINT){ cursor.x - rect.left, cursor.y - rect.top };
                SetCapture(window);
            }
            return 0;
        case WM_MOUSEMOVE:
            if (app.press_down && GetCursorPos(&cursor)) {
                if (!(wparam & MK_LBUTTON)) {
                    if (GetCapture() == window) ReleaseCapture();
                    app.press_down = 0;
                    if (app.dragging) {
                        app.dragging = 0;
                        save_settings(window);
                    }
                } else {
                    if (!app.dragging) {
                        int dx = cursor.x - app.press_pos.x;
                        int dy = cursor.y - app.press_pos.y;
                        if (dx * dx + dy * dy > 16) app.dragging = 1;
                    }
                    if (app.dragging) {
                        RECT area = work_area(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST));
                        move_pet(window, cursor.x - app.drag_offset.x, cursor.y - app.drag_offset.y, area);
                    }
                }
            }
            return 0;
        case WM_LBUTTONUP:
            if (app.press_down) {
                int was_drag = app.dragging;
                app.press_down = 0;
                app.dragging = 0;
                if (GetCapture() == window) ReleaseCapture();
                if (was_drag) {
                    save_settings(window);
                } else if (GetCursorPos(&cursor) && GetWindowRect(window, &rect)) {
                    int mid = (rect.left + rect.right) / 2;
                    miso_pet_pulse(&app.state, GetTickCount64(), cursor.x > mid ? 1 : -1, 2600);
                }
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (app.press_down || app.dragging) {
                int was_drag = app.dragging;
                app.press_down = 0;
                app.dragging = 0;
                if (was_drag) save_settings(window);
            }
            return 0;
        case WM_RBUTTONUP:
            if (!app.dragging && app.ready) open_menu(window);
            return 0;
        case WM_MEASUREITEM:
            if (wparam == 0) {
                measure_owner_menu(window, (MEASUREITEMSTRUCT *)lparam);
                return TRUE;
            }
            return FALSE;
        case WM_DRAWITEM:
            if (wparam == 0) {
                draw_owner_menu((const DRAWITEMSTRUCT *)lparam);
                return TRUE;
            }
            return FALSE;
        case WM_DPICHANGED:
            if (app.ready && size_surface(window)) {
                const RECT *suggested = (const RECT *)lparam;
                RECT area = work_area(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST));
                move_pet(window, suggested->left, suggested->top, area);
                if (app.dragging && GetCursorPos(&cursor) && GetWindowRect(window, &rect)) {
                    app.drag_offset = (POINT){ cursor.x - rect.left, cursor.y - rect.top };
                }
                draw_frame(window);
            }
            return 0;
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            if (app.ready && !app.dragging) {
                fit_position(window, 0);
                app.last_zcheck_ms = 0;
                ensure_visible_topmost(window, 0);
            }
            return 0;
        case WM_WINDOWPOSCHANGING:
            if (app.ready && !app.in_modal && lparam) {
                WINDOWPOS *wp = (WINDOWPOS *)lparam;
                wp->flags &= ~SWP_HIDEWINDOW;
                if (!(wp->flags & SWP_NOZORDER) && wp->hwndInsertAfter != HWND_TOPMOST) {
                    wp->hwndInsertAfter = HWND_TOPMOST;
                }
            }
            return DefWindowProcW(window, message, wparam, lparam);
        case WM_SHOWWINDOW:
            if (!wparam && app.ready && !app.in_modal) {
                PostMessageW(window, WM_APP + 1, 0, 0);
                return 0;
            }
            return DefWindowProcW(window, message, wparam, lparam);
        case WM_SYSCOMMAND:
            if ((wparam & 0xFFF0u) == SC_MINIMIZE && app.ready) return 0;
            return DefWindowProcW(window, message, wparam, lparam);
        case WM_APP + 1:
        case 0x031E: /* WM_DWMCOMPOSITIONCHANGED */
        case 0x0218: /* WM_POWERBROADCAST */
            if (app.ready) {
                app.last_zcheck_ms = 0;
                ensure_visible_topmost(window, 0);
                draw_frame(window);
            }
            return 0;
        case WM_ENDSESSION:
            if (wparam && app.ready) save_settings(window);
            return 0;
        case WM_DESTROY:
            if (app.ready) save_settings(window);
            app.ready = 0;
            KillTimer(window, TIMER_ID);
            if (app.reactions) use_reactions(window, 0);
            app.pw_stopping = 1;
            if (app.pw_wake_event) SetEvent(app.pw_wake_event);
            if (app.pw_thread) {
                WaitForSingleObject(app.pw_thread, 1500);
                CloseHandle(app.pw_thread);
                app.pw_thread = NULL;
            }
            if (app.pw_wake_event) {
                CloseHandle(app.pw_wake_event);
                app.pw_wake_event = NULL;
            }
            miso_sound_shutdown();
            miso_render_shutdown();
            release_surface(&app.surface);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wparam, lparam);
    }
}

static int run(int is_startup) {
    HANDLE instance_lock = CreateMutexW(NULL, FALSE, L"Local\\MisoDesktop.MainInstance");
    if (!instance_lock) {
        if (!is_startup) MessageBoxW(NULL, L"Windows could not start Miso.", L"Miso Desktop", MB_OK | MB_ICONERROR);
        return 1;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (!is_startup) MessageBoxW(NULL, L"Miso is already on your desktop.", L"Miso Desktop", MB_OK | MB_ICONINFORMATION);
        CloseHandle(instance_lock);
        return 0;
    }
    enable_dpi_awareness();
    load_settings();
    miso_sound_init();

    HINSTANCE instance = GetModuleHandleW(NULL);
    HICON icon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    WNDCLASSEXW window_class = {0};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hIcon = icon;
    window_class.hIconSm = icon;
    window_class.hCursor = LoadCursorW(NULL, IDC_HAND);
    window_class.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&window_class)) {
        MessageBoxW(NULL, L"Windows could not create Miso's window class.", cat_title(), MB_OK | MB_ICONERROR);
        miso_sound_shutdown();
        CloseHandle(instance_lock);
        return 1;
    }
    int is_positioned = app.settings.x != INT32_MIN;
    HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        CLASS_NAME, cat_title(), WS_POPUP, is_positioned ? app.settings.x : 0, is_positioned ? app.settings.y : 0,
        1, 1, NULL, NULL, instance, NULL);
    app.window = window;
    app.timer_ms = 16;
    if (!window || !size_surface(window) || !use_reactions(window, 1) || !SetTimer(window, TIMER_ID, (UINT)app.timer_ms, NULL)) {
        MessageBoxW(NULL, L"Miso could not start its window or receive keyboard and mouse activity.", cat_title(), MB_OK | MB_ICONERROR);
        if (window) DestroyWindow(window);
        miso_sound_shutdown();
        CloseHandle(instance_lock);
        return 1;
    }
    apply_options_from_settings();
    if (app.settings.show_sayings) {
        miso_say(&app.state, GetTickCount64(), L"Hello!! (=^\x2022\x03c9\x2022^=)", 4200);
    }

    app.pw_stopping = 0;
    app.pw_wake_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    app.pw_thread = CreateThread(NULL, 262144, password_thread_proc, NULL, 0x00010000, NULL);

    if (is_positioned) fit_position(window, 0);
    else reset_position(window);
    if (!draw_frame(window)) {
        MessageBoxW(NULL, L"Windows could not show Miso's transparent window.", cat_title(), MB_OK | MB_ICONERROR);
        DestroyWindow(window);
        CloseHandle(instance_lock);
        return 1;
    }
    app.ready = 1;
    ShowWindow(window, SW_SHOWNOACTIVATE);
    MSG message;
    int status;
    while ((status = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    CloseHandle(instance_lock);
    return status < 0;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, WCHAR *command_line, int show) {
    (void)instance;
    (void)previous;
    (void)show;
    return run(has_startup_arg(command_line));
}
