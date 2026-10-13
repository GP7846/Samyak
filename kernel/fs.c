#include <stdint.h>
#include "fs.h"
#include "../drivers/virtio_blk.h"
#include "../hal/hal_uart.h"

static fs_super_t   g_super;
static fs_dirent_t  g_dirents[FS_MAX_FILES];
static int          g_mounted = 0;

/* Open file handles */
typedef struct {
    int      used;
    int      dirent_idx;
    uint32_t cursor;
} fs_fd_t;
static fs_fd_t g_fds[8];

static int name_eq(const char *a, const char *b)
{
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == 0 && *b == 0);
}

static void name_copy(char *dst, const char *src, uint32_t max)
{
    uint32_t i = 0;
    while (i < max - 1 && src[i] != 0) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
    while (i < max) dst[i++] = 0;
}

int fs_format(void)
{
    uint8_t sector[512];

    for (int i = 0; i < 512; i++) sector[i] = 0;

    fs_super_t *s = (fs_super_t *)sector;
    s->magic       = FS_MAGIC;
    s->version     = 1;
    s->n_files     = 0;
    s->dir_sector  = 1;
    s->data_start  = 2;

    if (virtio_blk_write(0, sector) != 0) return -1;

    /* Zero directory sector */
    for (int i = 0; i < 512; i++) sector[i] = 0;
    if (virtio_blk_write(1, sector) != 0) return -1;

    return 0;
}

int fs_mount(void)
{
    uint8_t sector[512];
    if (virtio_blk_read(0, sector) != 0) return -1;

    fs_super_t *s = (fs_super_t *)sector;
    if (s->magic != FS_MAGIC) return -1;
    if (s->version != 1) return -1;

    g_super = *s;

    if (virtio_blk_read(g_super.dir_sector, sector) != 0) return -1;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        g_dirents[i] = ((fs_dirent_t *)sector)[i];
    }

    for (int i = 0; i < 8; i++) g_fds[i].used = 0;
    g_mounted = 1;
    return 0;
}

int fs_is_mounted(void) { return g_mounted; }

int fs_create(const char *name, const uint8_t *data, uint32_t len)
{
    if (!g_mounted) return -1;
    if (len > FS_FILE_MAX) return -1;

    /* Find free dirent */
    int idx = -1;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (g_dirents[i].flags == 0) { idx = i; break; }
    }
    if (idx < 0) return -1;

    /* Name length check */
    uint32_t n = 0;
    while (name[n] != 0 && n < FS_NAME_MAX) n++;
    if (n == 0 || n >= FS_NAME_MAX) return -1;

    name_copy(g_dirents[idx].name, name, FS_NAME_MAX);
    g_dirents[idx].start_sector = g_super.data_start + (uint32_t)idx;
    g_dirents[idx].size         = len;
    g_dirents[idx].flags        = 1;

    /* Write data sector */
    uint8_t sector[512];
    for (int i = 0; i < 512; i++) sector[i] = 0;
    for (uint32_t i = 0; i < len; i++) sector[i] = data[i];
    if (virtio_blk_write(g_dirents[idx].start_sector, sector) != 0) return -1;

    /* Update superblock */
    g_super.n_files++;
    uint8_t sb[512];
    for (int i = 0; i < 512; i++) sb[i] = 0;
    *(fs_super_t *)sb = g_super;
    if (virtio_blk_write(0, sb) != 0) return -1;

    /* Update directory */
    uint8_t db[512];
    for (int i = 0; i < 512; i++) db[i] = 0;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        ((fs_dirent_t *)db)[i] = g_dirents[i];
    }
    if (virtio_blk_write(g_super.dir_sector, db) != 0) return -1;

    return 0;
}

int fs_open(const char *name)
{
    if (!g_mounted) return -1;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (g_dirents[i].flags == 1 && name_eq(g_dirents[i].name, name)) {
            for (int f = 0; f < 8; f++) {
                if (!g_fds[f].used) {
                    g_fds[f].used = 1;
                    g_fds[f].dirent_idx = i;
                    g_fds[f].cursor = 0;
                    return f;
                }
            }
            return -1;
        }
    }
    return -1;
}

int fs_read(int fd, uint8_t *buf, uint32_t maxlen)
{
    if (!g_mounted) return -1;
    if (fd < 0 || fd >= 8 || !g_fds[fd].used) return -1;

    fs_dirent_t *d = &g_dirents[g_fds[fd].dirent_idx];
    if (d->flags != 1) return -1;

    uint32_t remaining = d->size - g_fds[fd].cursor;
    uint32_t to_read = (maxlen < remaining) ? maxlen : remaining;
    if (to_read == 0) return 0;

    uint8_t sector[512];
    if (virtio_blk_read(d->start_sector, sector) != 0) return -1;

    for (uint32_t i = 0; i < to_read; i++) {
        buf[i] = sector[g_fds[fd].cursor + i];
    }
    g_fds[fd].cursor += to_read;
    return (int)to_read;
}

int fs_close(int fd)
{
    if (fd < 0 || fd >= 8) return -1;
    g_fds[fd].used = 0;
    return 0;
}

void fs_list(void)
{
    if (!g_mounted) { hal_uart_puts("fs not mounted\n"); return; }
    hal_uart_puts("fs files:\n");
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (g_dirents[i].flags == 1) {
            hal_uart_puts("  ");
            hal_uart_puts(g_dirents[i].name);
            hal_uart_puts(" (");
            hal_uart_puthex(g_dirents[i].size);
            hal_uart_puts(" bytes)\n");
        }
    }
}
