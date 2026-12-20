#include "jnu.h"

#define C_RESET  "\033[0m"
#define C_GREEN  "\033[1;32m"
#define C_YELLOW "\033[1;33m"
#define C_CYAN   "\033[1;36m"
#define C_RED    "\033[1;31m"

typedef void (*cmd_fn)(char *arg);
struct cmd { const char *name; const char *args; const char *help; cmd_fn fn; };

static const char *logo[] = {
    "     _ _   _ _   _ ",
    "    | | \\ | | | | |",
    " _  | |  \\| | | | |",
    "| |_| | |\\  | |_| |",
    " \\___/|_| \\_|\\___/ ",
};

static void uptime_str(void) {
    uint32_t s = hal_millis() / 1000;
    kprintf("%uh %um %us", s / 3600, (s / 60) % 60, s % 60);
}

static int need_arg(const char *arg, const char *usage) {
    if (*arg) return 1;
    kprintf("usage: %s\n", usage);
    return 0;
}

static void c_help(char *a);
static void c_about(char *a)  { (void)a; kputs("JNU - Jadwiga is Not Unix.\nA tiny, portable kernel. The next macOS. Seriously.\n"); }
static void c_uname(char *a)  { (void)a; kprintf("JNU %s %s\n", JNU_VERSION, hal_arch()); }
static void c_echo(char *a)   { kprintf("%s\n", a); }
static void c_clear(char *a)  { (void)a; hal_clear(); }
static void c_uptime(char *a) { (void)a; uptime_str(); kputs("\n"); }
static void c_mem(char *a)    { (void)a; kprintf("%u KB free\n", hal_mem_kb()); }
static void c_ls(char *a)     { (void)a; fs_ls(); }
static void c_pkg(char *a)    { pkg_cmd(a); }
static void c_run(char *a) {
    if (!need_arg(a, "run <file> [args]")) return;
    char *args = a;
    while (*args && *args != ' ') args++;
    if (*args) *args++ = 0;
    const char *src = fs_read(a);
    if (!src) { kprintf("run: %s: no such file\n", a); return; }
    script_run(src, args);
}
static void c_wipe(char *a) {
    (void)a;
    char yes[8];
    kputs("Delete ALL files and apps? Type yes: ");
    kreadline(yes, sizeof yes);
    if (kstreq(yes, "yes")) { fs_wipe(); kputs("Wiped.\n"); } else kputs("Cancelled.\n");
}
static void c_cwernel(char *a){ (void)a; kputs("no. it's a KERNEL. no oooo o\n"); }
static void c_reboot(char *a) { (void)a; kputs("Rebooting...\n"); hal_reboot(); }
static void c_halt(char *a)   { (void)a; kputs("System halted. Bye!\n"); hal_halt(); }

static void c_cat(char *a) {
    if (!need_arg(a, "cat <file>")) return;
    const char *d = fs_read(a);
    if (d) kprintf("%s\n", d); else kprintf("cat: %s: no such file\n", a);
}
static void c_rm(char *a) {
    if (!need_arg(a, "rm <file>")) return;
    if (fs_rm(a)) kprintf("rm: %s: no such file\n", a);
}
static void c_write(char *a) {
    char *sp = a;
    while (*sp && *sp != ' ') sp++;
    if (!*a || !*sp) { kputs("usage: write <file> <text>\n"); return; }
    *sp++ = 0;
    if (fs_write(a, sp, kstrlen(sp), 0)) kputs("write: disk full\n");
}

static void neofetch_info(int i) {
    switch (i) {
    case 0: kputs(C_GREEN "jadwiga@jnu" C_RESET); break;
    case 1: kprintf(C_CYAN "OS:" C_RESET "     JNU %s (%s)", JNU_VERSION, hal_arch()); break;
    case 2: kprintf(C_CYAN "CPU:" C_RESET "    %s", hal_cpu()); break;
    case 3: kprintf(C_CYAN "Memory:" C_RESET " %u KB", hal_mem_kb()); break;
    case 4: kputs(C_CYAN "Uptime:" C_RESET " "); uptime_str(); break;
    }
    kputs("\n");
}

static void c_neofetch(char *a) {
    (void)a;
    if (hal_cols() >= 60) {            /* wide screen: logo on the left */
        for (int i = 0; i < 5; i++) { kprintf(C_YELLOW "%s" C_RESET "  ", logo[i]); neofetch_info(i); }
    } else {                           /* narrow screen (e.g. M5Stick): logo on top */
        for (int i = 0; i < 5; i++) kprintf(C_YELLOW "%s" C_RESET "\n", logo[i]);
        for (int i = 0; i < 5; i++) neofetch_info(i);
    }
}

static const struct cmd cmds[] = {
    {"help",     "",              "show this list",         c_help},
    {"neofetch", "",              "system info",            c_neofetch},
    {"pkg",      "<cmd>",         "package manager",        c_pkg},
    {"ls",       "",              "list files",             c_ls},
    {"cat",      "<file>",        "print a file",           c_cat},
    {"write",    "<file> <text>", "write text to a file",   c_write},
    {"rm",       "<file>",        "delete a file",          c_rm},
    {"run",      "<file>",        "run a script",           c_run},
    {"wipe",     "",              "delete all files",       c_wipe},
    {"echo",     "<text>",        "print text",             c_echo},
    {"uptime",   "",              "time since boot",        c_uptime},
    {"mem",      "",              "free memory",            c_mem},
    {"uname",    "",              "version and arch",       c_uname},
    {"about",    "",              "what is JNU",            c_about},
    {"clear",    "",              "clear the screen",       c_clear},
    {"reboot",   "",              "restart",                c_reboot},
    {"halt",     "",              "stop the system",        c_halt},
    {"cwernel",  "",              "?",                      c_cwernel},
};
#define NCMDS (sizeof cmds / sizeof cmds[0])

static void c_help(char *a) {
    (void)a;
    int wide = hal_cols() >= 60;
    for (size_t i = 0; i < NCMDS; i++) {
        if (wide) kprintf("  " C_CYAN "%8s" C_RESET " %13s  %s\n", cmds[i].name, cmds[i].args, cmds[i].help);
        else      kprintf(C_CYAN "%8s" C_RESET " %s\n", cmds[i].name, cmds[i].help);
    }
    kputs("Apps: 'pkg list', then 'pkg install <name>'.\n");
    kputs("Up/Down: history, Ctrl+C: cancel, Ctrl+L: clear\n");
}

void shell_exec(char *line) {
    static char copy[128];               /* scripts call this with their own buffers */
    kstrlcpy(copy, line, sizeof copy);
    char *p = copy;
    while (*p == ' ') p++;
    if (!*p) return;
    char *arg = p;
    while (*arg && *arg != ' ') arg++;
    if (*arg) *arg++ = 0;
    while (*arg == ' ') arg++;

    for (size_t i = 0; i < NCMDS; i++)
        if (kstreq(p, cmds[i].name)) { cmds[i].fn(arg); return; }

    int fl = fs_flags(p);                /* installed app? */
    if (fl >= 0 && (fl & FS_APP)) {
        char name[FS_NAME_LEN], args[128];
        kstrlcpy(name, p, sizeof name);
        kstrlcpy(args, arg, sizeof args);
        script_run(fs_read(name), args);
        return;
    }
    kprintf(C_RED "%s" C_RESET ": command not found (try 'help')\n", p);
}

void shell_run(void) {
    static char line[128];
    for (;;) {
        kputs(C_GREEN "jadwiga@jnu" C_RESET ":~$ ");
        kreadline(line, sizeof line);
        shell_exec(line);
    }
}
