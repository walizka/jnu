/* yadwOS as a normal program on a Unix-like system: on the BSD-based JNU kernel (yadwOS PC),
 * FreeBSD, Linux or macOS. The terminal is the screen and keyboard, files are saved in
 * ~/.yadwos, and the network goes through fetch(1) or curl(1). */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/utsname.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#ifdef __FreeBSD__
#include <sys/sysctl.h>
#endif
#include "jnu.h"
#include "yadwos.h"

static struct termios saved;
static int raw_on;
static struct timespec t0;

static void restore(void) {
    if (raw_on) { tcsetattr(0, TCSANOW, &saved); raw_on = 0; }
    fputs("\033[?25h\033[0m", stdout);
    fflush(stdout);
}

static void raw_mode(void) {
    if (tcgetattr(0, &saved) == 0) {
        struct termios t = saved;
        t.c_lflag &= ~(ICANON | ECHO | ISIG);     /* Ctrl+C reaches yadwOS: it stops apps */
        t.c_iflag &= ~(ICRNL | IXON);
        t.c_cc[VMIN] = 1; t.c_cc[VTIME] = 0;
        tcsetattr(0, TCSANOW, &t);
        raw_on = 1;
    }
}

void hal_start(void) {
    clock_gettime(CLOCK_MONOTONIC, &t0);
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);
    raw_mode();
    atexit(restore);
    signal(SIGPIPE, SIG_IGN);
}

void hal_putc(char c) { putchar(c); }
void hal_clear(void) { fputs("\033[2J\033[H", stdout); }

uint32_t hal_millis(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)((t.tv_sec - t0.tv_sec) * 1000 + (t.tv_nsec - t0.tv_nsec) / 1000000);
}

static int readkey(int timeout_ms) {
    fflush(stdout);
    struct pollfd p = { 0, POLLIN, 0 };
    if (poll(&p, 1, timeout_ms) <= 0) return -1;
    unsigned char c;
    if (read(0, &c, 1) != 1) exit(0);             /* terminal closed */
    return c;
}
int hal_trygetc(void) {
    int c = readkey(0);
    if (c < 0) usleep(2000);                      /* polling loops (animations) stay cheap */
    return c;
}
int hal_getc(void) { return readkey(-1); }

/* "reboot" and "halt" leave the program: yadwOS PC itself keeps running */
void hal_reboot(void) { fputs("\n(leaving yadwOS shell)\n", stdout); exit(0); }
void hal_halt(void) { exit(0); }

const char *hal_arch(void) { static struct utsname u; uname(&u); return u.machine; }

const char *hal_cpu(void) {
    static char buf[128] = "unknown";
#ifdef __FreeBSD__
    size_t n = sizeof buf;
    sysctlbyname("hw.model", buf, &n, NULL, 0);
#else
    FILE *f = fopen("/proc/cpuinfo", "r");
    char line[256];
    while (f && fgets(line, sizeof line, f))
        if (!strncmp(line, "model name", 10)) {
            char *v = strchr(line, ':');
            if (v) { snprintf(buf, sizeof buf, "%s", v + 2); buf[strcspn(buf, "\n")] = 0; }
            break;
        }
    if (f) fclose(f);
#endif
    return buf;
}

uint32_t hal_mem_kb(void) {
    long pages = sysconf(_SC_PHYS_PAGES), size = sysconf(_SC_PAGESIZE);
    return pages > 0 ? (uint32_t)((unsigned long long)pages * size / 1024) : 0;
}

int hal_cols(void) { struct winsize w; return ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_col ? w.ws_col : 80; }
int hal_rows(void) { struct winsize w; return ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_row ? w.ws_row : 24; }

const char *hal_bundle(size_t *len) { *len = 0; return NULL; }
void hal_link_puts(const char *s) { (void)s; }   /* no serial link: pkg uses the network */

