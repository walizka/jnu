/* yadwOS: the operating system on top of the JNU kernel
 * (like Darwin on top of XNU): shell, package manager, script language, apps. */
#pragma once
#include "jnu.h"

#define YADWOS_VERSION "0.3"

/* script.c: JNU Script interpreter */
int script_run(const char *src, const char *args);

/* pkg.c: package manager */
void pkg_cmd(char *args);

/* shell.c */
void shell_exec(char *line);
int  shell_has_cmd(const char *name);
void shell_run(void);
