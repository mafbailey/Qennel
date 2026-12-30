/*
 * FX, LFO and sequencer presets in disk mode (included by kennel/kn_fxpre.c: the fxpresets feature; arch/fx-presets.md
 * "Disk mode"). The OP-1's disk is a FAT16 image (/yaffs2/user/tape_c.raw); kennel/kn_fat.c reads and writes it through
 * the core's device for the bound image (kn_img_dev, kennel/kn_tapes.c).
 *   out (KeyHandler, inside R246's disk mode switch, after its own synth / drum export and its stray file removal):
 *       the folders /fx/<type>/, /lfo/<type>/, /seq/synth/<type>/ and /seq/drum/<type>/ are emptied and written again,
 *       one <name>.json a preset (the web page's format). Only when every file went out is the list of what went out
 *       kept (op1.db disk_out, with a k = -1 marker row); a failed export leaves no list, so nothing is imported or
 *       deleted from that session.
 *   in (main loop when disk mode ends, or at the next boot before R246's sync, which wipes unknown folders): only with
 *       the marker. A listed preset whose file is gone is deleted; every .json file is imported like a SysEx file
 *       (kn_pk_import: checked, refused when bad, replaced when it differs); the list is then cleared. Bad files are
 *       counted and logged (the toast and kn_pkdisk_why), never fatal.
 * SQL here is plain statements (no BEGIN / DROP: arch/fx-presets.md "Migration"). Out runs on KeyHandler: its own
 * small buffers (dk_*), never the main loop's sql; a file is written in pieces straight from the row (dk_emit), so no
 * file-sized buffer. In (main loop, boot) reads a file into kn_fxpre.c's VALP and compares it with the same emitter.
 * SQL goes through kn_pt_query (db2's lock).
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
 */
#include "kn_fat.h"
void kn_log_line(const char *who, const char *msg);              /* kennel/kn_boot.c: the boot log (devupd LOG) */

#define DK_FILE  (VAL_MAX - 1)                                   /* a file at most (read into VALP) */
static const char *const dk_dir[KN_PK_N] = { "/fx", "/lfo", "/seq/synth", "/seq/drum" };
static kn_fat_t dk_v;
static char dk_q[256];
static int dk_fail;
int kn_pkdisk_stats[4];                                          /* last run: written, imported, removed, refused */
char kn_pkdisk_why[96];                                          /* the last refusal: "lfo/wobble/x.json: unknown type" */

static char *dk_cat(char *o, const char *e, const char *s) { while (*s && o < e - 1) *o++ = *s++; *o = 0; return o; }
static char *dk_path(char *o, const char *e, int k, const char *type, const char *file)   /* /<kind dir>[/<type>][/<file>] */
{
    o = dk_cat(o, e, dk_dir[k]);
    if (type && *type) o = dk_cat(dk_cat(o, e, "/"), e, type);      /* empty: a file straight in the kind folder */
    return file && *file ? dk_cat(dk_cat(o, e, "/"), e, file) : o;
}
/* the file of one row (val: the stored text), as the web page writes it, in pieces to put (a file, or a compare):
 * 0 ok, -1 put refused */
typedef int (*dk_put_t)(void *ctx, const char *s, int n);
static int dk_emit(int k, const char *type, const char *name, const char *val, dk_put_t put, void *ctx)
{
    char h[160], *e = h + sizeof h, *o = h;
    o = dk_cat(dk_cat(dk_cat(o, e, "{\"kind\":\""), e, kind_name[k]), e, "\",\"type\":\"");
    o = dk_cat(dk_cat(dk_cat(dk_cat(o, e, type), e, "\",\"name\":\""), e, name), e, "\",");
    o = dk_cat(o, e, k >= KN_PK_SEQS ? "\"pattern\":\"" : "\"words\":[");
    if (put(ctx, h, (int)(o - h))) return -1;
    if (k >= KN_PK_SEQS) return put(ctx, val, slen(val)) || put(ctx, "\"}", 2) ? -1 : 0;
    int n = 0;
    while (val[n] && val[n] != ';') n++;
    if (put(ctx, val, n) || put(ctx, "]", 1)) return -1;
    if (val[n] == ';' && (put(ctx, ",\"rec\":[", 8) || put(ctx, val + n + 1, slen(val + n + 1)) || put(ctx, "]", 1))) return -1;
    return put(ctx, "}", 1);
}

