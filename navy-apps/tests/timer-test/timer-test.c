#include <sys/time.h>
#include <stdio.h>

int main() {
  struct timeval tv;
  while(1){
    gettimeofday(&tv, NULL);
    if(tv.tv_usec==0)printf("time = %ld.%06ld\n", tv.tv_sec, tv.tv_usec);
  }
  return 0;
}
