#include <stdio.h>
#include <sys/time.h>

int main() {
  struct timeval last, now;

  gettimeofday(&last, NULL);

  while (1) {
    gettimeofday(&now, NULL);

    long diff_us =
      (now.tv_sec - last.tv_sec) * 1000000L +
      (now.tv_usec - last.tv_usec);

    if (diff_us >= 500000) {  // 0.5 秒
      printf("0.5 second passed\n");
      last = now;
    }
  }

  return 0;
}
