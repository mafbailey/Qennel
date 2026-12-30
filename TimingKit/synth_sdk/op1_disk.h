/* Folders on the OP-1's USB disk (disk mode, COM) for a plugin (kennel/kn_tapes.c, docs/feature-hooks.md "Disk folders").
 * Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
 *
 * R246 deletes every file on the disk that it doesn't know, so a plugin's files are there only while the disk is: they
 * are written each time disk mode starts and read back when it ends. Keep the originals on the flash (op1_storage.h).
 *
 *     static void my_disk(int in)
 *     {
 *         static kn_fat_t v;                          // about 1.1 KB: not on the stack
 *         if (kn_fat_mount(&v, &kn_img_dev)) return;
 *         if (!in) { kn_fat_mkdir(&v, "/loops"); ... kn_fat_create / _write / _close; kn_fat_flush(&v); }
 *         else { ... kn_fat_opendir / _readdir / _open / _read }
 *     }
 *     case OP1_EV_REGISTER: op1_disk_register(my_disk);
 *
 * in 0: disk mode starts (KeyHandler thread, the tape cache is flushed): write the files. The disk opens on the computer
 *       when every plugin has returned. The last export's files are gone already unless R246 left them: kn_fat_create
 *       answers KN_FAT_E_EXISTS then, so delete first.
 * in 1: read the files back. Either at boot, before R246's own sync (main thread, OP1_EV_BOOT_DONE not sent yet: no
 *       screen, no toast), or when disk mode ends without a restart (main loop, after OP1_EV_DISK 0). A boot reads the
 *       disk of the tape disk mode was used on. Both can happen for one visit: reading the same files twice must be
 *       harmless. A folder that is missing means nothing: don't delete originals for it.
 * Every call mounts afresh and flushes before it returns; nothing may keep the volume or a file open. Use a folder named
 * after the plugin. /fx, /lfo and /seq (presets), /synth, /drum, /tape and /album are taken.
 * The disk holds the tape too: check for room, and expect KN_FAT_E_FULL. */
#ifndef OP1_DISK_H
#define OP1_DISK_H
#include "kennel/kn_fat.h"

#define OP1_DISK_MAX 6
typedef void (*op1_disk_fn)(int in);
int op1_disk_register(op1_disk_fn fn);          /* at OP1_EV_REGISTER; called in the order registered. 0, -1 none free */
extern const kn_fat_dev_t kn_img_dev;           /* the disk, for kn_fat_mount: only inside the call */

#endif
