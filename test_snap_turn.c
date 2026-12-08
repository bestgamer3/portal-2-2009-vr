#include <assert.h>
#include <math.h>
#include <stdio.h>
static float absf(float f){return fabsf(f);}
static float wrap(float f){while(f>180)f-=360;while(f< -180)f+=360;return f;}
static float cosine(float a){return cosf(a*0.0174532925199433f);}
static float sine(float a){return sinf(a*0.0174532925199433f);}
#include "snap_turn.h"
int main(void){
 int types[5]={2,3,3,1,0},a=0,i;float axes[5][2]={{0}};
 unsigned m=snap_axis_mask(types,-1);assert(m==9);assert(snap_axis_mask(types,4)==16);
 axes[1][0]=1;assert(snap_axes_step(1,axes,m,.55f,&a,&i)==0&&a);
 axes[3][0]=.6f;assert(snap_axes_step(1,axes,m,.55f,&a,&i)==-1&&i==3&&!a);
 assert(!snap_axes_step(1,axes,m,.55f,&a,&i));axes[3][0]=.2f;assert(!snap_axes_step(1,axes,m,.55f,&a,&i)&&a);
 axes[0][0]=-.6f;assert(snap_axes_step(1,axes,m,.55f,&a,&i)==1&&i==0);
 assert(!snap_axes_step(0,axes,m,.55f,&a,&i)&&!a);
 assert(!snap_axes_step(1,axes,m,.55f,&a,&i)&&!a);
 axes[0][0]=NAN;assert(!snap_axes_step(1,axes,m,.55f,&a,&i)&&!a);
 assert(snap_heading(170,45)==-145);assert(snap_heading(0,45)==45);assert(snap_heading(90,45)==135);
 float x=0,y=1;snap_move_basis(45,&x,&y);assert(x<-.7f&&y>.7f);
 x=0;y=1;snap_move_basis(-90,&x,&y);assert(x>.99f&&fabsf(y)<.001f);
 x=1;y=0;snap_move_basis(90,&x,&y);assert(y>.99f&&fabsf(x)<.001f);
 int missing[5]={-1,-1,-1,-1,-1};assert(snap_axis_mask(missing,-1)==1);
 puts("Snap: axis selection, trigger exclusion, neutral gating, invalid state, heading and movement: PASS");
}
