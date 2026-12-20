#pragma once
#include "hal.h"

#define JNU_VERSION "0.1"

/* console.c */
void kputs(const char *s);
void kprintf(const char *fmt, ...);
void kreadline(char *buf, size_t max);

/* lib */
int    kstreq(const char *a, const char *b);
size_t kstrlen(const char *s);
void   kstrlcpy(char *d, const char *s, size_t n);

/* ramfs.c */
#define FS_MAX_FILES 16
#define FS_NAME_LEN  16
#define FS_DATA_LEN  256
int         fs_write(const char *name, const char *data);
const char *fs_read(const char *name);
int         fs_rm(const char *name);
void        fs_ls(void);
void        fs_init(void);

/* shell.c */
void shell_run(void);

/* kmain.c — wywoływane przez port po hal_init() */
void jnu_main(void);
