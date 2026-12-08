#ifndef CARRY_FOLLOW_H
#define CARRY_FOLLOW_H
/* Tracking-space displacement from the first update of this carry session.
   Convert into the current horizontal VR reference, not the headset pitch.
   Bound translation to avoid large physics target jumps. */
static void carry_delta(const float start[3],const float now[3],float cy,float sy,float scale,float max_m,float out[3]){
 float x=now[0]-start[0],y=now[1]-start[1],z=now[2]-start[2];
 float n2=x*x+y*y+z*z;
 if(n2>max_m*max_m){float k=max_m/root(n2);x*=k;y*=k;z*=k;}
 out[0]=scale*(-z*cy+x*sy);out[1]=scale*(-z*sy-x*cy);out[2]=scale*y;
}
static int carry_new_session(int ready,unsigned old_handle,unsigned handle,unsigned old_device,unsigned device,unsigned old_generation,unsigned generation,unsigned elapsed){
 return !ready||old_handle!=handle||old_device!=device||old_generation!=generation||elapsed>250;
}
#endif
