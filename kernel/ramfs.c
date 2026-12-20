/* ramfs: a flat filesystem in one fixed RAM arena. No malloc.
 * Files are packed back to back; deleting a file slides the rest down.
 * If the board has storage (hal_store_*), every change is saved and loaded at boot. */
#include "jnu.h"

static struct { char name[FS_NAME_LEN]; uint32_t off, len; uint8_t flags, used; } files[FS_MAX_FILES];
static char arena[FS_ARENA];
static uint32_t arena_used;
static int persistent, loading;

#define FS_MAGIC (0x4A4E5546u + FS_ARENA + sizeof files)   /* changes if the layout changes */

static void save(void) {
    if (!persistent || loading) return;
    uint32_t hdr[2] = { FS_MAGIC, arena_used };
    if (hal_store_save("fs_tab", files, sizeof files) < 0 ||
        hal_store_save("fs_data", arena, arena_used ? arena_used : 1) < 0 ||
        hal_store_save("fs_hdr", hdr, sizeof hdr) < 0)
        kputs("\033[1;31mfs: could not save to flash\033[0m\n");
}

static int load(void) {
    uint32_t hdr[2];
    if (hal_store_load("fs_hdr", hdr, sizeof hdr) != sizeof hdr) return 0;
    if (hdr[0] != FS_MAGIC || hdr[1] > FS_ARENA) return 0;
    if (hal_store_load("fs_tab", files, sizeof files) != (int)sizeof files) return 0;
    if (hdr[1] && hal_store_load("fs_data", arena, FS_ARENA) != (int)hdr[1]) return 0;
    arena_used = hdr[1];
    return 1;
}

static int find(const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (files[i].used && kstreq(files[i].name, name)) return i;
    return -1;
}

int fs_rm(const char *name) {
    int i = find(name);
    if (i < 0) return -1;
    uint32_t off = files[i].off, sz = files[i].len + 1;
    kmemmove(arena + off, arena + off + sz, arena_used - off - sz);
    arena_used -= sz;
    for (int j = 0; j < FS_MAX_FILES; j++)
        if (files[j].used && files[j].off > off) files[j].off -= sz;
    files[i].used = 0;
    save();
    return 0;
}

int fs_write(const char *name, const char *data, size_t len, int flags) {
    int existed = find(name) >= 0;
    uint32_t old = existed ? files[find(name)].len + 1 : 0;
    if (arena_used - old + len + 1 > FS_ARENA) return -2;          /* no space */
    if (existed) { loading++; fs_rm(name); loading--; }
    int i;
    for (i = 0; i < FS_MAX_FILES && files[i].used; i++) ;
    if (i == FS_MAX_FILES) return -1;                               /* too many files */
    kstrlcpy(files[i].name, name, FS_NAME_LEN);
    files[i].off = arena_used;
    files[i].len = len;
    files[i].flags = flags;
    files[i].used = 1;
    kmemmove(arena + arena_used, data, len);
    arena[arena_used + len] = 0;
    arena_used += len + 1;
    save();
    return 0;
}

const char *fs_read(const char *name) { int i = find(name); return i < 0 ? 0 : arena + files[i].off; }
int fs_flags(const char *name) { int i = find(name); return i < 0 ? -1 : files[i].flags; }
uint32_t fs_free(void) { return FS_ARENA - arena_used; }

void fs_ls(void) {
    int n = 0;
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (files[i].used) {
            kprintf("  %16s %5u B%s\n", files[i].name, files[i].len,
                    files[i].flags & FS_APP ? "  \033[1;32mapp\033[0m" : "");
            n++;
        }
    if (!n) kputs("  (empty)\n");
    kprintf("  %u B free%s\n", fs_free(), persistent ? ", saved to flash" : " (RAM only: lost on reboot)");
}

static void put(const char *name, const char *text) { fs_write(name, text, kstrlen(text), 0); }

static void defaults(void) {
    put("readme.txt", "JNU - Jadwiga is Not Unix. A kernel, not a cwernel. Type 'help'.");
    put("motd", "Mega lightweight, mega awesome.");
}

void fs_wipe(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) files[i].used = 0;
    arena_used = 0;
    loading++; defaults(); loading--;
    save();
}

void fs_init(void) {
    uint32_t probe[2];
    persistent = hal_store_load("fs_hdr", probe, sizeof probe) != -1;   /* -1: no storage at all */
    loading = 1;
    int ok = persistent && load();
    if (!ok) {
        for (int i = 0; i < FS_MAX_FILES; i++) files[i].used = 0;
        arena_used = 0;
        defaults();
    }
    loading = 0;
    if (!ok) save();
}
