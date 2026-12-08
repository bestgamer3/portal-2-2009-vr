#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "head_smoothing.h"
int main(void){
 HeadFilter f={0},g={0};head_reset(&f,0,0);head_reset(&g,0,0);
 head_update(&f,90,30,10,18);assert(f.yaw>0&&f.yaw<90);assert(f.pitch>0&&f.pitch<30);
 for(int i=0;i<9;i++)head_update(&f,90,30,10,18);
 for(int i=0;i<4;i++)head_update(&g,90,30,25,18);
 assert(fabsf(f.yaw-g.yaw)<0.03f);assert(fabsf(f.pitch-g.pitch)<0.03f);
 head_reset(&f,179,0);head_update(&f,-179,0,10,18);assert(f.yaw>179||f.yaw<-179);
 head_reset(&f,0,0);head_update(&f,90,30,0,18);assert(f.yaw==0&&f.pitch==0);
 head_update(&f,90,30,10,0);assert(f.yaw==90&&f.pitch==30);
 head_reset(&f,0,0);head_update(&f,100,50,300,18);assert(f.yaw==100&&f.pitch==50);
 head_reset(&f,0,0);assert(f.yaw==0&&f.pitch==0);
 f.ready=0;head_update(&f,20,10,10,18);assert(f.yaw==20&&f.pitch==10);
 puts("PASS: step response, frame-rate consistency, angle wrap, zero dt, bypass, long gap, reset and invalid-pose recovery");
 return 0;
}
