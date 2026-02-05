#include <common.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
# define MULTIPROGRAM_YIELD() yield()
#else
# define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) \
  [AM_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [AM_KEY_NONE] = "NONE",
  AM_KEYS(NAME)
};


static int screen_w = 0;
static int screen_h = 0;

size_t serial_write(const void *buf, size_t offset, size_t len) {
  const char *p = (const char *)buf;
  for (size_t i = 0; i < len; i++) {
    putch(p[i]);
  }
  return len;
}


size_t events_read(void *buf, size_t offset, size_t len) {
  AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);

  if (ev.keycode == AM_KEY_NONE) {
    return 0;  // 没有事件
  }

  const char *name = keyname[ev.keycode];
  if (name == NULL) {
    name = "UNKNOWN";
  }

  // kd / ku
  const char *type = ev.keydown ? "kd" : "ku";

  // 生成字符串
  int n = snprintf((char *)buf, len, "%s %s", type, name);
  if (n < 0) return 0;

  // 防止越界
  if ((size_t)n > len) {
    n = len;
  }

  return n;
}

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);

  char info[64];
  int n = snprintf(info, sizeof(info),
                   "WIDTH:%d\nHEIGHT:%d\n",
                   cfg.width, cfg.height);

  if (offset >= n) return 0;
  if (offset + len > n) len = n - offset;

  memcpy(buf, info + offset, len);
  return len;
}

#include <amdev.h>


size_t fb_write(const void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T ev = io_read(AM_GPU_CONFIG);
  int width = ev.width;
 
  offset /= 4;
  len /= 4;
 
  int y = offset / width;
  int x = offset - y * width;
 
  io_write(AM_GPU_FBDRAW, x, y, (void *)buf, len, 1, true);
 
  return len;
}

void init_device() {
  Log("Initializing devices...");
  ioe_init();

  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  screen_w = cfg.width;
  screen_h = cfg.height;
}