/* ---------------- out (KeyHandler) ---------------- */
static int dk_mkdirs(int k, const char *type)                    /* the folders down to /<kind>/<type> */
{
    char p[96];
    int r = k >= KN_PK_SEQS ? kn_fat_mkdir(&dk_v, "/seq") : 0;
    if (r && r != KN_FAT_E_EXISTS) return r;
    if ((r = kn_fat_mkdir(&dk_v, dk_dir[k])) && r != KN_FAT_E_EXISTS) return r;
    dk_path(p, p + sizeof p, k, type, 0);
    return (r = kn_fat_mkdir(&dk_v, p)) && r != KN_FAT_E_EXISTS ? r : 0;
}
typedef struct { kn_fat_file_t f; int len; } dk_wr_t;
static int dk_put_file(void *ctx, const char *s, int n)
{
    dk_wr_t *w = ctx;
    if (n && kn_fat_write(&dk_v, &w->f, s, (uint32_t)n) != n) return -1;
    w->len += n;
    return 0;
}
static int dk_out_cb(void *arg, int n, char **v, char **c)       /* type, name, value: one file */
{
    (void)c;
    const int k = (int)(intptr_t)arg;
    if (n < 3 || !v[0] || !v[1] || !v[2] || !kn_fxp_name_ok(v[0], KN_FXP_TYPE) || !kn_fxp_name_ok(v[1], KN_FXP_NAME)) return 0;
    char p[128], *o = dk_path(p, p + sizeof p, k, v[0], v[1]);
    dk_cat(o, p + sizeof p, ".json");
    dk_wr_t w; w.len = 0;
    if (dk_mkdirs(k, v[0]) || kn_fat_create(&dk_v, p, &w.f)) { dk_fail++; return 0; }
    const int r = dk_emit(k, v[0], v[1], v[2], dk_put_file, &w);
    if (kn_fat_close(&dk_v, &w.f) || r) dk_fail++;
    else kn_pkdisk_stats[0]++;
    return 0;
}
/* a folder and everything in it, `depth` folder levels down (three at most: a short recursion) */
static int dk_rmtree(const char *path, int depth)
{
    kn_fat_dir_t d; kn_fat_ent_t e;
    char p[128];
    for (int guard = 0; guard < 4096; guard++) {                 /* one entry a pass, then the folder is listed again */
        if (kn_fat_opendir(&dk_v, path, &d)) return 0;           /* not there: nothing to do */
        if (kn_fat_readdir(&dk_v, &d, &e) != 1) break;
        dk_cat(dk_cat(dk_cat(p, p + sizeof p, path), p + sizeof p, "/"), p + sizeof p, e.name);
        if ((e.attr & 0x10) && depth > 0) { if (dk_rmtree(p, depth - 1)) return -1; }   /* (it deletes itself) */
        else if (kn_fat_delete(&dk_v, p)) { dk_fail++; return -1; }
    }
    if (kn_fat_delete(&dk_v, path)) { dk_fail++; return -1; }
    return 0;
}
static char *dk_from(char *o, const char *e, int k)              /* " FROM <table>[ WHERE side=n]" */
{
    o = dk_cat(dk_cat(o, e, " FROM "), e, tbl[tb(k)]);
    return k >= KN_PK_SEQS ? dk_cat(o, e, k == KN_PK_SEQS ? " WHERE side=0" : " WHERE side=1") : o;
}
#define DK_TABLE "CREATE TABLE IF NOT EXISTS disk_out (k INTEGER NOT NULL, type TEXT NOT NULL, name TEXT NOT NULL)"
int kn_pkdisk_out(const kn_fat_dev_t *dev)                       /* 0: every preset written, the list kept */
{
    char q[160], *e = q + sizeof q;
    dk_fail = 0; kn_pkdisk_stats[0] = 0;
    if (kn_pt_query(DK_TABLE, 0, 0) || kn_pt_query("DELETE FROM disk_out", 0, 0)) return -1;
    if (kn_fat_mount(&dk_v, dev)) return -1;
    dk_rmtree("/fx", 1); dk_rmtree("/lfo", 1); dk_rmtree("/seq", 2);
    for (int k = 0; k < KN_PK_N; k++) {
        dk_from(dk_cat(q, e, k >= KN_PK_SEQS ? "SELECT type,name,data" : "SELECT type,name,words"), e, k);
        if (kn_pt_query(q, dk_out_cb, (void *)(intptr_t)k)) dk_fail++;
    }
    if (kn_fat_flush(&dk_v)) dk_fail++;
    if (dk_fail) return -1;
    for (int k = 0; k < KN_PK_N; k++) {                          /* what went out: one statement a kind */
        char *o = put_i(dk_cat(q, e, "INSERT INTO disk_out (k,type,name) SELECT "), k);
        dk_from(dk_cat(o, e, ",type,name"), e, k);
        if (kn_pt_query(q, 0, 0)) return -1;
    }
    return kn_pt_query("INSERT INTO disk_out VALUES (-1,'','')", 0, 0) ? -1 : 0;
}

