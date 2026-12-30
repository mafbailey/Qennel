/* Presets for FX, LFOs and sequencers (kennel/kn_fxpre.c, arch/fx-presets.md): named settings per type, kept in op1.db
 * (fx_user, lfo_user, seq_user) and shown in the green column of the FX, LFO and sequencer lists (screens/fxgroups.c).
 * One library per FX / LFO type, shared by the synth, drum and master positions; sequencer presets per page (synth,
 * drum). kn_fxpre.c is the feature file plugins/fxpresets (fxpresets.knl), not core code: the core keeps the list
 * hooks (screens/fxgroups.c), the key and SysEx routes, and reaches the store only through kn_fxp_ops, which the
 * feature registers at OP1_EV_REGISTER. kn_fxp_ops 0 (the file missing or off): no green column, preset files over
 * SysEx refused (no HELLO bit) or left in /yaffs2/presets/<kind>/ for a later boot.
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE). */
#ifndef KN_FXPRE_H
#define KN_FXPRE_H
#include <stdint.h>
#include "kn_fat.h"                                           /* kn_fat_dev_t (disk mode) */

/* store kinds (the lists, the SysEx folders presets/fx, lfo, seq-synth, seq-drum; PRESET_LIST what 4 + kind) */
#define KN_PK_FX        0
#define KN_PK_LFO       1
#define KN_PK_SEQS      2               /* sequencer presets of the synth page */
#define KN_PK_SEQD      3               /* of the drum page (the same table, seq_user side 1; one cap for both) */
#define KN_PK_N         4

#define KN_FXP_MAX      512             /* presets in all, per FX / LFO / sequencer (owner 2026-12-11) */
#define KN_FXP_PER_TYPE 64              /* presets per type */
#define KN_FXP_NAME     32              /* name: 1..32 of a-z 0-9 space _ - (the preset lane's rule) */
#define KN_FXP_TYPE     24              /* type name (the lane's folder: DU_PRESET_FOLDER) */
#define KN_FXP_KIND     2               /* op1_preset_ref.kind of a store kind k: KN_FXP_KIND + k (0 synth, 1 drum) */
#define KN_FXP_KID_ID   0x10000         /* a green row's id: this + the table row id (never a list row's id) */
#define KN_PK_REC       64              /* an LFO record's values (op1_feature_lforec.h OP1_LFO_REC_N) */
#define KN_PK_PAT       6144            /* a sequencer pattern's text (kennel/kn_seqpre.c rows) */

/* ---- pure (host tests: harness/fxpre_test.c) ---- */
int kn_fxp_name_ok(const char *s, int max);    /* 1..max of a-z 0-9 space _ -, no space at either end */
/* the FX load rule: p (8 stored words) into w (the position's 8 live words). rg: the type's range rows, 8 x {min, max,
 * step} (0x01DE5C50 + type * 0x30; a plugin FX: the filter's, type 5, which R246 checks its words against).
 * Stock FX: words 0..3, each clamped to its row. Plugin FX: 0..3 and 5..7 (5..7: bit 15 dropped, then clamped; an
 * empty row: 0..32767, as dispatcher.c fx_sanitize). Word 4 (the plugin's selector) is never written. */
void kn_fxp_words(int plugin, const int16_t *rg, const int16_t *p, int16_t *w);
/* the LFO load rule: a stock type (rg: its range rows, 0x01DE5740 + type * 0x30) gets all 8 words clamped (an empty
 * row keeps the live word); a kennel feature type (feature 1) its 8 words as saved (they are packed fields and a
 * marker: never clamped; the caller checks the type's match() first). */
void kn_lfp_words(int feature, const int16_t *rg, const int16_t *p, int16_t *w);
int kn_lfp_rec_marker(int marker);              /* 1: this feature LFO keeps its settings in a record (words 0..1 = id) */
int kn_hold_target(int code, int pre, int mode, int screen);          /* hold-to-save: the kind a held T3 / T4 / SEQ saves, -1 none */
/* hold-to-save's key (3.4 beta 16): a press that can arm a hold is taken (take 1), or only followed (take 2: the SEQ +
 * TAPE view holds SEQ back itself); its release sends the tap (replay(code): press and release) unless the save clock
 * showed during the hold (clocked), and the replayed tap passes untouched. ate: the code of the last release whose
 * clock showed (for the SEQ + TAPE view's SEQ, kn_midi.c). KeyHandler; clocked is set from the main loop. 1 = taken */
