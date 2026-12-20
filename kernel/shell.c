#include "jnu.h"

#define C_RESET  "\033[0m"
#define C_GREEN  "\033[1;32m"
#define C_YELLOW "\033[1;33m"
#define C_CYAN   "\033[1;36m"

typedef void (*cmd_fn)(char *arg);
struct cmd { const char *name; const char *help; cmd_fn fn; };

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

static void c_help(char *a);
static void c_about(char *a)  { (void)a; kputs("JNU - Jadwiga is Not Unix. Nastepny macOS. Serio.\n"); }
static void c_uname(char *a)  { (void)a; kprintf("JNU %s %s\n", JNU_VERSION, hal_arch()); }
static void c_echo(char *a)   { kprintf("%s\n", a); }
static void c_clear(char *a)  { (void)a; hal_clear(); }
static void c_uptime(char *a) { (void)a; uptime_str(); kputs("\n"); }
static void c_mem(char *a)    { (void)a; kprintf("%u KB\n", hal_mem_kb()); }
static void c_ls(char *a)     { (void)a; fs_ls(); }
static void c_cwernel(char *a){ (void)a; kputs("nie. to jest KERNEL. no oooo o\n"); }
static void c_reboot(char *a) { (void)a; kputs("Restart...\n"); hal_reboot(); }
static void c_halt(char *a)   { (void)a; kputs("Mozna wylaczyc komputer. Pa!\n"); hal_halt(); }

static void c_cat(char *a) {
    const char *d = fs_read(a);
    if (d) kprintf("%s\n", d); else kprintf("cat: %s: nie ma takiego pliku\n", a);
}
static void c_rm(char *a) { if (fs_rm(a)) kprintf("rm: %s: nie ma takiego pliku\n", a); }
static void c_write(char *a) {
    char *sp = a;
    while (*sp && *sp != ' ') sp++;
    if (!*a || !*sp) { kputs("uzycie: write <plik> <tekst>\n"); return; }
    *sp++ = 0;
    if (fs_write(a, sp)) kputs("write: dysk pelny\n");
}

static void neofetch_info(int i) {
    switch (i) {
    case 0: kputs(C_GREEN "jadwiga@jnu" C_RESET); break;
    case 1: kprintf(C_CYAN "OS:" C_RESET "     JNU %s (%s)", JNU_VERSION, hal_arch()); break;
    case 2: kprintf(C_CYAN "CPU:" C_RESET "    %s", hal_cpu()); break;
    case 3: kprintf(C_CYAN "Pamiec:" C_RESET " %u KB", hal_mem_kb()); break;
    case 4: kputs(C_CYAN "Uptime:" C_RESET " "); uptime_str(); break;
    }
    kputs("\n");
}

static void c_neofetch(char *a) {
    (void)a;
    if (hal_cols() >= 60) {            /* szeroki ekran: logo obok */
        for (int i = 0; i < 5; i++) { kprintf(C_YELLOW "%s" C_RESET "  ", logo[i]); neofetch_info(i); }
    } else {                           /* waski (np. M5Stick): logo nad */
        for (int i = 0; i < 5; i++) kprintf(C_YELLOW "%s" C_RESET "\n", logo[i]);
        for (int i = 0; i < 5; i++) neofetch_info(i);
    }
}

static const struct cmd cmds[] = {
    {"help",     "ta lista",               c_help},
    {"neofetch", "info o systemie",        c_neofetch},
    {"about",    "co to jest JNU",         c_about},
    {"uname",    "wersja i architektura",  c_uname},
    {"uptime",   "czas od startu",         c_uptime},
    {"mem",      "pamiec",                 c_mem},
    {"ls",       "lista plikow",           c_ls},
    {"cat",      "<plik> pokaz plik",      c_cat},
    {"write",    "<plik> <tekst> zapisz",  c_write},
    {"rm",       "<plik> usun",            c_rm},
    {"echo",     "<tekst>",                c_echo},
    {"clear",    "wyczysc ekran",          c_clear},
    {"cwernel",  "?",                      c_cwernel},
    {"reboot",   "restart",                c_reboot},
    {"halt",     "zatrzymaj",              c_halt},
};
#define NCMDS (sizeof cmds / sizeof cmds[0])

static void c_help(char *a) {
    (void)a;
    for (size_t i = 0; i < NCMDS; i++) kprintf("  %10s %s\n", cmds[i].name, cmds[i].help);
}

void shell_run(void) {
    static char line[128];
    for (;;) {
        kputs(C_GREEN "jadwiga@jnu" C_RESET ":~$ ");
        kreadline(line, sizeof line);
        char *p = line;
        while (*p == ' ') p++;
        if (!*p) continue;
        char *arg = p;
        while (*arg && *arg != ' ') arg++;
        if (*arg) *arg++ = 0;
        while (*arg == ' ') arg++;

        size_t i;
        for (i = 0; i < NCMDS; i++)
            if (kstreq(p, cmds[i].name)) { cmds[i].fn(arg); break; }
        if (i == NCMDS) kprintf("nie znam: %s (wpisz 'help')\n", p);
    }
}
