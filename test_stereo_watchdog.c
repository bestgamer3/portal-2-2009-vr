#include <assert.h>
#include <stdio.h>
#include "stereo_watchdog.h"
int main(void){
 assert(!stereo_stall(1000,1000,1));
 assert(!stereo_stall(1149,1000,5));
 assert(stereo_stall(1150,1000,1));
 assert(stereo_stall(1005,1000,6));
 assert(!stereo_stall(20,0xfffffff0u,2));
 assert(stereo_stall(140,0xfffffff0u,2));
 puts("stereo watchdog tests passed");return 0;
}
