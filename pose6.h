#ifndef POSE6_H
#define POSE6_H
/* OpenVR right/up/back -> Source forward/left/up: (-z,-x,y).
   Neutral orientation is removed using R0^T R; then compose the
   resulting orientation with the game camera's original basis. */
static void pose_relative(const float ref[3][4],const float p[3][4],float r[3][3]){
 for(int i=0;i<3;i++)for(int j=0;j<3;j++){
  r[i][j]=0;for(int k=0;k<3;k++)r[i][j]+=ref[k][i]*p[k][j];
 }
}
static void pose_translation(const float ref[3][4],const float p[3][4],float cy,float sy,float scale,float limit,float out[3]){
 float x=p[0][3]-ref[0][3],y=p[1][3]-ref[1][3],z=p[2][3]-ref[2][3];
 float n=root(x*x+y*y+z*z);if(n>limit&&n>0){float f=limit/n;x*=f;y*=f;z*=f;}
 /* cy/sy represent game yaw minus neutral tracking-space yaw. */
 out[0]=scale*(-z*cy+x*sy);out[1]=scale*(-z*sy-x*cy);out[2]=scale*y;
}
#endif
