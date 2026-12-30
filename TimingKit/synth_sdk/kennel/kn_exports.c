#define OP1_ENG_PAGE_RAW 1                            /* op1_plugin.h: _op1_eng_page stays exported for API-1 files */
/*
 * Core symbols a plugin file may import (docs/plugin-format.md "Imports"), by ELF name (with the C underscore).
 * Add a symbol here when a plugin needs it; never remove or change one a released plugin uses.
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
 */
#include "../op1_synth.h"
#include "../seq/seq_text.h"
#include "../op1_feature.h"
#include "../op1_feature_tape.h"
#include "../op1_feature_seq.h"
#include "../op1_feature_midi.h"
#include "../op1_feature_sampler.h"
#include "kn_load.h"
#include "kn_fat.h"                                             /* disk mode presets (fxpresets) */
extern const kn_fat_dev_t kn_img_dev;                            /* kennel/kn_tapes.c */
void kn_log_line(const char *file, const char *msg);             /* kennel/kn_boot.c */
#include "kn_gfx.h"
#include "../op1_feature_drum_synth.h"
#include "../op1_feature_sound.h"
#include "../op1_input.h"
#include "../op1_bus.h"
#include "../op1_feature_screen.h"
#include "../cf3/cf3_light.h"                         /* cf3's light (cf3/cf3_light.c) */
#include "../cf3/cf3_layer.h"                         /* cf3's layers, sprites, trails (cf3/cf3_layer.c) */
#include "../cf3/cf3_shapes.h"                        /* cf3's 2D shapes (cf3/cf3_shapes.c) */
#include "../cf3/cf3_shade.h"
#if KN_DIAG
#include "kn_diag.h"
#endif
#include "kn_l1.h"
#include "../op1_feature_lforec.h"
#include "../op1_feature_lfo.h"                    /* op1_lfo_reset, op1_lfo_push */
#include "../op1_keyvel.h"
#include "../op1_keyfilter.h"
#include "../op1_link.h"
#include "../cf3/cf3.h"                                /* cf3: cf3/cf3.c, the core's 3D library */

extern volatile int32_t tm_xoff;
int32_t op1_tune_inc(int midi);                               /* kennel/kn_tune.c (TUNER) */
int op1_tune_key(int voice);
void kn_tune_event(int id, int32_t arg);                              /* tape/tm.c */
#include "kn_tune.h"
#include "kn_mpe.h"                                                    /* TUNER's MPE out */                                                   /* the TUNER page's core side */
int kn_switch_count(void), kn_switch_get(int i);
const char *kn_switch_label(int i);
void kn_switch_set(int i, int on);
#include "kn_setpage.h"
#include "kn_space.h"
int32_t sf_text(void *r, int32_t x, int32_t y, int32_t s, const char *t, int32_t w, const uint8_t *c);   /* kn_text.c */
void kn_demo_draw(void *r, int shift), kn_demo_turn(int knob, int st), kn_demo_push(int knob);   /* screens/soon.c */
int kn_demo_rows(void), kn_demo_textview(void); const char *kn_demo_row(int i, char *v);
void kn_demo_rowturn(int i, int st), kn_demo_rowpush(int i);                           /* screens/soon.c */

void *read_fx_param_safe(int slot, int pos);
#include "../op1_disk.h"
#include "kn_usbaudio.h"                              /* op1_usb_audio.h; usb_tracks_set */
#include "kn_fxpre.h"                                 /* kn_fxp_register (kennel/kn_presets.c) */
#include "kn_scenes.h"                                /* kn_scene_register, kn_scene_arm, kn_scene_rows (kennel/kn_scene_hook.c) */
#include "kn_seqpre.h"                                /* kn_sp_scene_get / put */
const void *kn_seq_store_at(int i);                   /* kennel/kn_seq.c */
int kn_feature_count(void);                           /* kennel/kn_features.c: the Keyboard area's tab search */
const op1_feature_t *kn_feature_at(int i);
int synth_load_parse(void *json, int mode);           /* kennel/kn_patch_safe.c */
int dp_load_parse(void *json, int mode);              /* kennel/kn_drum.c */
typedef int (*kn_row_cb)(void *, int, char **, char **);
int kn_pt_query(const char *q, kn_row_cb cb, void *arg);       /* kennel/kn_preset_tools.c */
int kn_key_held_ms(int code);                         /* kennel/kn_core.c */
/* nonzero while the Keyboard area is open over the synth screen: its feature defines it (strong); this weak zero is for a core
 * without it, and the row below lets a plugin (fxpresets: no hold-to-save then) read it */
volatile uint8_t kn_kbarea_shown __attribute__((weak));
extern volatile uint8_t kn_shift_combined;
int kn_tapeview_holds_seq(void);                       /* kennel/kn_midi.c */
extern volatile uint8_t kn_seq_hold_ate;               /* kennel/kn_midi.c */            /* dispatcher.c key_event_hook */
int kn_kq_push(int code, int down), kn_mx_fx_plugin(int n);   /* kennel/kn_midi.c, dispatcher.c */
extern const char *op1_fx_order_names[];
extern const int op1_fx_count;
const struct op1_lfo_type *kn_lfo_owner(const int16_t *w);           /* kennel/kn_lfo.c: LFO presets (fxpresets) */
extern const struct op1_lfo_type *kn_lfo_types[];
extern int kn_lfo_n;
/* clock pages (screens/sysmon.c, usbout.c, settings.c as files): their core sides */
extern volatile uint32_t sm_aud_busy, sm_aud_max, sm_aud_max_period, sm_wb[SMC_N + 2], sm_wb_reset, sm_gap_min, sm_wb_fxn, sm_wb_lfo;
extern void *volatile sm_idle_obj;
extern volatile uint32_t *const sm_ps_prof, *const sm_dp_prof;
extern volatile int32_t *const sm_db_err;
extern uint8_t ci_beats, ci_click, ci_click_fx;
void usbout_save(int on), countin_save(int idx), click_save(int v), clickfx_save(int v);
void recthr_save(int v);
extern uint8_t kn_pick_idx; void pick_save(int v);   /* ENCODER STEP (screens/settings_store.c) */
extern uint8_t usb_oplab; void oplab_save(int v);    /* USB AUDIO = OP-LAB (screens/settings_store.c) */
extern uint8_t kn_out_mono; void mono_save(int v);   /* OUTPUT stereo / mono (screens/settings_store.c) */
extern uint8_t kn_edit_fade; void editfade_save(int v);   /* EDIT FADE (screens/settings_store.c) */
extern uint8_t kn_stlink; void stlink_save(int v);         /* STEREO LINK (screens/settings_store.c) */
#include "kn_colours.h"                          /* COLOURS' row (kennel/kn_colours.c) */