/* ---------- storage: one file per key in ~/.yadwos ---------- */
static const char *store_path(const char *key) {
    static char p[512];
    const char *home = getenv("HOME");
    snprintf(p, sizeof p, "%s/.yadwos", home ? home : ".");
    mkdir(p, 0700);
    snprintf(p + strlen(p), sizeof p - strlen(p), "/%s", key);
    return p;
}
int hal_store_save(const char *key, const void *data, size_t len) {
    FILE *f = fopen(store_path(key), "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, len, f) == len;
    return fclose(f) == 0 && ok ? 0 : -1;
}
int hal_store_load(const char *key, void *buf, size_t max) {
    FILE *f = fopen(store_path(key), "rb");
    if (!f) return errno == ENOENT ? -2 : -1;
    size_t n = fread(buf, 1, max, f);
    fclose(f);
    return (int)n;
}

/* ---------- network ---------- */
static int safe_url(const char *u) {             /* the URL goes into a shell command */
    if (strncmp(u, "http://", 7) && strncmp(u, "https://", 8)) return 0;
    for (; *u; u++) if (strchr("'\"`$\\;|&<>(){} \t\n", *u)) return 0;
    return 1;
}
int hal_net_get(const char *url, char *buf, size_t max) {
    if (!safe_url(url)) return -2;
    char cmd[1024];
    snprintf(cmd, sizeof cmd,
             "if command -v fetch >/dev/null; then fetch -q -T 15 -o - '%s'; "
             "else curl -sfL -m 15 '%s'; fi 2>/dev/null", url, url);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    size_t n = fread(buf, 1, max, p);
    int st = pclose(p);
    if (st != 0 && n == 0) return -404;
    return (int)n;
}

void hal_net_ping(const char *host, int count) {
    for (const char *h = host; *h; h++)
        if (!(*h == '.' || *h == '-' || *h == ':' || (*h >= '0' && *h <= '9') ||
              (*h >= 'a' && *h <= 'z') || (*h >= 'A' && *h <= 'Z'))) { kputs("ping: bad host name\n"); return; }
    char cmd[300];
    snprintf(cmd, sizeof cmd, "ping -c %d %s", count, host);
    restore();
    system(cmd);
    raw_mode();
}

/* ---------- the system's own programs and packages ---------- */
static int run_cooked(const char *cmd) {
    restore();                                   /* normal terminal for the program */
    int st = system(cmd);
    raw_mode();
    return st < 0 ? 1 : WEXITSTATUS(st);
}

static int sys_has(const char *name) {
    if (strchr(name, '\'')) return 0;
    char check[300];
    snprintf(check, sizeof check, "command -v -- '%s' >/dev/null 2>&1", name);
    return system(check) == 0;
}

int hal_system(const char *name, const char *line) {
    if (!sys_has(name)) return -1;
    return run_cooked(line);
}

int hal_sys_pkg(const char *name) {
    if (access("/usr/sbin/pkg", X_OK)) return -1;   /* FreeBSD-style package manager only */
    char cmd[300];
    kprintf("'%s' is not a yadwOS app: installing it from the system packages.\n", name);
    if (geteuid() == 0) snprintf(cmd, sizeof cmd, "pkg install -y '%s'", name);
    else snprintf(cmd, sizeof cmd, "su root -c \"pkg install -y '%s'\"", name);
    return run_cooked(cmd);
}

void hal_wifi_cmd(char *args) {
    (void)args;
    kputs("Wi-Fi is handled by the system here. Check the connection with: ping example.com\n");
}

int main(int argc, char **argv) {
    hal_start();
    fs_init();
    if (argc > 2 && !strcmp(argv[1], "-c")) {      /* yadwsh -c "command": run one command and exit */
        char first[32];
        size_t n = strcspn(argv[2], " ");
        if (n < sizeof first) {                     /* a yadwOS app that isn't installed yet: get it */
            memcpy(first, argv[2], n);
            first[n] = 0;
            if (fs_flags(first) < 0 && !shell_has_cmd(first) && !sys_has(first)) {
                char get[64];
                snprintf(get, sizeof get, "pkg install %s", first);
                shell_exec(get);
            }
        }
        shell_exec(argv[2]);
        fflush(stdout);
        return 0;
    }
    os_main();
    return 0;
}
