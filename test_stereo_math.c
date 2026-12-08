#include <math.h>
#include <assert.h>
#include <stdio.h>
#include "stereo_math.h"
static void eq(float a,float b){assert(fabsf(a-b)<0.0001f);}
int main(void){
 const float id[3][3]={{1,0,0},{0,1,0},{0,0,1}},yaw90[3][3]={{0,-1,0},{1,0,0},{0,0,1}},roll90[3][3]={{1,0,0},{0,0,-1},{0,1,0}};
 const float l[3]={-0.032f,0,0},r[3]={0.032f,0,0},t[3]={0,0.02f,-0.01f};float a[3],b[3];
 stereo_offset(id,l,39,a);stereo_offset(id,r,39,b);eq(a[0],0);eq(a[1],1.248f);eq(b[1],-1.248f);eq(a[1]-b[1],2.496f);
 stereo_offset(yaw90,l,39,a);eq(a[0],-1.248f);eq(a[1],0);
 stereo_offset(roll90,l,39,a);eq(a[2],1.248f);eq(a[1],0);
 stereo_offset(id,t,39,a);eq(a[0],0.39f);eq(a[2],0.78f);
 puts("PASS: eye separation, left/right signs, rotated and tilted camera basis, forward and vertical offsets");return 0;
}
