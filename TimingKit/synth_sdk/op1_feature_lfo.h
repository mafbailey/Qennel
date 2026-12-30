/*
 * kennel feature API, hook point "LFO types" (docs/feature-hooks.md): an extra LFO type that runs inside one of
 * R246's stock LFO classes. The feature's op1_feature_t.lfo points at one op1_lfo_type.
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
 *
 * How it runs: the type has an `lfo_types` row (name + 8 default words, added by the build) and runs in a stock
 * class (v1: only the MIDI LFO, class 4). Its 8 parameter words are saved with the sound under the stock class, so
 * the words themselves must say whose they are: word 7's high byte is the type's `marker` (0x80..0xFF, never a
 * stock MIDI LFO word; quad's own family, `(b & 0xB2) == 0xA0`, is reserved: ql_dsp.h keeps the four mutes there). The core owns every R246 site (name compares, read_lfo_param, the patch range check, the
 * LfoMidi vtables, ScreenId::for_lfo) and calls the type only for words its `match` claims; all other words keep
 * the stock MIDI LFO code.
 *
 * Without the feature (file missing or broken), a sound saved with its words must still load: the core accepts
 * quad's name and words on its own (kennel/kn_lfo.c, reserved). A new type adds its name and marker there too when
 * it is released, so its sounds survive a missing file in the same way.
 *
 * Threads: apply_* and trig_* run on the audio thread (integers only, no division per sample); match on the audio,
 * GUI and patch-loading threads; press / turn on the KeyHandler thread; midi_* in midi_poll.
 */
#ifndef OP1_FEATURE_LFO_H
#define OP1_FEATURE_LFO_H
#include "op1_feature.h"

#define KN_LFO_MAX 8                             /* LFO types the core holds in all (quad, pond, flux, morph, hvnsg8s, tilt, twist, one foreign) */
#define OP1_LFO_CLASS_MIDI 4                     /* stock LFO class a type runs in (lfo_types / LfoMidi) */
/* flags: with the page's LFO off, the stock class's own screen (R246's OFF page) is shown instead of the type's,
 * also when the LFO is switched off or on while the page shows (dispatcher.c kn_lfo_screen_sync). Opt-in: FLUX (the
 * original host it comes from calls no LFO page hook while OFF and keeps its own OFF screen). */
#define OP1_LFO_STOCK_OFF 1

typedef struct op1_lfo_type {
    const char *name;                            /* lfo_types row name, saved in sounds: never changes meaning */
    uint8_t stock_class;                         /* OP1_LFO_CLASS_MIDI (the only one in v1) */
    uint8_t marker;                              /* high byte of word 7 in this type's words, 0x80..0xFF */
    uint8_t flags;                               /* OP1_LFO_* below, 0 = none */
    uint8_t pad[1];
    int (*match)(const int16_t *w);              /* 1: these 8 words are this type's */
    /* the stock class's apply entries: return 1 if something was modulated. pass: 0 synth knobs, 1 synth
     * envelope, 2 synth FX, 3 drum knobs, 4 drum envelope, 5 drum FX. self = R246's LFO object (per voice). */
    int (*apply_synth)(void *self, const int16_t *w, int pass);
    int (*apply_drum)(void *self, const int16_t *w, int pass);
    int (*apply_fx)(void *self, const int16_t *w, int pass);
    /* note-on (synth voice / drum / FX LFO object), may be 0 */
    void (*trig_synth)(void *self, const int16_t *w);
    void (*trig_drum)(void *self, const int16_t *w);
    void (*trig_fx)(void *self, const int16_t *w);
    /* LFO page: shown instead of the stock class's screen while the page's words match. svg: a file in
     * content/display; may be 0 (no own screen, no controls) */
    const char *svg;
    const op1_screen_t *screen;
    void (*press)(int pos, int knob);            /* encoder press 0..3 blue..red; pos 0 synth, 1 drum */
    /* encoder turn: edit w in place; the core saves the words into the sound when they changed. Shift + push of an
     * encoder arrives as turn(w, pos, knob, delta 0, shift 2) (quad: that LFO's mute); a type with no use for it returns */
    void (*turn)(int16_t *w, int pos, int knob, int delta, int shift);
    /* MIDI in (may be 0): every control change after the stock CC handling, and MIDI START */
    void (*midi_cc)(int cc, int value);
    void (*midi_start)(void);
    /* another type of the same feature (a file may register several, e.g. quad and pond), or 0. The core takes up to
     * KN_LFO_MAX types in all, each with its own name, marker, row, SVG and screen. A file built before this field
     * existed is not compatible with a core that reads it: the release rebuilds every file with its core. */
    const struct op1_lfo_type *next;
} op1_lfo_type;

/* Since 2026-11-16 (branch plugin-link): two optional callbacks, registered rather than put in the struct (a type's
 * descriptor is read in place from its file, so a field past `next` would be read from whatever follows in an older
 * file). Call them once, from the feature's OP1_EV_REGISTER or its screen init, with the type's own op1_lfo_type. An
 * older core refuses a file that imports them. Each returns 0 when registered (again: replaced; fn 0 removes it), -1
 * for t 0 or a full table (KN_LFO_MAX types).
 *
 * op1_lfo_reset(t, fn): fn(pos, slot) when type t becomes the LFO of slot `slot` (0..7) of instrument pos (0 synth,
 * 1 drum: the slot's words become t's, picked or loaded, or the slot's LFO class becomes the MIDI class again), and
 * when the slot's sound loads (a preset, a kit, the boot load) while t is its LFO. For state that belongs to the LFO
 * instance, such as a phase that restarts with the kit. Main loop, polled once a pass: it comes after the change, and
 * the audio thread may already have run t's apply on the new words. Picking t again in the LFO list while t is already
 * the slot's LFO is not seen (the type didn't change and no sound loaded).
 *
 * op1_lfo_push(t, fn): fn(pos, knob, pressed, shift) gets each encoder push (knob 0..3 blue..red, press 1 and release
 * 0, shift 1 while Shift is held) on t's LFO page, instead of `press`. Return 1 to take it, 0 to pass it to R246's own
 * handler (the stock MIDI LFO page's, which writes nothing: no LFO word, type or sound state, for any colour, press or
 * release, with or without Shift). The release follows its press: one whose press was taken is taken, whatever fn
 * returns for it. Word edits fn makes are saved, taken or not. A Shift + push that turn(delta 0, shift 2) changed the
 * words with (quad's mute) is taken before fn sees it. KeyHandler thread. */
int op1_lfo_reset(const op1_lfo_type *t, void (*fn)(int pos, int slot));
int op1_lfo_push(const op1_lfo_type *t, int (*fn)(int pos, int knob, int pressed, int shift));

#endif
