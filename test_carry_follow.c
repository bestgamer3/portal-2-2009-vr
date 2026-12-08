#include <math.h>
#include <assert.h>
#include <stdio.h>
static float root(float x){return sqrtf(x);}
#include "carry_follow.h"
static int near(float a,float b){return fabsf(a-b)<.001f;}
int main(void){
 float start[3]={1,2,3},now[3]={1,2,3},out[3];
 carry_delta(start,now,1,0,39,.65f,out);assert(near(out[0],0)&&near(out[1],0)&&near(out[2],0));
 now[0]=1.1f;now[1]=2.2f;now[2]=2.7f;
 carry_delta(start,now,1,0,39,.65f,out);assert(near(out[0],11.7f)&&near(out[1],-3.9f)&&near(out[2],7.8f));
 carry_delta(start,now,0,1,39,.65f,out);assert(near(out[0],3.9f)&&near(out[1],11.7f)&&near(out[2],7.8f));
 now[0]=11;now[1]=2;now[2]=3;carry_delta(start,now,1,0,39,.65f,out);assert(near(out[1],-25.35f));
 assert(!carry_new_session(1,2,2,3,3,4,4,250));
 assert(carry_new_session(0,2,2,3,3,4,4,1));assert(carry_new_session(1,2,7,3,3,4,4,1));
 assert(carry_new_session(1,2,2,3,8,4,4,1));assert(carry_new_session(1,2,2,3,3,4,5,1));assert(carry_new_session(1,2,2,3,3,4,4,251));
 puts("carry displacement, snap rotation, bounds and session reset passed");
}
