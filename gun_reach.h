#ifndef GUN_REACH_H
#define GUN_REACH_H
/* Inputs use world units. Keep height tracking independent of horizontal reach. */
static void gun_visual_position(const float base[3],const float off[3],const float forward[3],float reach,float setback,float out[3]){
 out[0]=base[0]+reach*off[0]-setback*forward[0];
 out[1]=base[1]+reach*off[1]-setback*forward[1];
 out[2]=base[2]+off[2]-setback*forward[2];
}
#endif
