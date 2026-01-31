#include <fs.h>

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
  [FD_STDOUT] = {"stdout", 0, 0, 0,invalid_read, invalid_write},
  [FD_STDERR] = {"stderr", 0, 0, 0,invalid_read, invalid_write},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))


void init_fs() {
  // TODO: initialize the size of /dev/fb
}

int fs_open(const char *pathname, int flags, int mode) {
  printf("00000000000000\n");
  int sum = NR_FILES;
  printf("00000000000000\n");
  for (int i = 0; i < sum; i++) {
    if (strcmp(file_table[i].name, pathname) == 0) {
      printf("66666666666\n");
      file_table[i].open_offset = 0;
      return i;
    }
  }
  printf("777777777777\n");
  panic("File not found: %s", pathname);
}

size_t fs_read(int fd, void *buf, size_t len) {
  Finfo *f = &file_table[fd];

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
      panic("Invalid whence: %d", whence);
  }

  if (new_offset > f->size) {
    panic("lseek out of file: %s", f->name);
  }

  f->open_offset = new_offset;
  return new_offset;
}


int fs_close(int fd) {
  return 0;
}
