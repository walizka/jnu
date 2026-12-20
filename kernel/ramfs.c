/* ramfs: a flat filesystem in RAM. ~4.5 KB, no malloc. */
#include "jnu.h"

static struct { char name[FS_NAME_LEN]; char data[FS_DATA_LEN]; int used; } files[FS_MAX_FILES];

static int find(const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (files[i].used && kstreq(files[i].name, name)) return i;
    return -1;
}

int fs_write(const char *name, const char *data) {
    int i = find(name);
    if (i < 0) for (i = 0; i < FS_MAX_FILES && files[i].used; i++) ;
    if (i == FS_MAX_FILES) return -1;
    files[i].used = 1;
    kstrlcpy(files[i].name, name, FS_NAME_LEN);
    kstrlcpy(files[i].data, data, FS_DATA_LEN);
    return 0;
}

const char *fs_read(const char *name) { int i = find(name); return i < 0 ? 0 : files[i].data; }

int fs_rm(const char *name) {
    int i = find(name);
    if (i < 0) return -1;
    files[i].used = 0;
    return 0;
}

void fs_ls(void) {
    int n = 0;
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (files[i].used) { kprintf("  %16s %3u B\n", files[i].name, (uint32_t)kstrlen(files[i].data)); n++; }
    if (!n) kputs("  (empty)\n");
}

void fs_init(void) {
    fs_write("readme.txt", "JNU - Jadwiga is Not Unix. A kernel, not a cwernel. Type 'help'.");
    fs_write("motd", "Mega lightweight, mega awesome.");
}
