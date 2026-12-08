#include <math.h>
#include <assert.h>
#include <stdio.h>
#include "gun_reach.h"
static void eq(float a,float b){assert(fabsf(a-b)<0.001f);}
int main(void){
 float base[3]={100,200,64},off[3]={20,-10,-12},f[3]={1,0,0},out[3];
 gun_visual_position(base,off,f,1,0,out);eq(out[0],120);eq(out[1],190);eq(out[2],52);
 gun_visual_position(base,off,f,.7f,3.12f,out);eq(out[0],110.88f);eq(out[1],193);eq(out[2],52);
 f[0]=0;f[1]=-1;gun_visual_position(base,off,f,.7f,3.12f,out);eq(out[0],114);eq(out[1],196.12f);eq(out[2],52);
 f[1]=0;f[2]=1;gun_visual_position(base,off,f,.7f,3.12f,out);eq(out[0],114);eq(out[1],193);eq(out[2],48.88f);
 puts("Gun reach, original mode, orientation-specific setback and height: PASS");
}
