#include <am.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)
void __am_gpu_init();
void __am_gpu_config(AM_GPU_CONFIG_T *cfg);
void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl);
void __am_gpu_status(AM_GPU_STATUS_T *status);

void __am_gpu_init() {
  // // 获取屏幕大小
  // AM_GPU_CONFIG_T config;
  // __am_gpu_config(&config);  // 调用配置函数获取屏幕信息
  
  // int w = config.width;      // 正确的宽度
  // int h = config.height;     // 正确的高度
  
  // uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  
  // // 用渐变色填充整个屏幕
  // for (int i = 0; i < w * h; i++) {
  //   fb[i] = i;  // 每个像素一个独特的颜色值
  // }
  
  // outl(SYNC_ADDR, 1);  // 触发屏幕同步
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  // *cfg = (AM_GPU_CONFIG_T) {
  //   .present = true, .has_accel = false,
  //   .width = 0, .height = 0,
  //   .vmemsz = 0
  // };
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
  if (ctl->pixels == NULL || ctl->w == 0 || ctl->h == 0) {
    return;
  }
  // 计算帧缓冲区基地址
  uint32_t *fb = (uint32_t *)FB_ADDR;
  uint32_t screen_width, screen_height;
  
  // 先获取屏幕大小
  AM_GPU_CONFIG_T cfg;
  __am_gpu_config(&cfg);
  screen_width = cfg.width;
  screen_height = cfg.height;
  
  // 将像素数据复制到帧缓冲区
  uint32_t *pixels = (uint32_t *)ctl->pixels;
  
  for (int y = 0; y < ctl->h; y++) {
    for (int x = 0; x < ctl->w; x++) {
      int screen_x = ctl->x + x;
      int screen_y = ctl->y + y;
      
      // 边界检查
      if (screen_x >= 0 && screen_x < screen_width && 
          screen_y >= 0 && screen_y < screen_height) {
        int fb_index = screen_y * screen_width + screen_x;
        int pixels_index = y * ctl->w + x;
        fb[fb_index] = pixels[pixels_index];
      }
    }
  }
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