typedef struct { volatile uint8_t code, taken, clocked, pass, ate; } kn_hk_t;
enum { KN_HOLD_NONE, KN_HOLD_CLOCK, KN_HOLD_SAVE, KN_HOLD_NAME };
int kn_hold_step(int ms, int done, int saved_ms);
int kn_hk_key(kn_hk_t *s, int code, int pressed, int take, int (*replay)(int code));
int kn_pk_next_name(int k, const char *type, char *out);            /* "<type> <n>", n = highest in use + 1 (out >= 32): 0 ok, -1 */
int kn_pk_auto_name(int k, const char *type, const char *initial, char *out);   /* NAME ON SAVE = AUTO: initial (or _1, _2 .. if taken), else next_name: 0 ok, -1 */
int kn_fxp_words_text(const int16_t *w, char *out);                 /* "a,b,..,h" (out >= 64), its length */
int kn_fxp_words_parse(const char *t, int16_t *w);                  /* 0 ok: exactly 8 ints in -32768..32767 */
/* an LFO row's value: "8 ints" or "8 ints;64 ints" (a record type's record). 0 ok, *nrec 0 or KN_PK_REC */
int kn_lfp_val_parse(const char *t, int16_t *w, int16_t *rec, int *nrec);
/* a sequencer pattern (kn_seqpre.c row text) for type "endless" (E1;) or "finger" (F1;): 1 plausible (prefix, charset,
 * length); the full decode happens at load, where a broken row is refused with a toast */
int kn_sp_pat_ok(const char *type, const char *p, int n);
/* an import file of kind k: {"kind":"fx|lfo|seq-synth|seq-drum","type":"<type>","name":"...", then "words":[8 ints]
 * (fx, lfo; lfo may add "rec":[64 ints]) or "pattern":"<row text>" (seq)} (n bytes). 0 ok, type, w (and rec, *nrec;
 * *pat / *npat pointing into t) filled; 1 not JSON / no such key, 2 kind wrong, 3 type too long / bad, 4 words / rec
 * not ints in range, 5 pattern bad */
int kn_pk_json(int k, const char *t, int n, char *type, int16_t *w, int16_t *rec, int *nrec, const char **pat, int *npat);
int kn_fxp_json(const char *t, int n, char *type, int16_t *w);     /* kind fx */

/* ---- the table cache (main loop writes it; KeyHandler reads): one kind at a time, sorted by type, then name. Asked
 * for another kind, the accessors answer none (find_type records the kind: the main loop loads it, bumps kn_fxp_gen) */
#define KN_FXP_SHORT    15              /* the list's inline strings (the cache keeps 13: what the screen shows) */
#define KN_FXP_TYPES    64              /* types with presets, per kind */
extern volatile uint32_t kn_fxp_gen;            /* + 1 after every change of the cache (the list rebuilds) */
int kn_pk_cached(void);                         /* the kind in the cache, -1 none */
int kn_pk_n(int k);
int32_t kn_pk_id(int k, int i);                 /* -1 out of range */
const char *kn_pk_name(int k, int i);           /* cut to 13 */
const char *kn_pk_type(int k, int i);
int kn_pk_find_type(int k, const char *type, int len, int *first);   /* rows of a type: count, *first its first index */
int kn_pk_find_id(int k, int32_t id);           /* index, -1 */
/* main loop: */
int32_t kn_pk_lookup(int k, const char *type, const char *name);     /* the row id (full name, SQL), -1 none, -2 error */
int kn_pk_load(int k);                          /* the cache = kind k from op1.db (table made if missing): 0 ok */
int kn_pk_add(int k, const char *type, const char *name, const char *val, int replace);   /* val: the row's text; 0 ok */
int kn_pk_rename(int k, int32_t id, const char *to);
int kn_pk_delete(int k, int32_t id);
int kn_pk_remove(int k, const char *type, const char *name);   /* 0 removed, KN_FXP_E_ABSENT none */
int kn_pk_val(int k, int32_t id, char *out, int max);          /* a row's stored text (main loop): its length, -1 none */
const char *kn_fxp_reason(int r);               /* toast text */
/* an import (SysEx, kennel/kn_presets.c): json n bytes, or json 0 = remove folder/name. Returns KN_FXP_I_* */
int kn_pk_import(int k, const char *folder, const char *name, const char *json, int n);
int kn_pk_type_here(int k, const char *type);   /* the type is on this OP-1 (the OP-1 side; host: the test's) */
enum { KN_FXP_I_ADDED, KN_FXP_I_REPLACED, KN_FXP_I_REMOVED, KN_FXP_I_ABSENT, KN_FXP_I_NOT_DELETED, KN_FXP_I_BAD_TEXT,
       KN_FXP_I_TYPE, KN_FXP_I_FULL, KN_FXP_I_NAME, KN_FXP_I_WRITE };

