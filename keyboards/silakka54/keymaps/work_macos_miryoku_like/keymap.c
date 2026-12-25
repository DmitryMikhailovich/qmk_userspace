// Copyright 2023 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

#include "swapper.h"
#if KEY_ANALYZER_ENABLE
#include <string.h>
#endif

#define U_RDO SCMD(KC_Z)
#define U_PST LCMD(KC_V)
#define U_CPY LCMD(KC_C)
#define U_CUT LCMD(KC_X)
#define U_UND LCMD(KC_Z)
#define U_REF LCMD(KC_R)
#define U_CTAB LCMD(KC_W)
#define U_NTAB LCMD(KC_T)
#define U_LANG LALT(KC_SPC)

#if KEY_ANALYZER_ENABLE
#define KEY_USAGE_CAPACITY 127
#define KEY_USAGE_SAVE_INTERVAL 60000

typedef struct {
    uint16_t keycode;
    uint16_t reserved;
    uint32_t count;
} key_usage_entry_t;

static key_usage_entry_t key_usage_counts[KEY_USAGE_CAPACITY];
static bool key_usage_table_full_reported = false;
static bool key_usage_dirty = false;
static uint32_t key_usage_dirty_since = 0;

static uint16_t resolve_key_usage_keycode(uint16_t keycode, keyrecord_t *record) {
    if (IS_QK_MOD_TAP(keycode)) {
        if (record->tap.count > 0) {
            return QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
        }

        switch (QK_MOD_TAP_GET_MODS(keycode)) {
            case MOD_LCTL:
                return KC_LCTL;
            case MOD_LSFT:
                return KC_LSFT;
            case MOD_LALT:
                return KC_LALT;
            case MOD_LGUI:
                return KC_LGUI;
            case MOD_RCTL:
                return KC_RCTL;
            case MOD_RSFT:
                return KC_RSFT;
            case MOD_RALT:
                return KC_RALT;
            case MOD_RGUI:
                return KC_RGUI;
            default:
                return keycode;
        }
    }

    if (IS_QK_LAYER_TAP(keycode)) {
        return record->tap.count > 0 ? QK_LAYER_TAP_GET_TAP_KEYCODE(keycode) : MO(QK_LAYER_TAP_GET_LAYER(keycode));
    }

    return keycode;
}
#endif


// Define lighting layers for the internal LED
const rgblight_segment_t PROGMEM my_capslock_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_ORANGE}    // Light the single LED (LED 0) orange when Caps Lock is active
);

const rgblight_segment_t PROGMEM my_capswords_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_PINK}    // Light the single LED (LED 0) pink when Caps Word is active
);

const rgblight_segment_t PROGMEM my_nav_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_BLUE}   // Light the single LED (LED 0) blue when layer NAV is active
);

const rgblight_segment_t PROGMEM my_num_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_GREEN}  // Light the single LED (LED 0) green when layer NUM is active
);

const rgblight_segment_t PROGMEM my_fun_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_WHITE}  // Light the single LED (LED 0) white when layer FUN is active
);

const rgblight_segment_t PROGMEM my_esc_layer[] = RGBLIGHT_LAYER_SEGMENTS(
    {0, 1, HSV_PURPLE} // Light the single LED (LED 0) purple while the Esc layer is active
);

// Layer priority: Caps Lock > Caps Word > Esc layer > other layers
const rgblight_segment_t* const PROGMEM my_rgb_layers[] = RGBLIGHT_LAYERS_LIST(
    my_nav_layer,    // Layer NAV: Layer NAV indicator (priority 1)
    my_num_layer,    // Layer NUMPAD: Layer NUMPAD indicator (priority 2)
    my_fun_layer,    // Layer FUN: Layer FUN indicator (priority 3)
    my_esc_layer,    // Layer ESC: Esc layer indicator (priority 4)
    my_capswords_layer,   // Layer BASE: Caps Words indicator (priority 5)
    my_capslock_layer   // Layer BASE: Caps Lock indicator (highest priority)
);

bool sw_app_active = false;
bool sw_app_shifted = false;
bool sw_win_active = false;
bool sw_win_shifted = false;
bool sw_lang_active = false;
bool sw_lang_shifted = false;

enum keycodes {
    SW_APP = SAFE_RANGE,
    SW_WIN,
    SW_LANG,
#if KEY_ANALYZER_ENABLE
    USAGE_DUMP,
    USAGE_RESET,
#endif
};

#if KEY_ANALYZER_ENABLE
#define KEY_ANALYZER_DUMP_KEY USAGE_DUMP
#define KEY_ANALYZER_RESET_KEY USAGE_RESET
#else
#define KEY_ANALYZER_DUMP_KEY XXXXXXX
#define KEY_ANALYZER_RESET_KEY XXXXXXX
#endif

KEYCODE_STRING_NAMES_USER(
    KEYCODE_STRING_NAME(SW_APP),
    KEYCODE_STRING_NAME(SW_WIN),
    KEYCODE_STRING_NAME(SW_LANG)
);

