#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "aim_hud.h"
int main(void){
 int armed=0;assert(snap_step(1,.95f,&armed)==0);assert(snap_step(1,0,&armed)==0);assert(snap_step(1,.9f,&armed)==-1);assert(snap_step(1,.9f,&armed)==0);assert(snap_step(1,.3f,&armed)==0);assert(snap_step(1,0,&armed)==0);assert(snap_step(1,-.9f,&armed)==1);assert(snap_step(0,0,&armed)==0);assert(snap_step(1,-.9f,&armed)==0);assert(snap_step(1,NAN,&armed)==0);
 const float b[3][3]={{1,0,0},{0,1,0},{0,0,1}};float e[3]={0,0,0},p[3]={100,0,0},u,v;
 assert(aim_project(p,e,b,1,1,&u,&v));assert(u==.5f&&v==.5f);p[1]=50;p[2]=50;assert(aim_project(p,e,b,1,1,&u,&v));assert(u==.25f&&v==.25f);e[1]=10;assert(aim_project(p,e,b,1,1,&u,&v));assert(fabsf(u-.3f)<.001f);p[0]=-100;assert(!aim_project(p,e,b,1,1,&u,&v));p[0]=100;p[1]=300;assert(!aim_project(p,e,b,1,1,&u,&v));
 unsigned char *buf=calloc(1,100*100*4+2);assert(buf);buf[0]=77;buf[100*100*4+1]=88;aim_draw(buf+1,100,100,.5f,.5f);assert(buf[1+(50*100+50)*4]==255);aim_draw(buf+1,100,100,.02f,.02f);assert(buf[0]==77&&buf[100*100*4+1]==88);free(buf);
 puts("Aim HUD: snap neutral gate, direction, tracking loss, projection, parallax, clipping and pixel bounds: PASS");
}
