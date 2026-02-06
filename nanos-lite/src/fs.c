#include <fs.h>

extern size_t events_read(void *buf, size_t offset, size_t len);
typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

typedef struct {
  char *name;
  size_t size;
  size_t disk_offset;
  size_t open_offset;
  ReadFn read;
  WriteFn write;
} Finfo;

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB};

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  [FD_STDIN]  = {"stdin", 0, 0, 0, invalid_read, invalid_write},
  [FD_STDOUT] = {"stdout", 0, 0, 0,invalid_read, serial_write},
  [FD_STDERR] = {"stderr", 0, 0, 0,invalid_read, serial_write},
  {"/dev/events",0 ,0 ,0 ,events_read, invalid_write},
  {"/proc/dispinfo", 0, 0, 0, dispinfo_read, invalid_write},
  {"/dev/fb", 0, 0, 0, invalid_read, fb_write},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

const char *fs_fd_name(int fd) {
  if (fd < 0 || fd >= NR_FILES) return NULL;
  return file_table[fd].name;
}

void init_fs() {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);

  for (int i = 0; i < NR_FILES; i++) {
    if (strcmp(file_table[i].name, "/dev/fb") == 0) {
      file_table[i].size = cfg.width * cfg.height * sizeof(uint32_t);
    }
  }
}

int fs_open(const char *pathname, int flags, int mode) {
  for (int i = 0; i < NR_FILES; i++) {
    if (strcmp(file_table[i].name, pathname) == 0) {
      file_table[i].open_offset = 0;
      return i;
    }
  }
  panic("File not found: %s", pathname);
}

size_t fs_read(int fd, void *buf, size_t len) {
  Finfo *f = &file_table[fd];

  //设备文件
  if (f->read != NULL) {
    size_t ret = f->read(buf, f->open_offset, len);
    f->open_offset += ret;
    return ret;
  }

  //普通文件
  size_t remain = f->size - f->open_offset;
  size_t read_len = len < remain ? len : remain;

  ramdisk_read(
    buf,
    f->disk_offset + f->open_offset,
    read_len
  );

  f->open_offset += read_len;
  return read_len;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  Finfo *f = &file_table[fd];

  // 设备文件（如 stdout）
  if (f->write) {
    size_t ret = f->write(buf, f->open_offset, len);
    return ret;
  }

  // 普通文件（ramdisk）
  size_t remain = f->size - f->open_offset;
  size_t write_len = len < remain ? len : remain;

  ramdisk_write(
    buf,
    f->disk_offset + f->open_offset,
    write_len
  );

  f->open_offset += write_len;
  return write_len;
}


size_t fs_lseek(int fd, size_t offset, int whence) {
  // Log("fs_lseek: fd=%d offset=%d whence=%d", fd, offset, whence);

  if (fd <= 2) {
    Log("ignore lseek %s", file_table[fd].name);
    return 0;
  }

  Finfo *f = &file_table[fd];
  size_t new_offset;

  switch (whence) {
    case SEEK_SET:
      new_offset = offset;
      break;
    case SEEK_CUR:
      new_offset = f->open_offset + offset;
      break;
    case SEEK_END:
      new_offset = f->size + offset;
      break;
    default:
      return -1;
  }

  if (new_offset < 0 || new_offset > f->size) {
    return -1;
  }

  f->open_offset = new_offset;
  return new_offset;
}


int fs_close(int fd) {
  return 0;
}
