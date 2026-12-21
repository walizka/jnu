#pragma once
#include "hal.h"

/* JNU: the kernel. Console, filesystem, hardware (through hal.h). */
#ifndef JNU_VERSION
#define JNU_VERSION "0.3"
#endif

/* console.c */
void kputs(const char *s);
void kprintf(const char *fmt, ...);
void kreadline(char *buf, size_t max);
void kreadline_secret(char *buf, size_t max);   /* shows * instead of the text */
int  kgetc(void);              /* blocking read (honors a pushed-back key) */
int  kbreak(void);             /* non-blocking: 1 if Ctrl+C was pressed */
int  kpoll(void);              /* non-blocking read: a key, or -1 */

/* lib */
int    kstreq(const char *a, const char *b);
size_t kstrlen(const char *s);
void   kstrlcpy(char *d, const char *s, size_t n);
void   kmemmove(void *d, const void *s, size_t n);
int    katoi(const char *s, int *ok);

/* ramfs.c: flat filesystem in a fixed RAM arena */
#ifndef FS_ARENA
#define FS_ARENA     16384
#endif
#define FS_MAX_FILES 32
#define FS_NAME_LEN  16
#define FS_APP       1         /* file is an installed app (runnable by name) */
int         fs_write(const char *name, const char *data, size_t len, int flags);
const char *fs_read(const char *name);
int         fs_flags(const char *name);   /* -1 if missing */
int         fs_rm(const char *name);
void        fs_ls(void);
uint32_t    fs_free(void);
void        fs_init(void);
void        fs_wipe(void);           /* delete everything, restore defaults */

/* kmain.c: called by the port after hal_start(). Boots the kernel, then the OS. */
void jnu_main(void);

/* the OS on top of the kernel provides this (like launchd on XNU) */
void os_main(void);