/* the FX names (kind fx), as phase 1 had them (host tests) */
#define kn_fxp_n()                kn_pk_n(KN_PK_FX)
#define kn_fxp_id(i)              kn_pk_id(KN_PK_FX, i)
#define kn_fxp_name(i)            kn_pk_name(KN_PK_FX, i)
#define kn_fxp_type(i)            kn_pk_type(KN_PK_FX, i)
#define kn_fxp_find_type(t, l, f) kn_pk_find_type(KN_PK_FX, t, l, f)
#define kn_fxp_find_id(id)        kn_pk_find_id(KN_PK_FX, id)
#define kn_fxp_lookup(t, n)       kn_pk_lookup(KN_PK_FX, t, n)
#define kn_fxp_load()             kn_pk_load(KN_PK_FX)
#define kn_fxp_rename(id, to)     kn_pk_rename(KN_PK_FX, id, to)
#define kn_fxp_delete(id)         kn_pk_delete(KN_PK_FX, id)
#define kn_fxp_remove(t, n)       kn_pk_remove(KN_PK_FX, t, n)
#define kn_fxp_import(f, n, j, l) kn_pk_import(KN_PK_FX, f, n, j, l)
int kn_fxp_add(const char *type, const char *name, const int16_t *w, int replace);

/* the OP-1 side (pos: 0 synth, 1 drum, 2 master FX; LFO 0 / 1; sequencers: the page's side, from the kind) */
int kn_fxp_apply(int k, int pos, int32_t id, const char *row_type, int row_len);   /* load (KeyHandler): 0 loaded */
int kn_fxp_save(int k, int pos, const char *row_type, int row_len);   /* save the live settings as a new preset; 1 */
int kn_fxp_page_key(int code, int pressed);     /* Shift + green push on an FX / LFO / sequencer page: 1 taken */
int kn_fxp_req(int k, int op, int32_t id, const char *to);     /* 1 rename, 2 delete: queued for the main loop, 0 ok */
void kn_fxp_service(void);                      /* main loop */
void kn_fxp_unposted(void);                     /* the list's rebuild event must be sent again */
void kn_fxp_staged(void);                       /* KeyHandler, the refresh event: a staged LFO record load */
void kn_fxp_changed(int k);                     /* the core changed a table behind the cache (the sequencer staging, kn_seqpre.c) */

/* ---- the core's side: the feature's entry points (plugins/fxpresets registers kn_fxp_impl) ---- */
typedef struct {
    int (*find_type)(int k, const char *type, int len, int *first);
    int32_t (*id)(int k, int i);
    const char *(*name)(int k, int i);
    const char *(*type)(int k, int i);
    int (*find_id)(int k, int32_t id);
    int (*apply)(int k, int pos, int32_t id, const char *row_type, int row_len);   /* KeyHandler */
    int (*save)(int k, int pos, const char *row_type, int row_len);                /* KeyHandler */
    int (*page_key)(int code, int pressed);                                        /* KeyHandler */
    int (*req)(int k, int op, int32_t id, const char *to);
    void (*unposted)(void);
    int (*import)(int k, const char *folder, const char *name, const char *json, int n);   /* main loop / boot */
    void (*staged)(void);                                                          /* KeyHandler */
    void (*changed)(int k);                                                        /* main loop */
    int (*disk)(int in, const kn_fat_dev_t *dev);   /* disk mode (kn_pkdisk.c): 0 out (KeyHandler, entry), 1 in (boot) */
    int (*hold_key)(int code, int pressed);         /* T3 / T4 / SEQ held to save: 1 taken (KeyHandler, dispatcher.c); code -1: a turn */
} kn_fxp_ops_t;
extern const kn_fat_dev_t kn_img_dev;           /* kennel/kn_tapes.c: the bound disk image (disk mode presets) */
extern const kn_fxp_ops_t *kn_fxp_ops;          /* kennel/kn_presets.c: 0 until the feature registers */
int kn_fxp_register(const kn_fxp_ops_t *ops);   /* the feature's OP1_EV_REGISTER: 0 ok, -1 taken */
extern const kn_fxp_ops_t kn_fxp_impl;          /* kn_fxpre.c (host: the store's entries only) */
enum { KN_FXP_OK, KN_FXP_E_NAME, KN_FXP_E_TAKEN, KN_FXP_E_TYPE_FULL, KN_FXP_E_FULL, KN_FXP_E_DB, KN_FXP_E_ABSENT,
       KN_FXP_E_TYPE, KN_FXP_E_FACTORY };
#define KN_PK_FAC_ID    0x40000000      /* a factory preset's id: this + its kn_fac[] index (op1.db's ids stay far below) */

/* the core's sequencer presets (kennel/kn_seqpre.c), exported to the feature; main loop */
int kn_sp_live_type(int side);                  /* the page's stock type: 1 endless, 3 finger, else -1 (no codec) */
int kn_sp_encode(int side, char *out, int n);   /* the live pattern as row text: its length, 0 not ready / no codec */
int kn_sp_stage(int side, const char *t, int n);   /* decode and load (at the next bar while playing): 0 staged */
#endif
