#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>

static struct timeval boot_time;
static int evtdev = -1;
static int fbdev = -1;
static int screen_w = 0, screen_h = 0;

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
  if (getenv("NWM_APP")) {
    int fbctl = 4;
    fbdev = 5;
    screen_w = *w; screen_h = *h;
    char buf[64];
    int len = sprintf(buf, "%d %d", screen_w, screen_h);
    // let NWM resize the window and create the frame buffer
    write(fbctl, buf, len);
    while (1) {
      // 3 = evtdev
      int nread = read(3, buf, sizeof(buf) - 1);
      if (nread <= 0) continue;
      buf[nread] = '\0';
      if (strcmp(buf, "mmap ok") == 0) break;
    }
    close(fbctl);
  }
}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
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
    printf("2222\n");
    evtdev = open("/dev/events", 0);
    printf("evtdev = %d\n", evtdev);
  }

  return 0;
}

void NDL_Quit() {
}
