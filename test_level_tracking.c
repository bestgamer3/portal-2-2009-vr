#include <math.h>
#include <assert.h>
#include <stdio.h>
static float root(float x){return sqrtf(x);}
static float angle(float y,float x){return atan2f(y,x)*57.29577951308232f;}
static float wrap(float x){while(x>180)x-=360;while(x< -180)x+=360;return x;}
#include "level_tracking.h"
static void eq(float a,float b){assert(fabsf(wrap(a-b))<0.01f);}
static void pose(float yaw,float pitch,float roll,float m[3][4]){
 float d=0.0174532925199433f,c=cosf(yaw*d),s=sinf(yaw*d),p=cosf(pitch*d),q=sinf(pitch*d),r=cosf(roll*d),t=sinf(roll*d);
 /* R_y(yaw) R_x(-pitch) R_z(-roll) */
 m[0][0]=c*r+s*q*t;m[0][1]=c*t-s*q*r;m[0][2]=s*p;
 m[1][0]=-p*t;m[1][1]=p*r;m[1][2]=q;
 m[2][0]=-s*r+c*q*t;m[2][1]=-s*t-c*q*r;m[2][2]=c*p;
}
int main(void){float m[3][4]={{0}},a[3];
 pose(40,0,0,m);level_head_angles(m,40,0,1,a);eq(a[0],0);eq(a[1],0);eq(a[2],0);
 pose(80,25,35,m);level_head_angles(m,40,0,1,a);eq(a[0],25);eq(a[1],40);eq(a[2],0);
 level_head_angles(m,40,0,0,a);eq(a[2],35);
 pose(-170,-35,-20,m);level_head_angles(m,170,0,1,a);eq(a[0],-35);eq(a[1],20);eq(a[2],0);
 pose(100,90,10,m);level_head_angles(m,40,22,1,a);eq(a[0],90);eq(a[1],22);eq(a[2],0);
 float o[3]={0,0,0},near[3]={2,1,1},far[3]={3,3,3},bad[3]={NAN,0,0};assert(camera_origin_matches(o,near));assert(!camera_origin_matches(o,far));assert(!camera_origin_matches(o,bad));
 puts("Level tracking: yaw-only recenter, physical pitch, optional roll, wrap, vertical fallback, camera origin guard: PASS");
}
