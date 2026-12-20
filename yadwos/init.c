/* yadwOS init: the first thing that runs on top of the JNU kernel. */
#include "yadwos.h"

void os_main(void) {
    kputs("\033[1;36m");
    kputs(" \\\\    //\n");
    kputs("  \\\\  //    yadwOS\n");
    kputs("   \\\\//\n");
    kputs("    ||\n");
    kputs("    ||\033[0m\n\n");
    kprintf("yadwOS %s on JNU %s. Type 'help' to get started.\n\n", YADWOS_VERSION, JNU_VERSION);
    shell_run();
}
