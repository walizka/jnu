#include "jnu.h"

void jnu_main(void) {
    hal_clear();
    kputs("\033[1;33m");
    kputs("     _ _   _ _   _\n");
    kputs("    | | \\ | | | | |\n");
    kputs(" _  | |  \\| | | | |\n");
    kputs("| |_| | |\\  | |_| |\n");
    kputs(" \\___/|_| \\_|\\___/\n\033[0m");
    kputs("Jadwiga is Not Unix\n\n");
    kprintf("JNU %s on %s, %u KB RAM.\nType 'help' to get started.\n\n", JNU_VERSION, hal_arch(), hal_mem_kb());
    fs_init();
    shell_run();
}
