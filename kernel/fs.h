#ifndef KERNEL_FS_H
#define KERNEL_FS_H

#include <stdint.h>

#define FS_MAGIC       0x30534653UL   /* 'SFS0' */
#define FS_MAX_FILES   8
#define FS_NAME_MAX    40
#define FS_FILE_MAX    512

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t n_files;
    uint32_t dir_sector;
    uint32_t data_start;
    uint32_t reserved;
    uint8_t  pad[40];
} __attribute__((packed)) fs_super_t;

typedef struct {
    char     name[FS_NAME_MAX];
    uint32_t start_sector;
    uint32_t size;
    uint32_t flags;   /* 0 = free, 1 = used */
    uint8_t  pad[12];
} __attribute__((packed)) fs_dirent_t;

int      fs_format(void);
int      fs_mount(void);
int      fs_create(const char *name, const uint8_t *data, uint32_t len);
int      fs_open(const char *name);
int      fs_read(int fd, uint8_t *buf, uint32_t maxlen);
int      fs_close(int fd);
void     fs_list(void);
int      fs_is_mounted(void);

#endif
