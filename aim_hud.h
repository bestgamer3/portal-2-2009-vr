#ifndef AIM_HUD_H
#define AIM_HUD_H
/* One snap per deflection, require neutral after tracking/focus loss. */
static int snap_step(int valid,float x,int *armed){
 if(!valid||!(x>=-1.05f&&x<=1.05f)){*armed=0;return 0;}
 if(x>-.25f&&x<.25f){*armed=1;return 0;}
 if(*armed&&(x>=.70f||x<=-.70f)){*armed=0;return x>0?-1:1;}
 return 0;
}
/* Project a point along the gameplay aim ray into the common overscan image.
   Source basis columns: forward, left, up. Positive screen X is right. */
static int aim_project(const float point[3],const float eye[3],const float basis[3][3],float hx,float hy,float *u,float *v){
 float d[3],f=0,l=0,z=0;
 for(int i=0;i<3;i++){d[i]=point[i]-eye[i];f+=d[i]*basis[i][0];l+=d[i]*basis[i][1];z+=d[i]*basis[i][2];}
 if(!(f>1.0f&&hx>0&&hy>0))return 0;
 *u=.5f-.5f*l/(f*hx);*v=.5f-.5f*z/(f*hy);
 return *u>=.02f&&*u<=.98f&&*v>=.02f&&*v<=.98f;
}
/* Small colored paired brackets plus a neutral center dot. RGBA byte order. */
static void aim_draw(unsigned char *pixels,unsigned w,unsigned h,float u,float v){
 if(!pixels||w<64||h<64||!(u>=.02f&&u<=.98f&&v>=.02f&&v<=.98f))return;
 int x=(int)(u*w),y=(int)(v*h),r=(int)(h*.013f);if(r<5)r=5;if(r>28)r=28;
 int thick=r/5;if(thick<1)thick=1;
 for(int dy=-r-2;dy<=r+2;dy++)for(int dx=-r-2;dx<=r+2;dx++){
  int xx=x+dx,yy=y+dy;if(xx<0||yy<0||xx>=(int)w||yy>=(int)h)continue;
  int rr=dx*dx+dy*dy,inner=r-thick,outer=r+1;
  int ring=rr>=inner*inner&&rr<=outer*outer&&(dx>=2||dx<=-2);
  int dot=rr<=2;int outline=rr>=(inner-1)*(inner-1)&&rr<=(outer+1)*(outer+1)&&(dx>=1||dx<=-1);
  if(!ring&&!dot&&!outline)continue;
  unsigned char *p=pixels+((unsigned)yy*w+(unsigned)xx)*4;
  if(dot){p[0]=p[1]=p[2]=255;}else if(ring){p[0]=dx<0?45:55;p[1]=dx<0?155:240;p[2]=dx<0?255:90;}else{p[0]=p[1]=p[2]=15;}p[3]=255;
 }
}
#endif
