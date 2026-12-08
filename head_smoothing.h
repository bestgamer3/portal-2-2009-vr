#ifndef HEAD_SMOOTHING_H
#define HEAD_SMOOTHING_H
/* Time-based shortest-arc filter. tau_ms is the response time constant.
   e^-x approximated by repeated squaring of a small Taylor step. */
typedef struct {float yaw,pitch;int ready;} HeadFilter;
static float head_wrap(float v){while(v>180.0f)v-=360.0f;while(v< -180.0f)v+=360.0f;return v;}
static float head_alpha(float dt,float tau){
 if(tau<=0.0f)return 1.0f;
 if(dt<=0.0f)return 0.0f;
 float x=dt/tau;if(x>=8.0f)return 1.0f;
 float s=x*(1.0f/64.0f);
 float e=1.0f-s+s*s*0.5f-s*s*s*(1.0f/6.0f);
 for(int i=0;i<6;i++)e*=e;
 float a=1.0f-e;return a<0?0:(a>1?1:a);
}
static void head_reset(HeadFilter *f,float y,float p){f->yaw=y;f->pitch=p;f->ready=1;}
static void head_update(HeadFilter *f,float y,float p,float dt,float tau){
 if(!f->ready||tau<=0||dt>250.0f){head_reset(f,y,p);return;}
 float a=head_alpha(dt,tau);
 f->yaw=head_wrap(f->yaw+a*head_wrap(y-f->yaw));
 f->pitch+=a*(p-f->pitch);
}
#endif