enum layers {
    BASE,
    NAV,
    NUMPAD,
    FUN,
    HOLD_ESC,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [BASE] = LAYOUT(
        KC_GRV,  KC_1,         KC_2,         KC_3,         KC_4,         KC_5,                               KC_6,    KC_7,         KC_8,         KC_9,         KC_0,            KC_EQL,
        KC_TAB,  KC_Q,         KC_W,         KC_E,         KC_R,         KC_T,                               KC_Y,    KC_U,         KC_I,         KC_O,         KC_P,            KC_MINS,
        LT(HOLD_ESC, KC_ESC), LCTL_T(KC_A), LALT_T(KC_S), LGUI_T(KC_D), LSFT_T(KC_F), KC_G,                  KC_H,    RSFT_T(KC_J), RGUI_T(KC_K), LALT_T(KC_L), RCTL_T(KC_SCLN), KC_QUOT,
       KC_LSFT,  KC_Z,         KC_X,         KC_C,         KC_V,         KC_B,                               KC_N,    KC_M,         KC_COMM,      KC_DOT,       KC_SLSH,         KC_RSFT,
                                                             MO(NUMPAD), MO(NAV), KC_SPC,            KC_ENT, KC_BSPC, LT(FUN, KC_DEL)
    ),
    [NAV] = LAYOUT(
        SW_WIN,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                                               XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        SW_APP,  XXXXXXX, U_CTAB,  XXXXXXX, U_REF,   U_NTAB,                                                XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, KC_LBRC, KC_RBRC,
        SW_LANG, KC_LCTL, KC_LALT, KC_LGUI, KC_LSFT, XXXXXXX,                                               KC_LEFT,  KC_DOWN, KC_UP,   KC_RGHT, XXXXXXX, KC_CAPS,
        XXXXXXX, U_UND,   U_CUT,   U_CPY,   U_PST,   XXXXXXX,                                               KC_HOME,  KC_PGDN, KC_PGUP, KC_END,  KC_BSLS, CW_TOGG,
                                            XXXXXXX, _______, XXXXXXX,                             _______, _______,  _______
    ),
    [NUMPAD] = LAYOUT(
        XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                                               XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                                               XXXXXXX,  KC_7,    KC_8,    KC_9,    KC_MINS, KC_EQL,
        XXXXXXX,  KC_LCTL, KC_LALT, KC_LGUI, KC_LSFT, XXXXXXX,                                               XXXXXXX,  KC_4,    KC_5,    KC_6,    KC_PDOT, XXXXXXX,
        XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                                               KC_0,     KC_1,    KC_2,    KC_3,    KC_PSLS, KC_BSLS,
                                             _______, XXXXXXX, XXXXXXX,                              KC_ENT, KC_BSPC,  KC_DEL
    ),
    [FUN] = LAYOUT(
        QK_BOOT,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                                               XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                                                 KC_F6,    KC_F7,   KC_F8,   KC_F9,   KC_F10,  XXXXXXX,
        XXXXXXX,  KC_LCTL, KC_LALT, KC_LGUI, KC_LSFT, XXXXXXX,                                               XXXXXXX,  KC_RSFT, KC_RGUI, KC_LALT, KC_RCTL, XXXXXXX,
        XXXXXXX,  KC_F11,  KC_F12,  XXXXXXX, XXXXXXX, XXXXXXX,                                               XXXXXXX,  XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                             XXXXXXX, XXXXXXX,  XXXXXXX,                            XXXXXXX, XXXXXXX,  XXXXXXX
    ),
    [HOLD_ESC] = LAYOUT(
        KEY_ANALYZER_RESET_KEY, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, KEY_ANALYZER_DUMP_KEY,                   XXXXXXX, KC_BRMD, KC_BRMU, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX, XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,                                            KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, KC_MPLY, KC_MUTE,
        _______, KC_LCTL,  KC_LALT,  KC_LGUI,  KC_LSFT,  XXXXXXX,                                            KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, XXXXXXX, KC_CAPS,
        XXXXXXX, XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,  XXXXXXX,                                            KC_HOME, KC_PGDN, KC_PGUP, KC_END,  XXXXXXX, CW_TOGG,
                                               XXXXXXX,  XXXXXXX,  XXXXXXX,                         _______, _______,  KC_CAPS
    ),
};


void keyboard_post_init_user(void) {
#if KEY_ANALYZER_ENABLE
    if (eeconfig_is_user_datablock_valid()) {
        eeconfig_read_user_datablock(key_usage_counts, 0, sizeof(key_usage_counts));
    } else {
        memset(key_usage_counts, 0, sizeof(key_usage_counts));
        eeconfig_update_user_datablock(key_usage_counts, 0, sizeof(key_usage_counts));
    }
#endif

    // Keep the base LED off; only status and layer overlays should light it.
    rgblight_layers = my_rgb_layers;
    rgblight_enable_noeeprom();
    rgblight_sethsv_noeeprom(HSV_OFF);
    rgblight_set_layer_state(5, host_keyboard_led_state().caps_lock);
}

