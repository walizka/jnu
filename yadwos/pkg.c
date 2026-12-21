/* pkg: the yadwOS package manager.
 *
 * Packages are JNU Script apps in an online repository: a folder of <name>.jsh
 * files plus index.txt, served over HTTPS. The default is github.com/walizka/yadwos-packages;
 * 'pkg repo <url>' picks another one.
 *
 * With no network (e.g. x86 in QEMU), pkg asks the computer on the serial link
 * instead: tools/jnu-term answers with the same files.
 *   device -> host:  ESC _ JNU GET <name> ESC \     (an APC escape: terminals ignore it)
 *   host -> device:  STX <data> ETX                 (data starting with '!' is an error)
 */
#include "yadwos.h"

#define PKG_MAX 8192
#define DEFAULT_REPO "https://raw.githubusercontent.com/walizka/yadwos-packages/main/"
static char buf[PKG_MAX];
static char repo[160];

static const char *repo_url(void) {
    if (!repo[0]) {
        int n = hal_store_load("pkg_repo", repo, sizeof repo - 1);
        if (n > 0) repo[n] = 0; else kstrlcpy(repo, DEFAULT_REPO, sizeof repo);
    }
    return repo;
}

static void append(char *d, const char *s, size_t max) {
    size_t n = kstrlen(d);
    while (*s && n + 1 < max) d[n++] = *s++;
    d[n] = 0;
}

static int fetch_link(const char *name) {
    hal_link_puts("\033_JNU GET ");
    hal_link_puts(name);
    hal_link_puts("\033\\");

    uint32_t t = hal_millis();
    int c;
    for (;;) {                                         /* wait for STX */
        c = hal_trygetc();
        if (c == 2) break;
        if (c == 3) return -1;                         /* Ctrl+C */
        if (hal_millis() - t > 5000) {
            kputs("pkg: no package server. Connect with tools/jnu-term.\n");
            return -1;
        }
    }
    size_t n = 0;
    t = hal_millis();
    for (;;) {
        c = hal_trygetc();
        if (c < 0) {
            if (hal_millis() - t > 3000) { kputs("pkg: download timed out\n"); return -1; }
            continue;
        }
        t = hal_millis();
        if (c == 3) break;                             /* ETX */
        if (n + 1 >= PKG_MAX) { kputs("pkg: package too big\n"); return -1; }
        buf[n++] = (char)c;
    }
    buf[n] = 0;
    if (buf[0] == '!') { kprintf("pkg: %s\n", buf + 1); return -1; }
    return (int)n;
}

/* internet first, then the serial link */
static int quiet_404;   /* install() tries the system packages before giving up */

static int fetch(const char *name) {
    char url[200];
    kstrlcpy(url, repo_url(), sizeof url);
    append(url, kstreq(name, "index") ? "index.txt" : name, sizeof url);
    if (!kstreq(name, "index")) append(url, ".jsh", sizeof url);

    int n = hal_net_get(url, buf, PKG_MAX - 1);
    if (n >= 0) {
        buf[n] = 0;
        if (n == PKG_MAX - 1) { kputs("pkg: package too big\n"); return -1; }
        return n;
    }
    if (n == -404) {
        if (!quiet_404) kprintf("pkg: no package named '%s' (see 'pkg list')\n", name);
        return -404;
    }
    if (n == -2)   { kputs("pkg: download failed (network error)\n"); return -1; }
    return fetch_link(name);                     /* -1: no network here */
}

static int valid_name(const char *s) {
    if (!*s || kstrlen(s) >= FS_NAME_LEN) return 0;
    for (; *s; s++)
        if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '-' || *s == '_')) return 0;
    return 1;
}

static void install(const char *name) {
    if (!valid_name(name)) { kprintf("pkg: bad package name '%s'\n", name); return; }
    if (shell_has_cmd(name)) { kprintf("pkg: '%s' is built into yadwOS, just type it\n", name); return; }
    kprintf("Downloading %s...\n", name);
    quiet_404 = 1;
    int n = fetch(name);
    quiet_404 = 0;
    if (n == -404) {
        /* not a yadwOS app: on yadwOS PC, try the system's packages (fastfetch, firefox...) */
        if (hal_sys_pkg(name) >= 0) return;
        kprintf("pkg: no package named '%s' (see 'pkg list')\n", name);
        return;
    }
    if (n < 0) return;
    int r = fs_write(name, buf, (size_t)n, FS_APP);
    if (r == -2) { kprintf("pkg: not enough space (%u B free)\n", fs_free()); return; }
    if (r < 0)   { kputs("pkg: too many files\n"); return; }
    kprintf("\033[1;32mInstalled %s\033[0m (%d B). Type '%s' to run it.\n", name, n, name);
}

static void list_installed(void) {
    /* fs_ls marks apps; keep it simple */
    fs_ls();
}

void pkg_cmd(char *args) {
    while (*args == ' ') args++;
    char *sub = args;
    while (*args && *args != ' ') args++;
    if (*args) *args++ = 0;
    while (*args == ' ') args++;

    if (kstreq(sub, "list") || kstreq(sub, "search")) {
        if (fetch("index") >= 0) kputs(buf);
    } else if (kstreq(sub, "install") || kstreq(sub, "add")) {
        if (!*args) { kputs("usage: pkg install <name> [name...]\n"); return; }
        while (*args) {
            char *name = args;
            while (*args && *args != ' ') args++;
            if (*args) *args++ = 0;
            install(name);
        }
    } else if (kstreq(sub, "remove") || kstreq(sub, "rm")) {
        if (fs_flags(args) < 0 || !(fs_flags(args) & FS_APP)) kprintf("pkg: %s is not installed\n", args);
        else { fs_rm(args); kprintf("Removed %s\n", args); }
    } else if (kstreq(sub, "installed")) {
        list_installed();
    } else if (kstreq(sub, "repo")) {
        if (*args) {
            if (kstreq(args, "default")) args = DEFAULT_REPO;
            kstrlcpy(repo, args, sizeof repo - 1);
            if (repo[kstrlen(repo) - 1] != '/') append(repo, "/", sizeof repo);
            hal_store_save("pkg_repo", repo, kstrlen(repo));
        }
        kprintf("Repository: %s\n", repo_url());
    } else {
        kputs("usage:\n"
              "  pkg list              packages you can install\n"
              "  pkg install <name>    download and install\n"
              "  pkg remove <name>     uninstall\n"
              "  pkg installed         what is installed\n"
              "  pkg repo [url]        show or change the repository\n");
    }
}
