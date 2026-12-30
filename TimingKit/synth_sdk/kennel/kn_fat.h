/*
 * FAT16 and FAT32 on a USB flash drive (kennel/kn_fat.c), for the USB host's mass-storage class (kn_usbh_msc.c) and the backup
 * service (kn_backup.c). Our own small implementation, not FatFs: R246's FatFs is bound to the tape image.
 *
 * Supported: FAT16 and FAT32, 512-byte sectors, a bare volume or the first FAT16 / FAT32 partition of an MBR (types
 * 0x04 / 0x06 / 0x0E and 0x0B / 0x0C, hidden 0x14 / 0x16 / 0x1E and 0x1B / 0x1C); clusters of 1..128 sectors; one or
 * two FATs, mirrored or one active FAT (FAT32). A volume with a 16-bit FAT size field is FAT16 (a cluster count under
 * 4085 is FAT12 and refused): 16-bit FAT entries, the fixed root directory of BPB_RootEntCnt entries (it cannot grow:
 * E_FULL), no FSInfo (free_bytes_kb unknown). FAT[0] / FAT[1] are never checked (the OP-1's disk has FAT[0] = 0).
 * Read files, create new files (append only: no seek, no overwrite, no truncate), create directories, list
 * directories, delete a file or an empty directory. Long names
 * (VFAT LFN) are read and written, ASCII only (other characters read as '_'), up to KN_FAT_NAME - 1 characters;
 * names that are not plain upper-case 8.3 get an LFN and a generated short name (2 characters, '~' and the entry's
 * slot number in hex, so unique in its directory). Names compare case-insensitively. Not supported: exFAT, FAT12,
 * GPT, 4K-sector drives, rename, timestamps (a fixed date, 2026-01-01).
 *
 * Pull safety: a new file's data clusters are written first, then the FAT (both copies), then its directory entry's
 * size and first cluster, then FSInfo. Nothing that existed is ever changed except free FAT entries (made used), free
 * directory slots (made entries) and FSInfo's free count / hint. A drive pulled mid-write leaves at worst lost
 * clusters and a short or empty new file (delete: its directory entries are marked 0xE5 first, then the chain freed;
 * pulled between, the clusters are lost, nothing else); fsck repairs that, and old data is never at risk. After any block error the
 * volume refuses every further access (err set) until it is mounted again.
 *
 * RAM: one kn_fat_t (two 512-byte sector windows plus about 120 bytes), the caller's file and entry structs.
 * Integers only, no libc, no recursion. Not thread-safe: one thread (the main loop) owns a volume.
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
 */
#ifndef KN_FAT_H
#define KN_FAT_H
#include <stdint.h>

#define KN_FAT_NAME 100                         /* longest name kept, with its NUL */

typedef struct {
    int (*read)(void *ctx, uint32_t lba, uint32_t n, uint8_t *dst);           /* 0 ok, else an error */
    int (*write)(void *ctx, uint32_t lba, uint32_t n, const uint8_t *src);
    void *ctx;
} kn_fat_dev_t;

enum { KN_FAT_OK = 0, KN_FAT_E_IO = -1, KN_FAT_E_NOFS = -2, KN_FAT_E_EXISTS = -3, KN_FAT_E_NOTFOUND = -4,
       KN_FAT_E_FULL = -5, KN_FAT_E_NAME = -6, KN_FAT_E_CORRUPT = -7, KN_FAT_E_DEAD = -8, KN_FAT_E_NOTEMPTY = -9 };

typedef struct {
    kn_fat_dev_t dev;
    uint32_t part_lba, fat_lba, fat_sz, data_lba, root, nclus, fsinfo_lba, free_cnt, next_free;
    uint8_t spc_shift, nfats, err, fsinfo_ok, fsinfo_dirty, fat16;
    uint32_t root16_lba, root_ents;             /* FAT16: the fixed root directory's first sector and entry count */
    uint8_t win_dirty, buf_dirty, pad;
    uint32_t win_lba, buf_lba;
    uint8_t win[512];                           /* FAT sector window */
    uint8_t buf[512];                           /* directory / data / boot sector window */
} kn_fat_t;

typedef struct {
    char name[KN_FAT_NAME];
    uint8_t attr;                               /* 0x10 directory, 0x20 archive (a file) */
    uint32_t clus, size;
    uint32_t lba;                               /* the short entry's sector and byte offset */
    uint16_t off;
} kn_fat_ent_t;

typedef struct { uint32_t clus, idx; uint8_t end; } kn_fat_dir_t;

typedef struct {
    uint32_t first, clus, size, pos;
    uint32_t ent_lba;
    uint16_t ent_off;
    uint8_t writing, open;
} kn_fat_file_t;

int kn_fat_mount(kn_fat_t *v, const kn_fat_dev_t *dev);               /* KN_FAT_OK or KN_FAT_E_* */
uint32_t kn_fat_free_bytes_kb(const kn_fat_t *v);                     /* from FSInfo; 0xFFFFFFFF when unknown */
int kn_fat_flush(kn_fat_t *v);                                        /* the windows and FSInfo to the drive */

/* paths are absolute: "/OP1-BACKUP/0001/user/tape.db" */
int kn_fat_stat(kn_fat_t *v, const char *path, kn_fat_ent_t *e);
int kn_fat_mkdir(kn_fat_t *v, const char *path);                      /* OK made, E_EXISTS (a directory is there) */
int kn_fat_create(kn_fat_t *v, const char *path, kn_fat_file_t *f);   /* a new empty file; E_EXISTS if the name is taken */
int kn_fat_open(kn_fat_t *v, const char *path, kn_fat_file_t *f);     /* read */
int kn_fat_write(kn_fat_t *v, kn_fat_file_t *f, const void *src, uint32_t n);   /* bytes written, or E_* */
int kn_fat_read(kn_fat_t *v, kn_fat_file_t *f, void *dst, uint32_t n);          /* bytes read (0 at the end), or E_* */
int kn_fat_close(kn_fat_t *v, kn_fat_file_t *f);                      /* a written file: data, FAT, entry, FSInfo */

int kn_fat_delete(kn_fat_t *v, const char *path);                     /* a file, or an empty directory (E_NOTEMPTY otherwise) */

int kn_fat_opendir(kn_fat_t *v, const char *path, kn_fat_dir_t *d);
int kn_fat_readdir(kn_fat_t *v, kn_fat_dir_t *d, kn_fat_ent_t *e);    /* 1 an entry, 0 the end, or E_* ("." and ".." skipped) */

#endif