// Enable/disable layers based on caps lock state
bool led_update_user(led_t led_state) {
    rgblight_set_layer_state(5, led_state.caps_lock);
    return true;
}

// Enable/disable layers based on layer state
layer_state_t layer_state_set_user(layer_state_t state) {
    // Clear all layer states first
    rgblight_set_layer_state(0, false);
    rgblight_set_layer_state(1, false);
    rgblight_set_layer_state(2, false);
    rgblight_set_layer_state(3, false);
    rgblight_set_layer_state(4, false);
    // Caps Lock is managed by led_update_user(). Do not clear it here: a layer
    // transition does not trigger a host LED-state update.

    // Set the current active layer
    switch (get_highest_layer(state)) {
        case NAV:
            rgblight_set_layer_state(0, true);  // Layer NAV = blue
            break;
        case NUMPAD:
            rgblight_set_layer_state(1, true);  // Layer NUMPAD = green
            break;
        case FUN:
            rgblight_set_layer_state(2, true);  // Layer FUN = white
            break;
        case HOLD_ESC:
            rgblight_set_layer_state(3, true);  // Layer ESC = purple
            break;
        default:
            // Layer 0 - no layer color, only caps lock and caps words will show
            break;
    }
    return state;
}

#if KEY_ANALYZER_ENABLE
static void record_key_usage(uint16_t keycode) {
    if (keycode == KC_NO || keycode == KC_TRNS) {
        return;
    }

    for (uint8_t i = 0; i < KEY_USAGE_CAPACITY; i++) {
        key_usage_entry_t *entry = &key_usage_counts[i];
        if (entry->keycode == keycode) {
            if (entry->count < UINT32_MAX) {
                entry->count++;
                if (!key_usage_dirty) {
                    key_usage_dirty_since = timer_read32();
                }
                key_usage_dirty = true;
            }
            return;
        }
        if (entry->keycode == KC_NO) {
            entry->keycode = keycode;
            entry->count = 1;
            if (!key_usage_dirty) {
                key_usage_dirty_since = timer_read32();
            }
            key_usage_dirty = true;
            return;
        }
    }

    if (!key_usage_table_full_reported) {
        uprintf("key usage table full; reset counts to track new keycodes\n");
        key_usage_table_full_reported = true;
    }
}

static void persist_key_usage(void) {
    if (!key_usage_dirty) {
        return;
    }

    eeconfig_update_user_datablock(key_usage_counts, 0, sizeof(key_usage_counts));
    key_usage_dirty = false;
}

void housekeeping_task_user(void) {
    if (key_usage_dirty && timer_elapsed32(key_usage_dirty_since) >= KEY_USAGE_SAVE_INTERVAL) {
        persist_key_usage();
    }
}

static void print_key_usage(void) {
    persist_key_usage();
    uprintf("keycode\tcount\tname\n");
    for (uint8_t i = 0; i < KEY_USAGE_CAPACITY; i++) {
        const key_usage_entry_t *entry = &key_usage_counts[i];
        if (entry->keycode != KC_NO) {
            uprintf("0x%04X\t%lu\t%s\n", entry->keycode, (unsigned long)entry->count, get_keycode_string(entry->keycode));
        }
    }
}

static void reset_key_usage(void) {
    memset(key_usage_counts, 0, sizeof(key_usage_counts));
    key_usage_dirty = true;
    persist_key_usage();
    key_usage_table_full_reported = false;
    uprintf("key usage counts reset\n");
}
#endif

// https://github.com/qmk/qmk_firmware/blob/user-keymaps-still-present/users/callum/callum.c
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#if KEY_ANALYZER_ENABLE
    switch (keycode) {
        case USAGE_DUMP:
            if (record->event.pressed) {
                print_key_usage();
            }
            return false;
        case USAGE_RESET:
            if (record->event.pressed) {
                reset_key_usage();
            }
            return false;
        default:
            if (record->event.pressed) {
                record_key_usage(resolve_key_usage_keycode(keycode, record));
            }
            break;
    }
#endif

    bool is_shifted = get_mods() & MOD_BIT(KC_LSFT) || get_mods() & MOD_BIT(KC_RSFT);
    update_swapper(
        &sw_win_active, &sw_win_shifted, KC_LGUI, KC_GRV, SW_WIN, MO(NAV),
        keycode, record, is_shifted
    );
    update_swapper(
        &sw_app_active, &sw_app_shifted, KC_LGUI, KC_TAB, SW_APP, MO(NAV),
        keycode, record, is_shifted
    );
    update_swapper(
        &sw_lang_active, &sw_lang_shifted, KC_LOPT, KC_SPC, SW_LANG, MO(NAV),
        keycode, record, is_shifted
    );

    return true;
}

// Enable/disable layers based on caps word state
void caps_word_set_user(bool active) {
    rgblight_set_layer_state(4, active);
}
