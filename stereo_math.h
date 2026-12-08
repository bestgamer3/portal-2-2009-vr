#ifndef STEREO_MATH_H
#define STEREO_MATH_H
/* OpenVR eye-local right/up/back -> Source camera forward/left/up. */
static void stereo_offset(const float basis[3][3],const float eye[3],float scale,float out[3]){
 for(int i=0;i<3;i++)out[i]=scale*(-eye[2]*basis[i][0]-eye[0]*basis[i][1]+eye[1]*basis[i][2]);
}
#endif
