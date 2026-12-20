#include "jnu.h"

void jnu_main(void) {
    hal_clear();
    kputs("\033[1;33m");
    kputs("     _ _   _ _   _\n");
    kputs("    | | \\ | | | | |\n");
    kputs(" _  | |  \\| | | | |\n");
    kputs("| |_| | |\\  | |_| |\n");
    kputs(" \\___/|_| \\_|\\___/   Jadwiga is Not Unix\n\n\033[0m");
    kprintf("JNU %s na %s, %u KB RAM. Wpisz 'help'.\n\n", JNU_VERSION, hal_arch(), hal_mem_kb());
    fs_init();
    shell_run();
}
