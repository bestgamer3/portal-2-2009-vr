#include <assert.h>
#include <math.h>
#include <stdio.h>
static float sine(float a){return sinf(a*0.0174532925199433f);}
static float cosine(float a){return cosf(a*0.0174532925199433f);}
static float root(float a){return sqrtf(a);}
static float angle(float y,float x){return atan2f(y,x)*57.29577951308232f;}
static float wrap(float a){while(a>180)a-=360;while(a< -180)a+=360;return a;}
#include "camera_orientation.h"
static void eq(float a,float b){assert(fabsf(wrap(a-b))<0.005f);}
int main(void){
 float a[3]={0,90,180};eq(prepare_camera_base(a,1),90);apply_rotation(a,0,0,0);eq(a[0],0);eq(a[1],90);eq(a[2],0);
 float b[3]={85,-90,180};prepare_camera_base(b,1);apply_rotation(b,20,30,15);eq(b[0],20);eq(b[1],-60);eq(b[2],15);
 float c[3]={-90,170,-180};prepare_camera_base(c,1);apply_rotation(c,-25,30,-12);eq(c[0],-25);eq(c[1],-160);eq(c[2],-12);
 float d[3]={40,45,180};prepare_camera_base(d,0);eq(d[0],40);eq(d[1],45);eq(d[2],180);
 for(int i=-180;i<=180;i+=5){float e[3]={(float)i,35,(float)i};prepare_camera_base(e,1);apply_rotation(e,10,25,-20);eq(e[0],10);eq(e[1],60);eq(e[2],-20);}
 puts("Portal camera: upright base, preserved heading, physical pitch/roll, yaw wrap, legacy toggle: PASS");
}
