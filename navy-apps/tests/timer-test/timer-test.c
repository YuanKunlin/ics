#include <stdio.h>
#include "../../libs/libndl/include/NDL.h"

int main() {
  NDL_Init(0);

  uint32_t last = 0;
  while (1) {
    uint32_t now = NDL_GetTicks();
    if (now - last >= 500) {
      printf("tick = %u ms\n", now);
      last = now;
    }
  }

  NDL_Quit();
  return 0;
}
