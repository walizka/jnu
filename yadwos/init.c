/* yadwOS init: the first thing that runs on top of the JNU kernel. */
#include "yadwos.h"

/* A live USB carries the package repository with it: install those apps at boot.
 * Format: "\001name\n" followed by the app's text, repeated. */
static void install_bundle(void) {
    size_t len;
    const char *b = hal_bundle(&len), *end = b + len;
    if (!b) return;
    int n = 0;
    while (b < end && *b == 1) {
        const char *name = ++b;
        while (b < end && *b != '\n') b++;
        char nm[32];
        size_t nl = (size_t)(b - name) < sizeof nm - 1 ? (size_t)(b - name) : sizeof nm - 1;
        for (size_t i = 0; i < nl; i++) nm[i] = name[i];
        nm[nl] = 0;
        const char *data = ++b;
        while (b < end && *b != 1) b++;
        if (fs_flags(nm) < 0 && fs_write(nm, data, b - data, FS_APP) == 0) n++;
    }
    if (n) kprintf("Installed %d apps from the boot drive. Type 'pkg installed' to see them.\n\n", n);
}

void os_main(void) {
    install_bundle();
    kputs("\033[1;36m");
    kputs(" \\\\    //\n");
    kputs("  \\\\  //    yadwOS\n");
    kputs("   \\\\//\n");
    kputs("    ||\n");
    kputs("    ||\033[0m\n\n");
    kprintf("yadwOS %s on JNU %s. Type 'help' to get started.\n\n", YADWOS_VERSION, JNU_VERSION);
    shell_run();
}
