#include <am.h>
#include <nemu.h>
#include <stdio.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)
void __am_gpu_init();
void __am_gpu_config(AM_GPU_CONFIG_T *cfg);
void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl);
void __am_gpu_status(AM_GPU_STATUS_T *status);

void __am_gpu_init() {
  AM_GPU_CONFIG_T config;
  __am_gpu_config(&config);  // 调用配置函数获取屏幕信息
  int w = config.width;      // 正确的宽度
  int h = config.height;     // 正确的高度
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  for (int i = 0; i < w * h; i++) {
    fb[i] = i;  // 每个像素一个独特的颜色值
  }
  outl(SYNC_ADDR, 1);  // 触发屏幕同步
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  uint32_t vga_info = inl(VGACTL_ADDR);
  uint16_t width = vga_info >> 16;
  uint16_t height = vga_info & 0xFFFF;
  cfg->width = width;
  cfg->height = height;
  cfg->present = true;
  cfg->has_accel = false;
  cfg->vmemsz = width * height * sizeof(uint32_t);
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  if (!ctl->pixels || ctl->w == 0 || ctl->h == 0) return;
  
  uint32_t *fb = (uint32_t *)FB_ADDR;
  uint32_t *pixels = (uint32_t *)ctl->pixels;
  
  AM_GPU_CONFIG_T cfg;
  __am_gpu_config(&cfg);
  
  for (int y = 0; y < ctl->h; y++) {
    for (int x = 0; x < ctl->w; x++) {
      int sx = ctl->x + x;
      int sy = ctl->y + y;
      if (sx < cfg.width && sy < cfg.height) {
        fb[sy * cfg.width + sx] = pixels[y * ctl->w + x];
      }
    }
  }
  printf("[AM] FBDRAW: Drawn rectangle at (%d, %d) of size %dx%d\n", ctl->x, ctl->y, ctl->w, ctl->h);
  if (ctl->sync) {
    printf("[AM] Before sync: Writing 1 to SYNC_ADDR=0x%x\n", SYNC_ADDR);
    outl(SYNC_ADDR, 1);  // 触发同步
    printf("[AM] After sync: Reading back value: 0x%x\n", inl(SYNC_ADDR));
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
