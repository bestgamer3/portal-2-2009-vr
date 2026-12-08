#include <math.h>
#include <assert.h>
#include <stdio.h>
static float root(float v){return sqrtf(v);}
#include "pose6.h"
static void eq(float a,float b){assert(fabsf(a-b)<0.001f);}
int main(void){
 float ref[3][4]={{1,0,0,1},{0,1,0,2},{0,0,1,3}},p[3][4]={{1,0,0,1},{0,1,0,2},{0,0,1,3}},r[3][3],out[3];
 pose_relative(ref,p,r);for(int i=0;i<3;i++)for(int j=0;j<3;j++)eq(r[i][j],i==j?1:0);
 p[0][3]+=0.1f;pose_translation(ref,p,1,0,39,0.65f,out);eq(out[0],0);eq(out[1],-3.9f);eq(out[2],0);
 pose_translation(ref,p,0,1,39,0.65f,out);eq(out[0],3.9f);eq(out[1],0);
 p[0][3]=1;p[1][3]=2.2f;p[2][3]=2.9f;pose_translation(ref,p,1,0,39,0.65f,out);eq(out[0],3.9f);eq(out[2],7.8f);
 p[1][3]=20;p[2][3]=3;pose_translation(ref,p,1,0,39,0.65f,out);eq(out[2],25.35f);
 p[0][0]=0;p[0][2]=1;p[2][0]=-1;p[2][2]=0;pose_relative(ref,p,r);eq(r[0][2],1);eq(r[2][0],-1);
 puts("Pose relative matrix, neutral, side/forward/vertical movement, rotated body axes and safety clamp: PASS");
}
