#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <assert.h>

static struct timeval boot_time;
static int evtdev = -1;
static int fbdev = -1;
static int screen_w = 0, screen_h = 0;//屏幕宽高
static int canvas_w=0,canvas_h=0;//画布宽高
static int canvas_x=0,canvas_y=0;//画布左上角坐标

uint32_t NDL_GetTicks() {
  struct timeval now;
  gettimeofday(&now, NULL);

  uint64_t ms =
    (now.tv_sec - boot_time.tv_sec) * 1000 +
    (now.tv_usec - boot_time.tv_usec) / 1000;

  return (uint32_t)ms;
}


int NDL_PollEvent(char *buf, int len) {
  if (evtdev < 0) {
    return 0;
  }
  int n = read(evtdev, buf, len);
  if (n <= 0) {
    return 0;
  }
  return n;
}

void NDL_OpenCanvas(int *w, int *h) {
  int fd = open("/proc/dispinfo", O_RDONLY);
  assert(fd >= 0);

  char buf[128];
  int n = read(fd, buf, sizeof(buf) - 1);
  buf[n] = '\0';
  close(fd);

  sscanf(buf, "WIDTH:%d\nHEIGHT:%d\n", &screen_w, &screen_h);

  printf("Screen size: %d x %d\n", screen_w, screen_h);

  if (*w == 0 || *h == 0) {
    *w = screen_w;
    *h = screen_h;
  }

  assert(*w <= screen_w && *h <= screen_h);
  canvas_w = *w;
  canvas_h = *h;
  canvas_x=(screen_w - canvas_w) / 2;
  canvas_y=(screen_h - canvas_h) / 2;
}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
  int fd = open("/dev/fb", 0, 0);
  for (int i = 0; i < h && y + i < canvas_h; ++i) {
    lseek(fd, ((y + canvas_y + i) * screen_w + (x + canvas_x)) * 4, SEEK_SET);
    write(fd, pixels + i * w, 4 * (w < canvas_w - x ? w : canvas_w - x));
  }
  assert(close(fd) == 0);
}

void NDL_OpenAudio(int freq, int channels, int samples) {
}

void NDL_CloseAudio() {
}

int NDL_PlayAudio(void *buf, int len) {
  return 0;
}

int NDL_QueryAudio() {
  return 0;
}

int NDL_Init(uint32_t flags) {
  const char *nwm = getenv("NWM_APP");

  if (nwm) {
    // NWM 模式：fd 已经约定好了
    evtdev = 3;
  } else {
    // 非 NWM：自己打开
    evtdev = open("/dev/events", 0);
  }

  return 0;
}

void NDL_Quit() {
}
