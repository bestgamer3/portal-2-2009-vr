#ifndef LEVEL_TRACKING_H
#define LEVEL_TRACKING_H
/* Tracking-space up is physical up; yaw recenter never tilts this basis.
   Use previous relative yaw near vertical where azimuth is undefined. */
static void level_head_angles(const float m[3][4],float center_yaw,float fallback_yaw,int lock_roll,float out[3]){
 float x=m[0][2],z=m[2][2],h=root(x*x+z*z);
 out[0]=angle(m[1][2],h);
 out[1]=h>0.015f?wrap(angle(x,z)-center_yaw):fallback_yaw;
 out[2]=lock_roll||h<=0.015f?0.0f:angle(-m[1][0],m[1][1]);
}
/* Do not substitute a main camera snapshot for a distant secondary view. */
static int camera_origin_matches(const float a[3],const float b[3]){
 float d=0;for(int i=0;i<3;i++){float x=a[i]-b[i];if(!(x>=-4.0f&&x<=4.0f))return 0;d+=x*x;}return d<=16.0f;
}
#endif