extern volatile uint32_t kn_loaded,kn_failed,kn_skipped,kn_shed_voices,kn_arena_lo,kn_arena_hi;
extern volatile uint32_t kn_bt_split[8], kn_bt_kennel[2], kn_lz_on;
extern volatile uint32_t kn_hang[];                     /* kennel/kn_wdog.c */
int sp_adsr_stock(void *,int16_t *,const int16_t *,const int16_t *);
void dpu_sync_auto(void);
void op1_clock_tm(int32_t out[6]);                              /* kennel/kn_core.c */
#if !KN_DIAG && !defined(OP1_HOST)
const char *kd_engine_name(int order)                /* kn_diag.c's, for cores without page 7: every core exports it */
{
    extern const char *op1_engine_names[];
    extern const int op1_engine_count;
    if (order <= 0 || order >= op1_engine_count) return "iter";
    const char *n = op1_engine_names[order - 1];
    return n && *n ? n : "?";
}
#endif
const kn_export kn_exports[] = {
    {"_op1_harmony_context",(uint32_t)op1_harmony_context},
    {"_op1_seq_note_on_quantized",(uint32_t)op1_seq_note_on_quantized},
    {"_op1_input_tuner_active",(uint32_t)op1_input_tuner_active},
    {"_op1_input_current",(uint32_t)op1_input_current},      /* op1_input.h: the input engine in the synth slot, or 0 (kennel/kn_input.c) */
    {"_op1_input_gain_db",(uint32_t)op1_input_gain_db},
    {"_op1_screen_draw_cached",(uint32_t)op1_screen_draw_cached},
    {"_op1_screen_cached_extra",(uint32_t)op1_screen_cached_extra},   /* static drawing joins the cached prefix */
    {"_op1_screen_hash",(uint32_t)op1_screen_hash},             /* frame skip (screens/guiskip.c, op1r 59) */
#ifdef KN_CACHE_VERIFY
    {"_op1_cv_note",(uint32_t)op1_cv_note},                     /* the caches' self-check (debug build only) */
    {"_op1_cv_nohash",(uint32_t)op1_cv_nohash},
#endif
    {"_op1_screen_redraw",(uint32_t)op1_screen_redraw},
    {"_op1_screen_regions",(uint32_t)op1_screen_regions},       /* static / dynamic screen regions (op1r 59) */
    {"_op1_screen_static",(uint32_t)op1_screen_static},
    {"_op1_screen_static_done",(uint32_t)op1_screen_static_done},
    {"_op1_screen_static_dirty",(uint32_t)op1_screen_static_dirty},
    {"_op1_gfx_heavy",(uint32_t)op1_gfx_heavy},             /* the frame governor's level, kennel/kn_gfx.c */
    {"_op1_drum_synth_register",(uint32_t)op1_drum_synth_register},
    {"_op1_drum_synth_svg",(uint32_t)op1_drum_synth_svg},
    {"_op1_drum_synth_save_epoch",(uint32_t)op1_drum_synth_save_epoch},
    {"_op1_drum_synth_patch_busy",(uint32_t)op1_drum_synth_patch_busy},
    {"_op1_drum_synth_stock_type",(uint32_t)op1_drum_synth_stock_type},
    {"_op1_drum_synth_stock_normalize",(uint32_t)op1_drum_synth_stock_normalize},
    {"_op1_sampler_preset_count",(uint32_t)op1_sampler_preset_count},
    {"_op1_sampler_preset",(uint32_t)op1_sampler_preset},
    {"_op1_sampler_register",(uint32_t)op1_sampler_register},
    {"_sp_adsr_stock",(uint32_t)sp_adsr_stock},
    {"_sb_open",(uint32_t)sb_open}, {"_sb_close",(uint32_t)sb_close}, {"_sb_is_open",(uint32_t)sb_is_open},   /* sample browser */
    {"_sb_turn",(uint32_t)sb_turn}, {"_sb_pick",(uint32_t)sb_pick}, {"_sb_page",(uint32_t)sb_page},          /* (screens/sbrowse.c) */
    {"_dpu_sync_auto",(uint32_t)dpu_sync_auto},
    {"_sm_cy",(uint32_t)sm_cy},
#if KN_DIAG                                                    /* monitor page 7: the test build only (rows kept in place) */
    {"_kd_view",(uint32_t)kd_view}, {"_kd_reset",(uint32_t)kd_reset}, {"_kd_set_mode",(uint32_t)kd_set_mode},   /* diagnostic */
#endif
    {"_op1_l1_claim",(uint32_t)op1_l1_claim}, {"_op1_l1_claim_state",(uint32_t)op1_l1_claim_state}, {"_op1_l1_sine_quarter",(uint32_t)op1_l1_sine_quarter},   /* L1 pool (kn_l1.c) */
    {"_op1_l1_claim_state_prio",(uint32_t)op1_l1_claim_state_prio},                                           /* (the FX partition first: denoise) */
#if KN_DIAG
    {"_kd_set_l1",(uint32_t)kd_set_l1},
    {"_kd_set_switch",(uint32_t)kd_set_switch},                                                                /* page 7 switches */
#endif
    {"_kn_arena_lo",(uint32_t)&kn_arena_lo}, {"_kn_arena_hi",(uint32_t)&kn_arena_hi},                         /* the code arena (scale.c) */
#if KN_DIAG
    {"_kd_h0_view",(uint32_t)kd_h0_view},                                                                      /* monitor page 4: heap 0 */
    {"_kd_live",(uint32_t)kd_live},                                                                            /* page 7 shows: counters on */
#endif
    {"_kd_engine_name",(uint32_t)kd_engine_name},                                                              /* engine names (page 7 calls it directly) */
    {"_kn_loaded",(uint32_t)&kn_loaded}, {"_kn_failed",(uint32_t)&kn_failed}, {"_kn_skipped",(uint32_t)&kn_skipped},
    {"_kn_shed_voices",(uint32_t)&kn_shed_voices},
    {"_kn_bt_split",(uint32_t)&kn_bt_split}, {"_kn_bt_kennel",(uint32_t)&kn_bt_kennel},   /* boot stage ms (kn_boottime.c) */
    {"_kn_hang",(uint32_t)&kn_hang},                     /* the last hang's record (kn_wdog.c), monitor page 4 */
    {"_kn_lz_on",(uint32_t)&kn_lz_on},                   /* lazy stock screens this boot (kn_lzscr.c) */   /* soft overload: voices shed (kennel/kn_shed.c) */
    { "_op1_sound_fade", (uint32_t)op1_sound_fade },
    { "_op1_sound_apply", (uint32_t)op1_sound_apply },
    { "_op1_sound_editor_open", (uint32_t)op1_sound_editor_open },
    { "_op1_sound_engine", (uint32_t)op1_sound_engine },
    { "_op1_sound_fx", (uint32_t)op1_sound_fx },
    { "_op1_sound_fx_ready", (uint32_t)op1_sound_fx_ready },
    { "_op1_sound_lfo_ready", (uint32_t)op1_sound_lfo_ready },
    { "_op1_eng_page",        (uint32_t)op1_eng_page },   /* plugin API 1 files only (pack.py refuses it for 2) */
    { "_op1_engine_page_get", (uint32_t)op1_engine_page_get },   /* owned engine pages, plugin API 2 (kn_features.c) */
    { "_op1_engine_page_set", (uint32_t)op1_engine_page_set },
    { "_op1_engine_page_clear", (uint32_t)op1_engine_page_clear },
    { "_op1_dbg",             (uint32_t)op1_dbg },
    { "_op1_fx_page",         (uint32_t)op1_fx_page },
    { "_op1_fx_wrap",         (uint32_t)op1_fx_wrap },
    { "_op1_fx_main_steps",   (uint32_t)op1_fx_main_steps },
    { "_op1_engine_knob_steps", (uint32_t)op1_engine_knob_steps },
    { "_op1_engine_shift", (uint32_t)op1_engine_shift },
    { "_op1_fx_shift",     (uint32_t)op1_fx_shift },          /* kennel/kn_fxshift.h (dispatcher.c) */
    { "_op1_fx_shift_field", (uint32_t)op1_fx_shift_field },  /* kennel/kn_fxshift.h: Shift pages (dispatcher.c) */
    { "_op1_fx_shift_alt",   (uint32_t)op1_fx_shift_alt },
    { "_op1_fx_shift_order", (uint32_t)op1_fx_shift_order },  /* a Shift-page field turned in the FX's order (kn_fxshift.h) */
    { "_op1_fx_shift_state", (uint32_t)op1_fx_shift_state },
    { "_op1_last_note",      (uint32_t)op1_last_note },       /* kennel/kn_features.c */
    { "_op1_lfo_record",       (uint32_t)op1_lfo_record },        /* op1_feature_lforec.h (kennel/kn_lfo_rec.c) */
    { "_op1_lfo_record_store", (uint32_t)op1_lfo_record_store },
    { "_op1_shift_steps",      (uint32_t)op1_shift_steps },       /* (dispatcher.c) */
    { "_op1_engine_record",       (uint32_t)op1_engine_record },        /* op1_plugin.h, an engine's record (kennel/kn_lfo_rec.c) */
    { "_op1_engine_record_store", (uint32_t)op1_engine_record_store },
    { "_op1_engine_shift_record", (uint32_t)op1_engine_shift_record },  /* (dispatcher.c) */
    { "_op1_engine_page_field", (uint32_t)op1_engine_page_field },    /* (dispatcher.c) */
    { "_op1_engine_page_record", (uint32_t)op1_engine_page_record },  /* (dispatcher.c) */
    { "_op1_engine_record_fix", (uint32_t)op1_engine_record_fix },    /* (dispatcher.c; Amp's CAB name) */
    { "_op1_engine_shift_off",  (uint32_t)op1_engine_shift_off },
    { "_op1_engine_data",       (uint32_t)op1_engine_data },          /* op1_plugin.h, an engine's data (kennel/kn_lfo_rec.c) */
    { "_op1_engine_data_store", (uint32_t)op1_engine_data_store },
    { "_op1_engine_word_set",   (uint32_t)op1_engine_word_set },      /* op1_plugin.h, an engine's words 5..7 from its input (kennel/kn_eng_hooks.c) */
    { "_op1_engine_words",      (uint32_t)op1_engine_words },         /* plugin API 3: the sound's words, any thread (kennel/kn_eng_hooks.c) */
    { "_op1_audio_load",        (uint32_t)op1_audio_load },           /* plugin API 3: the audio callback's load (dispatcher.c) */
    { "_op1_fx_push_bit",  (uint32_t)op1_fx_push_bit },
    { "_op1_sc_source",       (uint32_t)op1_sc_source },  /* sidechain sources (screens/fxroute.c, op1r 52) */
    { "_read_fx_param_safe",  (uint32_t)read_fx_param_safe },
    { "_sq_text",             (uint32_t)sq_text },
    { "_sq_line",             (uint32_t)sq_line },
    { "_sq_num",              (uint32_t)sq_num },
    { "_sq_cat",              (uint32_t)sq_cat },
    { "_sq_node_rotate",      (uint32_t)sq_node_rotate },
    { "_sq_synth_knobs_live", (uint32_t)sq_synth_knobs_live },
    { "_sq_fx_knobs_live",    (uint32_t)sq_fx_knobs_live },
    { "_op1_note_on",         (uint32_t)op1_note_on },        /* feature API (op1_feature.h) */
    { "_op1_note_off",        (uint32_t)op1_note_off },
    { "_op1_music",           (uint32_t)&op1_music },
    { "_op1_music_publish",   (uint32_t)op1_music_publish },  /* feature services */
    { "_op1_alloc",           (uint32_t)op1_alloc },
    { "_op1_toast",           (uint32_t)op1_toast },
    { "_op1_toast_kind",      (uint32_t)op1_toast_kind },
    { "_op1_toast_kind2",     (uint32_t)op1_toast_kind2 },
    { "_op1_midi_send",       (uint32_t)op1_midi_send },
    { "_op1_setting_get",     (uint32_t)op1_setting_get },
    { "_op1_setting_set",     (uint32_t)op1_setting_set },
    { "_op1_setting_value",   (uint32_t)op1_setting_value },
    { "_op1_setting_get_str", (uint32_t)op1_setting_get_str },
    { "_op1_key_velocity",    (uint32_t)&op1_key_velocity },  /* op1_keyvel.h: key velocity (kennel/kn_keys.c) */
    { "_op1_key_filter",      (uint32_t)&op1_key_filter },    /* op1_keyfilter.h: the trigger guard (kennel/kn_midi.c) */
    { "_op1_key_push",        (uint32_t)op1_key_push },
    { "_op1_setting_set_str", (uint32_t)op1_setting_set_str },
    { "_sm_aud_busy",         (uint32_t)&sm_aud_busy },       /* clock pages: sysmon (screens/sysmon_core.c) */
    { "_sm_aud_max",          (uint32_t)&sm_aud_max },
    { "_sm_aud_max_period",   (uint32_t)&sm_aud_max_period },
    { "_sm_wb",               (uint32_t)&sm_wb },             /* the slowest block's split since the page asked */
    { "_sm_wb_reset",         (uint32_t)&sm_wb_reset },
    { "_sm_gap_min",          (uint32_t)&sm_gap_min },
    { "_sm_wb_fxn",           (uint32_t)&sm_wb_fxn },         /* synth / drum FX renders in the slowest block */
    { "_sm_wb_lfo",           (uint32_t)&sm_wb_lfo },         /* LFO pass cycles in the slowest block (kn_lfo.c) */
    { "_sm_idle_obj",         (uint32_t)&sm_idle_obj },
    { "_sm_ps_prof",          (uint32_t)&sm_ps_prof },
    { "_sm_dp_prof",          (uint32_t)&sm_dp_prof },
    { "_sm_db_err",           (uint32_t)&sm_db_err },
    { "_usb_tracks_live",     (uint32_t)&usb_tracks_set },    /* the USB AUDIO row's word (settings); the core's own usb_tracks_live follows it (kennel/kn_usbaudio.c) */
    { "_usbout_save",         (uint32_t)usbout_save },
    { "_op1_countin_register", (uint32_t)op1_countin_register },
    { "_op1_countin_start", (uint32_t)op1_countin_start },
    { "_op1_countin_pending", (uint32_t)op1_countin_pending },
    { "_op1_countin_cancel", (uint32_t)op1_countin_cancel },
    { "_ci_beats",            (uint32_t)&ci_beats },          /* settings (tape/countin.c, settings_store.c) */
    { "_ci_click",            (uint32_t)&ci_click },          /* metronome sound (tape/countin.c, settings red) */
    { "_countin_save",        (uint32_t)countin_save },
    { "_ci_sound",            (uint32_t)&ci_sound },          /* COUNT-IN = SOUND and its threshold (tape/countin.c, 2026-11-30) */
    { "_ci_thr",              (uint32_t)&ci_thr },
    { "_recthr_save",         (uint32_t)recthr_save },
    { "_click_save",          (uint32_t)click_save },
    { "_ci_click_fx",         (uint32_t)&ci_click_fx },       /* the click through the master FX (kennel/kn_tape.c, settings red push) */
    { "_clickfx_save",        (uint32_t)clickfx_save },
    { "_tm_pos",              (uint32_t)tm_pos },             /* tape features (op1_feature_tape.h) */
    { "_tm_n",                (uint32_t)&tm_n },
    { "_tm_xoff",             (uint32_t)&tm_xoff },           /* STEFAN's transport keep-alive jumps (tape/tm.c; midiseq) */
    { "_pu_mode",             (uint32_t)&pu_mode },
    { "_op1_db_last_err",     (uint32_t)&op1_db_last_err },   /* op1_db_write (op1_synth.h): tape markers */
    { "_op1_key_down",        (uint32_t)op1_key_down },
    { "_op1_key_up",          (uint32_t)op1_key_up },
    { "_op1_text_entry",       (uint32_t)op1_text_entry },      /* text entry, undo area, tape edits (Maiko rebuild) */
    { "_op1_text_entry_close", (uint32_t)op1_text_entry_close },
    { "_op1_text_entry_open",  (uint32_t)op1_text_entry_open },
    { "_op1_edit_owns_turns",  (uint32_t)op1_edit_owns_turns },   /* RENAME IN PLACE: the list turns are its own */
    { "_op1_undo_area",        (uint32_t)op1_undo_area },
    { "_op1_fx_big",           (uint32_t)op1_fx_big },
    { "_op1_fx_fast",          (uint32_t)op1_fx_fast },
    { "_op1_tape_edit_now",    (uint32_t)op1_tape_edit_now },
    { "_op1_tape_tool_edit",   (uint32_t)op1_tape_tool_edit },   /* TAPEEDIT: its edits through undo (kn_tape.c) */
    { "_op1_heap_alloc",       (uint32_t)op1_heap_alloc },
    { "_op1_heap_free",        (uint32_t)op1_heap_free },
    { "_op1_heap_free_bytes",  (uint32_t)op1_heap_free_bytes },
    { "_op1_sampler_preset_room", (uint32_t)op1_sampler_preset_room },   /* TAPEEDIT: a sampler preset (kn_presets.c) */
    { "_op1_sampler_preset_add", (uint32_t)op1_sampler_preset_add },
    { "_op1_snapshot_defer",   (uint32_t)op1_snapshot_defer },   /* snapshot save hook (kn_save.c) */
    { "_op1_snapshot_save",    (uint32_t)op1_snapshot_save },
    { "_op1_snapshot_name_exists", (uint32_t)op1_snapshot_name_exists },
    { "_op1_preset_source",    (uint32_t)op1_preset_source },    /* preset tools (kn_preset_tools.c) */
    { "_op1_preset_pick",      (uint32_t)op1_preset_pick },
    { "_op1_preset_overwrite", (uint32_t)op1_preset_overwrite },
    { "_op1_preset_rename",    (uint32_t)op1_preset_rename },
    { "_op1_preset_delete",    (uint32_t)op1_preset_delete },
    { "_op1_save_clock",       (uint32_t)op1_save_clock },
    { "_op1_save_clock_show",  (uint32_t)op1_save_clock_show },
    { "_op1_save_clock_word",  (uint32_t)op1_save_clock_word },
    { "_op1_mode_key_held",    (uint32_t)op1_mode_key_held },
    { "_kn_kbarea_shown",      (uint32_t)&kn_kbarea_shown },
    { "_kn_shift_combined",    (uint32_t)&kn_shift_combined },   /* Shift used with another key this hold (dispatcher.c; engplus) */
    { "_op1_key_held_ms",      (uint32_t)kn_key_held_ms },     /* hold-to-save of FX / LFO / sequencer presets (kn_fxpre.c) */
    { "_kn_feature_count",     (uint32_t)kn_feature_count },   /* the Keyboard area finds its tabs (plugins/kbarea) */
    { "_kn_feature_at",        (uint32_t)kn_feature_at },
    { "_op1_seq_note_on",     (uint32_t)op1_seq_note_on },    /* sequencer types (op1_feature_seq.h) */
    { "_op1_seq_note_off",    (uint32_t)op1_seq_note_off },
    { "_op1_seq_press_play",  (uint32_t)op1_seq_press_play },
    { "_op1_seq_playing",     (uint32_t)op1_seq_playing },
    { "_op1_seq_position",    (uint32_t)op1_seq_position },
    { "_op1_seq_tracks",      (uint32_t)op1_seq_tracks },      /* seq/plk.c: parameter-lock track restarts */
    { "_op1_seq_track_loop",  (uint32_t)op1_seq_track_loop },
    { "_sq_dot",              (uint32_t)sq_dot },
    { "_sq_join",             (uint32_t)sq_join },
    { "_sq_split",            (uint32_t)sq_split },
    { "_sq_store_load",       (uint32_t)sq_store_load },
    { "_sq_store_dirty",      (uint32_t)sq_store_dirty },
    { "_sq_store_result",     (uint32_t)sq_store_result },   /* a table's last save per row (seq_text.h, kn_sq_result.h) */
    { "_op1_storage",          (uint32_t)op1_storage },          /* storage walk (kn_storage.c) */
    { "_op1_storage_refresh",  (uint32_t)op1_storage_refresh },
    { "_kn_space",            (uint32_t)kn_space },          /* flash per tape, for the settings page (kn_space.h) */
    { "_op1_flash_open",          (uint32_t)op1_flash_open },   /* flash check (kn_flash.c) */
    { "_op1_flash_close",         (uint32_t)op1_flash_close },
    { "_op1_flash_shown",         (uint32_t)op1_flash_shown },
    { "_op1_flash_draw",          (uint32_t)op1_flash_draw },
    { "_op1_flash_push",          (uint32_t)op1_flash_push },
    { "_op1_flash_counts",        (uint32_t)op1_flash_counts },
    { "_op1_tape_write_now",   (uint32_t)op1_tape_write_now },   /* tape writeback, flush (kn_tape.c) */
    { "_op1_tape_read_old",    (uint32_t)op1_tape_read_old },
    { "_op1_tape_flush",       (uint32_t)op1_tape_flush },
    { "_op1_tape_read",        (uint32_t)op1_tape_read },        /* undo: range read and restore */
    { "_op1_tape_restore",     (uint32_t)op1_tape_restore },
    { "_op1_tape_restore_tracks", (uint32_t)op1_tape_restore_tracks },
    { "_op1_tape_markers_register", (uint32_t)op1_tape_markers_register },   /* markers (tape/markers.c) for other plugins */
    { "_op1_tape_markers_get", (uint32_t)op1_tape_markers_get },
    { "_op1_tape_markers_set", (uint32_t)op1_tape_markers_set },
    { "_op1_tape_clips_get",   (uint32_t)op1_tape_clips_get },   /* undo: clip rows (kn_clips.c) */
    { "_op1_tape_clips_set",   (uint32_t)op1_tape_clips_set },
    { "_op1_file_open",          (uint32_t)op1_file_open },   /* files under /yaffs2/user/ (kn_files.c) */
    { "_op1_file_read",          (uint32_t)op1_file_read },
    { "_op1_file_write",         (uint32_t)op1_file_write },
    { "_op1_file_seek",          (uint32_t)op1_file_seek },
    { "_op1_file_close",         (uint32_t)op1_file_close },
    { "_op1_file_unlink",        (uint32_t)op1_file_unlink },
    { "_op1_file_mkdir",         (uint32_t)op1_file_mkdir },
    { "_op1_tape_loop_get",      (uint32_t)op1_tape_loop_get },   /* tape services (kn_tapesvc.c) */
    { "_op1_tape_loop_set",      (uint32_t)op1_tape_loop_set },
    { "_op1_tape_track",         (uint32_t)op1_tape_track },
    { "_op1_tape_pos_get",       (uint32_t)op1_tape_pos_get },
    { "_op1_tape_pos_set",       (uint32_t)op1_tape_pos_set },
    { "_op1_tape_transport",     (uint32_t)op1_tape_transport },
    { "_op1_tape_stefan",        (uint32_t)op1_tape_stefan },
    { "_op1_clipboard_info",     (uint32_t)op1_clipboard_info },
    { "_op1_clipboard_read",     (uint32_t)op1_clipboard_read },
    { "_op1_clipboard_write",    (uint32_t)op1_clipboard_write },
    { "_op1_clipboard_slot",     (uint32_t)op1_clipboard_slot },
    { "_op1_tape_switch",        (uint32_t)op1_tape_switch },  /* four tapes (kn_tapes.c) */
    { "_op1_tape_current",       (uint32_t)op1_tape_current },
    { "_op1_tape_bpm10",         (uint32_t)op1_tape_bpm10 },
    { "_op1_tape_bpm10_set",     (uint32_t)op1_tape_bpm10_set },
    { "_op1_disk_register",      (uint32_t)op1_disk_register },   /* plugin folders in disk mode (op1_disk.h) */
    { "_op1_usb_audio_open",     (uint32_t)op1_usb_audio_open },     /* 8-channel USB audio (op1_usb_audio.h) */
    { "_op1_usb_audio_mode",     (uint32_t)op1_usb_audio_mode },
    { "_op1_usb_audio_state",    (uint32_t)op1_usb_audio_state },
    { "_op1_usb_audio_errors",   (uint32_t)op1_usb_audio_errors },
    { "_op1_usb_audio_close",    (uint32_t)op1_usb_audio_close },
    { "_op1_flash_free",         (uint32_t)op1_flash_free },
    { "_op1_tape_sparse",        (uint32_t)op1_tape_sparse },
    { "_op1_note_source",     (uint32_t)op1_note_source },    /* MIDI and synth services (op1_feature_midi.h) */
    { "_op1_param_set",       (uint32_t)op1_param_set },
    { "_op1_midi_take_cc",    (uint32_t)op1_midi_take_cc },
    { "_op1_stock_seq_key",   (uint32_t)op1_stock_seq_key },
    { "_op1_tape_view_open",  (uint32_t)op1_tape_view_open },
    { "_op1_tape_view_close", (uint32_t)op1_tape_view_close },
    { "_op1_tape_view_enable", (uint32_t)op1_tape_view_enable },
    { "_op1_midi_rx_post",    (uint32_t)op1_midi_rx_post },   /* line clock (kn_midi.c, kn_input.c) */
    { "_op1_midi_usb_clocks", (uint32_t)op1_midi_usb_clocks },
    { "_op1_input_observe",   (uint32_t)op1_input_observe },
    { "_op1_input_observe_at", (uint32_t)op1_input_observe_at }, /* the observer chain (kn_input_obs.h) */
    { "_op1_input_unobserve", (uint32_t)op1_input_unobserve },
    { "_op1_bus_insert",      (uint32_t)op1_bus_insert },     /* the bus insert (op1_bus.h, kennel/kn_bus.c): channel strip */
    { "_op1_bus_insert_on",   (uint32_t)op1_bus_insert_on },
    { "_op1_bus_post",        (uint32_t)op1_bus_post },       /* the insert before or after the FX */
    { "_op1_bus_gate",        (uint32_t)op1_bus_gate },       /* the insert's idle gate */
    { "_op1_page1_set",       (uint32_t)op1_page1_set },      /* page-1 FX words as an LFO set them (quad / pond) */
    { "_op1_page1_live",      (uint32_t)op1_page1_live },
    { "_op1_bus_mod_set",     (uint32_t)op1_bus_mod_set },    /* strip modulation from the quad / pond LFO */
    { "_op1_tape_insert",     (uint32_t)op1_tape_insert },    /* the tape-track insert (op1_bus.h, screens/usbtrack.c): tape strips */
    { "_op1_tape_insert_on",  (uint32_t)op1_tape_insert_on },
    { "_op1_tape_words",      (uint32_t)op1_tape_words },
    { "_op1_tape_changed",    (uint32_t)op1_tape_changed },
    { "_op1_switch",          (uint32_t)op1_switch },
    { "_op1_switch_on",       (uint32_t)op1_switch_on },
    { "_kn_switch_count",     (uint32_t)kn_switch_count },    /* the settings page's switch rows (screens/settings.c) */
    { "_kn_switch_label",     (uint32_t)kn_switch_label },
    { "_kn_switch_get",       (uint32_t)kn_switch_get },
    { "_kn_switch_set",       (uint32_t)kn_switch_set },
    { "_sf_text",             (uint32_t)sf_text },            /* the core's stroke-font text (kn_text.c, stroke_font.h SF_SHARED) */
    { "_kn_setting_core",     (uint32_t)kn_setting_core },    /* the settings page's rows (screens/settings.c, kn_setpage.h) */
    { "_kn_sp_pages",         (uint32_t)kn_sp_pages },
    { "_kn_sp_title",         (uint32_t)kn_sp_title },
    { "_kn_sp_row",           (uint32_t)kn_sp_row },
    { "_kn_sp_turn",          (uint32_t)kn_sp_turn },
    { "_kn_sp_push",          (uint32_t)kn_sp_push },
    { "_kn_sl_count",         (uint32_t)kn_sl_count },        /* the OPUS PLUGINS list (screens/settings.c) */
    { "_kn_sl_row",           (uint32_t)kn_sl_row },
    { "_kn_sl_turn",          (uint32_t)kn_sl_turn },
    { "_kn_sl_reset",         (uint32_t)kn_sl_reset },
    { "_kn_demo_draw",        (uint32_t)kn_demo_draw },       /* the settings page's DEMO page (screens/soon.c) */
    { "_kn_demo_turn",        (uint32_t)kn_demo_turn },
    { "_kn_demo_push",        (uint32_t)kn_demo_push },
    { "_kn_st_count",         (uint32_t)kn_st_count },        /* settings v3's topics (kennel/kn_setpage.c) */
    { "_kn_st_title",         (uint32_t)kn_st_title },
    { "_kn_st_rows",          (uint32_t)kn_st_rows },
    { "_kn_st_row",           (uint32_t)kn_st_row },
    { "_kn_st_turn",          (uint32_t)kn_st_turn },
    { "_kn_st_push",          (uint32_t)kn_st_push },
    { "_kn_st_hint",          (uint32_t)kn_st_hint },
    { "_kn_demo_rows",        (uint32_t)kn_demo_rows },       /* SCREENSAVER's rows (screens/soon.c) */
    { "_kn_demo_row",         (uint32_t)kn_demo_row },
    { "_kn_demo_rowturn",     (uint32_t)kn_demo_rowturn },
    { "_kn_demo_rowpush",     (uint32_t)kn_demo_rowpush },
    { "_kn_demo_textview",    (uint32_t)kn_demo_textview },
    { "_op1_sampler_now",        (uint32_t)op1_sampler_now },   /* sampler tools (kn_sampler.c) */
    { "_op1_sampler_marker",     (uint32_t)op1_sampler_marker },
    { "_op1_sampler_set_marker", (uint32_t)op1_sampler_set_marker },
    { "_op1_sampler_commit",     (uint32_t)op1_sampler_commit },
    { "_op1_sampler_base_freq",  (uint32_t)op1_sampler_base_freq },
    { "_op1_sampler_set_base_freq", (uint32_t)op1_sampler_set_base_freq },
    { "_op1_sampler_job",        (uint32_t)op1_sampler_job },
    { "_op1_sampler_job_running", (uint32_t)op1_sampler_job_running },    { "_op1_clock_tm",           (uint32_t)op1_clock_tm },        /* the OP-1's clock (op1_plugin.h, kennel/kn_core.c) */
    { "_op1_link_publish",       (uint32_t)op1_link_publish },    /* plugin links (op1_link.h, kennel/kn_link.c) */
    { "_op1_link_get",           (uint32_t)op1_link_get },
    { "_op1_seq_active",         (uint32_t)op1_seq_active },      /* the mode's kennel sequencer (op1_feature_seq.h, kennel/kn_seq.c) */
    { "_op1_drum_bus_hook",      (uint32_t)op1_drum_bus_hook },   /* the drum-bus block (op1_bus.h, kennel/kn_drum_bus.h) */
    { "_op1_fx_key",             (uint32_t)op1_fx_key },          /* an FX's own encoder pushes (op1_plugin.h, kennel/kn_fxshift.h) */
    { "_op1_fx_shift_turned",    (uint32_t)op1_fx_shift_turned }, /* an FX's callback after a Shift-page field turn (kn_fxshift.h) */
    { "_op1_fx_push_pages",      (uint32_t)op1_fx_push_pages },   /* a plain push walks an FX's Shift pages as a pinned page (kn_fxshift.h) */
    { "_op1_fx_shift_fine",      (uint32_t)op1_fx_shift_fine },   /* Shift + turn is a fine adjust (kn_fxshift.h) */
    { "_op1_fx_shift_macro",     (uint32_t)op1_fx_shift_macro },  /* a Shift page knob turns as a page-1 knob (kn_fxshift.h) */
    { "_op1_input_after",        (uint32_t)op1_input_after },     /* after-key callbacks (op1_feature.h, kennel/kn_input_after.h) */
    { "_op1_lfo_rec",            (uint32_t)op1_lfo_rec },         /* one record per LFO type (op1_feature_lforec.h, kn_lfo_rec.c) */
    { "_op1_lfo_rec_store",      (uint32_t)op1_lfo_rec_store },
    { "_op1_lfo_reset",          (uint32_t)op1_lfo_reset },       /* an LFO type's reset / push callbacks (op1_feature_lfo.h, kn_lfo.c) */
    { "_op1_lfo_push",           (uint32_t)op1_lfo_push },
    { "_op1_fx_block_end",       (uint32_t)op1_fx_block_end },    /* an FX's per-block call, rendered or not (kn_fx_block_end.h) */
    { "_op1_fx_shift_map",       (uint32_t)op1_fx_shift_map },    /* Shift + turn steps storing the FX's own values (kn_fxshift.h) */
    { "_op1_drum_select_key",    (uint32_t)op1_drum_select_key }, /* R246's selected drum pad (op1_plugin.h, kennel/kn_drum_key.h) */
    /* cf3 (cf3/cf3.c, clean-room: the bridged pages, the screens and .knl plugins draw with it; GUI thread only) */
    { "_f3_begin", (uint32_t)f3_begin },
    { "_f3_end", (uint32_t)f3_end },
    { "_f3_rotation", (uint32_t)f3_rotation },
    { "_f3_mul", (uint32_t)f3_mul },
    { "_f3_apply", (uint32_t)f3_apply },
    { "_f3_sphere", (uint32_t)f3_sphere },
    { "_f3_sphere_fill", (uint32_t)f3_sphere_fill },
    { "_f3_line", (uint32_t)f3_line },
    { "_f3_circle", (uint32_t)f3_circle },
    { "_f3_ring_ticks", (uint32_t)f3_ring_ticks },
    { "_f3_glyph", (uint32_t)f3_glyph },
    { "_f3_project", (uint32_t)f3_project },
    { "_f3_drawn", (uint32_t)f3_drawn },
    { "_f3_ink", (uint32_t)f3_ink },
    { "_f3_to_view", (uint32_t)f3_to_view },
    { "_f3_to_page", (uint32_t)f3_to_page },
    { "_f3_fill", (uint32_t)f3_fill },
    { "_f3_seg", (uint32_t)f3_seg },
    { "_f3_dot", (uint32_t)f3_dot },
    { "_f3_text", (uint32_t)f3_text },
    { "_f3_text_width", (uint32_t)f3_text_width },
    { "_f3_lines", (uint32_t)f3_lines },
    { "_f3_rect", (uint32_t)f3_rect },
    { "_f3_wave", (uint32_t)f3_wave },
    { "_f3_band", (uint32_t)f3_band },
    { "_f3_ellipse", (uint32_t)f3_ellipse },
    { "_f3_fill_alpha", (uint32_t)f3_fill_alpha },
    { "_f3_seg_width", (uint32_t)f3_seg_width },
    { "_f3_traces", (uint32_t)f3_traces },
    { "_f3_traces_spans", (uint32_t)f3_traces_spans },
    { "_f3_page_pixels", (uint32_t)&f3_page_pixels },
    { "_kn_pick_idx",         (uint32_t)&kn_pick_idx },       /* ENCODER STEP for the settings page (kn_uisteps.h) */
    { "_pick_save",           (uint32_t)pick_save },
    { "_usb_oplab",           (uint32_t)&usb_oplab },         /* USB AUDIO = OP-LAB for the settings page (R242 MIDI-only USB layout) */
    { "_oplab_save",          (uint32_t)oplab_save },
    { "_op1_stock_seq_key_vel", (uint32_t)op1_stock_seq_key_vel },   /* op1_feature_midi.h: a key with a velocity (endless records it) */
    { "_op1_tune_inc", (uint32_t)op1_tune_inc },                 /* TUNER (kennel/kn_tune.c, 2026-11-17) */
    { "_op1_tune_key", (uint32_t)op1_tune_key },
    { "_kn_tune_event", (uint32_t)kn_tune_event },               /* plugins/tuner's feature struct, built as a file too */
    { "_kn_tune_view", (uint32_t)kn_tune_view },                 /* plugins/tuner's page (tuner_page.c), as a file too */
    { "_kn_tune_ctl", (uint32_t)kn_tune_ctl },
    { "_kn_tune_name", (uint32_t)kn_tune_name },
    { "_kn_tune_degree", (uint32_t)kn_tune_degree },
    { "_kn_tune_degree_keys", (uint32_t)kn_tune_degree_keys },   /* KEYS = WHITE: the page's key -> degree (2026-12-07) */
    { "_kn_tune_degree_kr", (uint32_t)kn_tune_degree_kr },       /* and the keyboard root (2026-12-20) */
    { "_kn_tune_keys", (uint32_t)kn_tune_keys },                 /* the feature's note stage drops black keys on WHITE */
    { "_kn_tune_key_sync", (uint32_t)kn_tune_key_sync },
    { "_kn_mpe_event", (uint32_t)kn_mpe_event },                 /* TUNER's MPE out (kn_mpe.c): the feature file's events */
    { "_kn_tune_file_count", (uint32_t)kn_tune_file_count },     /* TUNER's .scl files: the page's scale list */
    { "_op1_takeover_register", (uint32_t)op1_takeover_register }, /* screen takeover, idle time (kn_takeover.c, 2026-11-20) */
    { "_op1_takeover_show", (uint32_t)op1_takeover_show },
    { "_op1_takeover_active", (uint32_t)op1_takeover_active },
    { "_op1_takeover_rate", (uint32_t)op1_takeover_rate },
    { "_op1_idle_ms", (uint32_t)op1_idle_ms },
    { "_op1_listen", (uint32_t)op1_listen },                     /* the master listener (kn_listen.c) */
    { "_op1_listen_read", (uint32_t)op1_listen_read },
    { "_op1_listen_wave", (uint32_t)op1_listen_wave },
    { "_f3_light_begin", (uint32_t)f3_light_begin },            /* cf3's light (cf3/cf3_light.c) */
    { "_f3_light_clip", (uint32_t)f3_light_clip },
    { "_f3_light_unclip", (uint32_t)f3_light_unclip },
    { "_f3_glow", (uint32_t)f3_glow },
    { "_f3_glow_line", (uint32_t)f3_glow_line },
    { "_f3_light_poly", (uint32_t)f3_light_poly },
    { "_op1_stock_post_set",  (uint32_t)op1_stock_post_set },   /* after each stock engine voice render (kn_stockpost.c, plugin API 2) */
    { "_op1_out_post_set",    (uint32_t)op1_out_post_set },     /* the whole output after the master FX (kn_bus.c, PERFORM) */
    { "_op1_out_post_set2",   (uint32_t)op1_out_post_set2 },    /* the same, a second owner (TAPEEDIT replaces the output) */
    { "_op1_setting_set_later", (uint32_t)op1_setting_set_later },   /* deferred setting save (kn_setpage.c, plugin API 2) */
    { "_kn_out_mono",         (uint32_t)&kn_out_mono },       /* OUTPUT for the settings page (screens/usbtrack.c folds the jack) */
    { "_mono_save",           (uint32_t)mono_save },
    { "_kn_edit_fade",        (uint32_t)&kn_edit_fade },      /* EDIT FADE for the settings page (kennel/kn_tapefade.c) */
    { "_editfade_save",       (uint32_t)editfade_save },
    { "_kn_stlink",           (uint32_t)&kn_stlink },         /* STEREO LINK for the settings page (screens/stereolink.c) */
    { "_stlink_save",         (uint32_t)stlink_save },
    { "_kn_col_get",          (uint32_t)kn_col_get },         /* COLOURS for the settings page (kennel/kn_colours.c) */
    { "_kn_col_set",          (uint32_t)kn_col_set },
    { "_kn_col_cust",         (uint32_t)&kn_col_cust },       /* CUSTOM's colours and their editor (screens/settings.c) */
    { "_kn_col_cust_set",     (uint32_t)kn_col_cust_set },
    { "_kn_bright_get",       (uint32_t)kn_bright_get },      /* BRIGHTNESS for the settings page (kennel/kn_colours.c) */
    { "_kn_bright_set",       (uint32_t)kn_bright_set },
    { "_op1_seq_mods", (uint32_t)op1_seq_mods },                 /* LFO targets on sequencer parameters (kn_seq.c, 2026-11-24) */
    { "_op1_seq_mod", (uint32_t)op1_seq_mod },
    { "_op1_seq_mod_label", (uint32_t)op1_seq_mod_label },
    { "_op1_seq_mod_set", (uint32_t)op1_seq_mod_set },
    { "_f3_layer_capture_begin", (uint32_t)f3_layer_capture_begin },   /* cf3's layers, sprites, trails (cf3/cf3_layer.c) */
    { "_f3_layer_capture_end", (uint32_t)f3_layer_capture_end },
    { "_f3_layer_restore", (uint32_t)f3_layer_restore },
    { "_f3_layer_restore_rect", (uint32_t)f3_layer_restore_rect },
    { "_f3_layer_index", (uint32_t)f3_layer_index },
    { "_f3_layer_restore_black", (uint32_t)f3_layer_restore_black },
    { "_f3_blit", (uint32_t)f3_blit },
    { "_f3_blit_mask", (uint32_t)f3_blit_mask },
    { "_f3_fade", (uint32_t)f3_fade },
    { "_f3_fade_rect", (uint32_t)f3_fade_rect },
    { "_f3_arc", (uint32_t)f3_arc },                            /* cf3's 2D shapes (cf3/cf3_shapes.c) */
    { "_f3_disc", (uint32_t)f3_disc },
    { "_f3_ring", (uint32_t)f3_ring },
    { "_f3_sector", (uint32_t)f3_sector },
    { "_f3_grad_rect", (uint32_t)f3_grad_rect },
    { "_f3_grad_disc", (uint32_t)f3_grad_disc },
    { "_f3_bezier", (uint32_t)f3_bezier },
    { "_f3_bezier_fill", (uint32_t)f3_bezier_fill },
    { "_f3_glow_lines", (uint32_t)f3_glow_lines },              /* cf3's batches (2026-11-21) */
    { "_f3_glow_lines_each", (uint32_t)f3_glow_lines_each },
    { "_f3_light_quads", (uint32_t)f3_light_quads },
    { "_f3_light_quads_each", (uint32_t)f3_light_quads_each },
    { "_f3_fog", (uint32_t)f3_fog },                            /* cf3's fog and faces (2026-11-21) */
    { "_f3_light_dir", (uint32_t)f3_light_dir },
    { "_f3_face", (uint32_t)f3_face },
    { "_f3_mesh", (uint32_t)f3_mesh },
    { "_op1_tape_notes_tag",   (uint32_t)op1_tape_notes_tag },   /* tape MIDI for undo (kennel/kn_tapemidi.c) */
    { "_op1_tape_notes_history", (uint32_t)op1_tape_notes_history },
    { "_op1_tape_notes_stale", (uint32_t)op1_tape_notes_stale },
    { "_op1_note_take",       (uint32_t)op1_note_take },     /* note taker (op1_feature_midi.h, kennel/kn_tape.c) */
    { "_op1_note_replay_down", (uint32_t)op1_note_replay_down },
    { "_op1_note_replay_up",  (uint32_t)op1_note_replay_up },
    { "_kn_fxp_register",     (uint32_t)kn_fxp_register },   /* FX presets as a file (plugins/fxpresets, kennel/kn_fxpre.c) */
    { "_kn_tapeview_holds_seq", (uint32_t)kn_tapeview_holds_seq },   /* its hold-to-save: SEQ held back by the tape view (kn_midi.c) */
    { "_kn_seq_hold_ate",     (uint32_t)&kn_seq_hold_ate },  /* its hold-to-save: the view's SEQ release sends nothing (kn_midi.c) */
    { "_kn_pt_query",         (uint32_t)kn_pt_query },       /* op1.db under db2's lock (kennel/kn_preset_tools.c) */
    { "_kn_kq_push",          (uint32_t)kn_kq_push },        /* the KeyHandler queue (kennel/kn_midi.c) */
    { "_kn_mx_fx_plugin",     (uint32_t)kn_mx_fx_plugin },   /* a plugin FX by order, loaded (dispatcher.c) */
    { "_op1_fx_order_names",  (uint32_t)op1_fx_order_names },
    { "_op1_fx_count",        (uint32_t)&op1_fx_count },
    { "_kn_scene_register",   (uint32_t)kn_scene_register }, /* scenes as a file (plugins/scenes, kennel/kn_scenes.c) */
    { "_kn_scene_arm",        (uint32_t)kn_scene_arm },
    { "_kn_scene_rows",       (uint32_t)kn_scene_rows },
    { "_kn_sp_scene_get",     (uint32_t)kn_sp_scene_get },   /* the stock patterns' codecs (kennel/kn_seqpre.c) */
    { "_kn_sp_scene_put",     (uint32_t)kn_sp_scene_put },
    { "_kn_seq_store_at",     (uint32_t)kn_seq_store_at },   /* kennel sequencer tables loaded this boot */
    { "_synth_load_parse",    (uint32_t)synth_load_parse },  /* patch checks before a recall */
    { "_dp_load_parse",       (uint32_t)dp_load_parse },
    { "_kn_lfo_owner",        (uint32_t)kn_lfo_owner },      /* LFO presets: the feature type of 8 words (kennel/kn_lfo.c) */
    { "_kn_lfo_types",        (uint32_t)kn_lfo_types },
    { "_kn_lfo_n",            (uint32_t)&kn_lfo_n },
    { "_kn_sp_live_type",     (uint32_t)kn_sp_live_type },   /* sequencer presets (kennel/kn_seqpre.c) */
    { "_kn_sp_encode",        (uint32_t)kn_sp_encode },
    { "_kn_sp_stage",         (uint32_t)kn_sp_stage },
    { "_kn_img_dev",          (uint32_t)&kn_img_dev },     /* disk mode presets (kennel/kn_tapes.c, kn_fat.c) */
    { "_kn_log_line",         (uint32_t)kn_log_line },
    { "_kn_fat_mount",        (uint32_t)kn_fat_mount },
    { "_kn_fat_flush",        (uint32_t)kn_fat_flush },
    { "_kn_fat_stat",         (uint32_t)kn_fat_stat },
    { "_kn_fat_mkdir",        (uint32_t)kn_fat_mkdir },
    { "_kn_fat_create",       (uint32_t)kn_fat_create },
    { "_kn_fat_open",         (uint32_t)kn_fat_open },
    { "_kn_fat_write",        (uint32_t)kn_fat_write },
    { "_kn_fat_read",         (uint32_t)kn_fat_read },
    { "_kn_fat_close",        (uint32_t)kn_fat_close },
    { "_kn_fat_delete",       (uint32_t)kn_fat_delete },
    { "_kn_fat_opendir",      (uint32_t)kn_fat_opendir },
    { "_kn_fat_readdir",      (uint32_t)kn_fat_readdir },
    { "_op1_file_list",       (uint32_t)op1_file_list },     /* a folder's names, /yaffs2/user and /yaffs2/mod (kennel/kn_files.c) */
    { "_op1_fx_main_field",   (uint32_t)op1_fx_main_field }, /* an FX's MAIN page knob turns a packed field, push alternative (kn_fxshift.h) */
};
const int kn_export_count = sizeof kn_exports / sizeof kn_exports[0];
