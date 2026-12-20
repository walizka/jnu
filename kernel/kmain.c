#include "jnu.h"

void jnu_main(void) {
    hal_clear();
    kprintf("\033[1;33mJNU\033[0m kernel %s (%s), %u KB RAM\n", JNU_VERSION, hal_arch(), hal_mem_kb());
    fs_init();
    kputs("Starting the OS...\n\n");
    os_main();
    kputs("\nThe OS exited. Halting.\n");
    hal_halt();
}
