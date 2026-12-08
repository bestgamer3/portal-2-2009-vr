#ifndef CAMERA_ORIENTATION_H
#define CAMERA_ORIENTATION_H
/* Source basis columns: forward, left, up. */
static void camera_basis(float p,float y,float r,float b[3][3]){
 float cp=cosine(p),sp=sine(p),cy=cosine(y),sy=sine(y),cr=cosine(r),sr=sine(r);
 b[0][0]=cp*cy;b[1][0]=cp*sy;b[2][0]=-sp;
 b[0][1]=sr*sp*cy-cr*sy;b[1][1]=sr*sp*sy+cr*cy;b[2][1]=sr*cp;
 b[0][2]=cr*sp*cy+sr*sy;b[1][2]=cr*sp*sy-sr*cy;b[2][2]=cr*cp;
}
static void apply_rotation(float a[3],float p,float y,float r){
 float b[3][3],h[3][3],v[3][3];camera_basis(a[0],a[1],a[2],b);camera_basis(p,y,r,h);
 for(int i=0;i<3;i++)for(int j=0;j<3;j++){v[i][j]=0;for(int k=0;k<3;k++)v[i][j]+=b[i][k]*h[k][j];}
 float horiz=root(v[0][0]*v[0][0]+v[1][0]*v[1][0]);
 a[0]=angle(-v[2][0],horiz);
 if(horiz>0.0001f){a[1]=angle(v[1][0],v[0][0]);a[2]=angle(v[2][1],v[2][2]);}
 else{a[1]=angle(-v[0][1],v[1][1]);a[2]=0;}
}
/* Keep the game heading but leave pitch and roll to physical HMD motion.
   Deliberately retain engine yaw even if the engine camera passes vertical;
   deriving yaw from the projected forward vector can introduce a 180 flip. */
static float prepare_camera_base(float a[3],int upright){
 float yaw=wrap(a[1]);
 if(upright){a[0]=0.0f;a[1]=yaw;a[2]=0.0f;}
 return yaw;
}
#endif