/* ---------------- in (main loop, boot) ---------------- */
static int dk_int_cb(void *arg, int n, char **v, char **c)
{
    (void)c;
    int32_t x; const char *t;
    if (n > 0 && v[0] && (t = get_i(v[0], &x)) && !*t) *(int32_t *)arg = x;
    return 0;
}
static int dk_row_cb(void *arg, int n, char **v, char **c)       /* "rowid\tk\ttype\tname" */
{
    (void)c;
    char *o = arg, *e = o + 160;
    if (n < 4 || !v[0] || !v[1] || !v[2] || !v[3]) return 0;
    dk_cat(dk_cat(dk_cat(dk_cat(dk_cat(dk_cat(dk_cat(o, e, v[0]), e, "\t"), e, v[1]), e, "\t"), e, v[2]), e, "\t"), e, v[3]);
    return 0;
}
static void dk_refuse(int k, const char *dir, const char *file, const char *why)
{
    char *e = kn_pkdisk_why + sizeof kn_pkdisk_why;
    dk_cat(dk_cat(dk_path(kn_pkdisk_why, e, k, dir, file), e, ": "), e, why);
    kn_pkdisk_stats[3]++;
    kn_log_line("disk preset", kn_pkdisk_why);
}
typedef struct { int k; const char *type, *name; int size, pos, same; } dk_cmp_t;
static int dk_put_cmp(void *ctx, const char *s, int n)          /* the file at VALP, compared piece by piece */
{
    dk_cmp_t *x = ctx;
    if (x->pos + n > x->size) return -1;
    for (int i = 0; i < n; i++) if (VALP[x->pos + i] != s[i]) return -1;
    x->pos += n;
    return 0;
}
static int dk_cmp_cb(void *arg, int n, char **v, char **c)       /* the stored value: would the export write this file */
{
    (void)c;
    dk_cmp_t *x = arg;
    if (n < 1 || !v[0] || x->same) return 0;
    x->pos = 0;
    x->same = !dk_emit(x->k, x->type, x->name, v[0], dk_put_cmp, x) && x->pos == x->size;
    return 0;
}
static void dk_lower(char *s) { for (; *s; s++) if (*s >= 'A' && *s <= 'Z') *s = (char)(*s + 32); }
/* one file: dir = the type folder as spelled on the disk, type = the same in lower case */
static void dk_in_file(int k, const char *dir, const char *type, const char *file, uint32_t size)
{
    char name[KN_FAT_NAME], p[160];
    const int n = slen(file);
    if (file[0] == '.') return;                                  /* a Mac's ._ files and the like: quietly left */
    if (n < 6 || n - 5 > KN_FXP_NAME || !(sneq(file + n - 5, 5, ".json") || sneq(file + n - 5, 5, ".JSON"))) {
        dk_refuse(k, dir, file, "not a .json file"); return;
    }
    scpy(name, file, n - 5); dk_lower(name);
    if (!kn_fxp_name_ok(name, KN_FXP_NAME)) { dk_refuse(k, dir, file, "name not allowed"); return; }
    if (size == 0 || size > DK_FILE) { dk_refuse(k, dir, file, "not a preset file"); return; }
    dk_path(p, p + sizeof p, k, dir, file);
    kn_fat_file_t f;
    if (kn_fat_open(&dk_v, p, &f) || kn_fat_read(&dk_v, &f, VALP, size) != (int)size) { dk_refuse(k, dir, file, "unreadable"); return; }
    VALP[size] = 0;
    const int32_t id = kn_pk_lookup(k, type, name);
    if (id >= 0) {                                               /* as exported: nothing to do */
        dk_cmp_t x = { k, type, name, (int)size, 0, 0 };
        sel_val(k, id);                                          /* (the statement in the head, the file at VALP) */
        if (!kn_pt_query(sql, dk_cmp_cb, &x) && x.same) return;
    }
    const int r = kn_pk_import(k, type, name, VALP, (int)size);
    if (r == KN_FXP_I_ADDED || r == KN_FXP_I_REPLACED) { kn_pkdisk_stats[1]++; return; }
    dk_refuse(k, dir, file, r == KN_FXP_I_BAD_TEXT ? "not a preset file" : r == KN_FXP_I_TYPE ? "unknown type" :
                            r == KN_FXP_I_FULL ? "no room" : r == KN_FXP_I_NAME ? "name not allowed" : "not saved");
}
/* 1 = done or nothing to do; 0 = the disk can't be read now (the list stays: tried again at the next boot) */
int kn_pkdisk_in(const kn_fat_dev_t *dev)
{
    int32_t marker = 0;
    for (int i = 0; i < 4; i++) kn_pkdisk_stats[i] = 0;
    /* the table is there only after a first export: asked for first, as a failed SELECT stays on the monitor as DB ERR 1 */
    if (kn_pt_query("SELECT count(*) FROM sqlite_master WHERE type='table' AND name='disk_out'", dk_int_cb, &marker) || marker <= 0) return 1;
    marker = 0;
    if (kn_pt_query("SELECT count(*) FROM disk_out WHERE k=-1", dk_int_cb, &marker) || marker <= 0) return 1;
    if (kn_fat_mount(&dk_v, dev)) return 0;
    /* a kind whose folder is gone (R246 removed it, or the player did) deletes nothing: only a file missing from a
     * folder that is there counts as deleted */
    unsigned have = 0;
    for (int k = 0; k < KN_PK_N; k++) {
        kn_fat_ent_t e;
        if (kn_fat_stat(&dk_v, dk_dir[k], &e) == KN_FAT_OK && (e.attr & 0x10)) have |= 1u << k;
        else { char m[48], *x = m + sizeof m; dk_cat(dk_cat(m, x, dk_dir[k]), x, " missing: nothing removed"); kn_log_line("disk preset", m); }
    }
    /* removed on the disk: listed, its file gone (one row a query: no SQL inside a callback) */
    for (int32_t last = 0, guard = 0; guard < 4 * KN_FXP_MAX + 8; guard++) {
        char row[160], *e = dk_q + sizeof dk_q;
        row[0] = 0;
        dk_cat(put_i(dk_cat(dk_q, e, "SELECT rowid,k,type,name FROM disk_out WHERE k>=0 AND rowid>"), last), e, " ORDER BY rowid LIMIT 1");
        if (kn_pt_query(dk_q, dk_row_cb, row) || !row[0]) break;
        char *f[4]; int nf = 1; f[0] = row;
        for (char *s = row; *s && nf < 4; s++) if (*s == '\t') { *s = 0; f[nf++] = s + 1; }
        int32_t k = -1;
        if (nf < 4 || !get_i(f[0], &last) || !get_i(f[1], &k) || k < 0 || k >= KN_PK_N) break;
        char p[160], *o = dk_path(p, p + sizeof p, (int)k, f[2], f[3]); kn_fat_ent_t ent;
        dk_cat(o, p + sizeof p, ".json");
        if ((have >> k & 1) && kn_fat_stat(&dk_v, p, &ent) == KN_FAT_E_NOTFOUND && kn_pk_remove((int)k, f[2], f[3]) == KN_FXP_OK) kn_pkdisk_stats[2]++;
    }
    /* every file on the disk */
    for (int k = 0; k < KN_PK_N; k++) {
        kn_fat_dir_t d; kn_fat_ent_t t;
        if (kn_fat_opendir(&dk_v, dk_dir[k], &d)) continue;
        for (int ti = 0; ti < 4096 && kn_fat_readdir(&dk_v, &d, &t) == 1; ti++) {
            if (!(t.attr & 0x10)) { if (t.name[0] != '.') dk_refuse(k, "", t.name, "not in a type folder"); continue; }
            char type[KN_FAT_NAME], p[160];
            scpy(type, t.name, KN_FAT_NAME - 1); dk_lower(type);
            if (!kn_fxp_name_ok(type, KN_FXP_TYPE)) { if (t.name[0] != '.') dk_refuse(k, t.name, "", "folder name not allowed"); continue; }
            dk_path(p, p + sizeof p, k, t.name, 0);
            kn_fat_dir_t fd; kn_fat_ent_t fe;
            if (kn_fat_opendir(&dk_v, p, &fd)) continue;
            for (int fi = 0; fi < 4096 && kn_fat_readdir(&dk_v, &fd, &fe) == 1; fi++)
                if (!(fe.attr & 0x10)) dk_in_file(k, t.name, type, fe.name, fe.size);
        }
    }
    kn_pt_query("DELETE FROM disk_out", 0, 0);
    return 1;
}
