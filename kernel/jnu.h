#pragma once
#include "hal.h"

#define JNU_VERSION "0.2"

/* console.c */
void kputs(const char *s);
void kprintf(const char *fmt, ...);
void kreadline(char *buf, size_t max);
int  kgetc(void);              /* blocking read (honors a pushed-back key) */
int  kbreak(void);             /* non-blocking: 1 if Ctrl+C was pressed */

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

/* script.c: JNU Script interpreter */
int script_run(const char *src, const char *args);

/* pkg.c: package manager */
void pkg_cmd(char *args);

/* shell.c */
void shell_exec(char *line);
void shell_run(void);

/* kmain.c: called by the port after hal_init() */
void jnu_main(void);
