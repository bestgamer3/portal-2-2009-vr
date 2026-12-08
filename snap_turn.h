#ifndef SNAP_TURN_H
#define SNAP_TURN_H
/* The offset is independent of engine view angles, including portal transforms.
   Select the strongest known 2-D axis, never a reported trigger axis. */
static unsigned snap_axis_mask(const int types[5], int override){
 if(override>=0&&override<5)return 1u<<override;
 unsigned mask=0;for(int i=0;i<5;i++)if(types[i]==1||types[i]==2)mask|=1u<<i;
 if(types[0]<=0)mask|=1u;
 return mask;
}
static int snap_axes_step(int valid,const float axes[5][2],unsigned mask,float threshold,int *armed,int *chosen){
 float strongest=0;*chosen=-1;
 if(!valid||!mask){*armed=0;return 0;}
 for(int i=0;i<5;i++)if(mask&(1u<<i)){
  float x=axes[i][0],y=axes[i][1];
  if(!(x>=-1.05f&&x<=1.05f&&y>=-1.05f&&y<=1.05f)){*armed=0;return 0;}
  if(absf(x)>absf(strongest)){strongest=x;*chosen=i;}
 }
 if(absf(strongest)<.25f){*armed=1;return 0;}
 if(*armed&&absf(strongest)>=threshold){*armed=0;return strongest>0?-1:1;}
 return 0;
}
static float snap_heading(float yaw,float offset){return wrap(yaw+offset);}
/* Transform stick coordinates from virtual body to the unmodified game body.
   x is right, y is forward, positive Source yaw is left. */
static void snap_move_basis(float offset,float *x,float *y){
 float c=cosine(offset),s=sine(offset),a=*x,b=*y;
 *x=c*a-s*b;*y=s*a+c*b;
}
#endif
