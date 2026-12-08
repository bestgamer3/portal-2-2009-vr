/* Portal2009VR Phase 5K: experimental dual-view stereo and 6DoF tracking. */
typedef unsigned long DWORD;
typedef long LONG;
typedef void *HANDLE;
typedef void *HMODULE;
#define WINAPI __stdcall
#define API __declspec(dllimport)
API unsigned int WINAPI GetSystemDirectoryA(char *,unsigned int);
API HMODULE WINAPI LoadLibraryA(const char *);
API void *WINAPI GetProcAddress(HMODULE,const char *);
API HMODULE WINAPI GetModuleHandleA(const char *);
API DWORD WINAPI GetModuleFileNameA(HMODULE,char *,DWORD);
API HANDLE WINAPI CreateFileA(const char *,DWORD,DWORD,void *,DWORD,DWORD,HANDLE);
API int WINAPI WriteFile(HANDLE,const void *,DWORD,DWORD *,void *);
API int WINAPI CloseHandle(HANDLE);
API LONG WINAPI InterlockedCompareExchange(volatile LONG *,LONG,LONG);
API LONG WINAPI InterlockedExchange(volatile LONG *,LONG);
API void WINAPI Sleep(DWORD);
static HMODULE real_d3d, self;
static volatile LONG init_state, probe_state;
static unsigned len(const char *s){unsigned i=0; while(s[i])++i; return i;}
static int append(char *b,unsigned n,const char *s){unsigned i=len(b),j=len(s); if(i+j>=n)return 0; for(unsigned k=0;k<=j;++k)b[i+k]=s[k]; return 1;}
static int adjacent(HMODULE h,char *b,unsigned n,const char *file){DWORD k=GetModuleFileNameA(h,b,n); if(!k||k>=n)return 0; while(k&&b[k-1]!='\\'&&b[k-1]!='/')--k; if(!k)return 0; b[k]=0; return append(b,n,file);}
static void log_line(const char *s){char p[1024]; DWORD written; if(!adjacent(0,p,sizeof(p),"Portal2009VR_probe.log"))return; HANDLE f=CreateFileA(p,4,3,0,4,128,0); if(f==(HANDLE)-1)return; WriteFile(f,s,len(s),&written,0); WriteFile(f,"\r\n",2,&written,0); CloseHandle(f);}
static HMODULE system_d3d(void){if(InterlockedCompareExchange(&init_state,1,0)==0){char p[1024]; unsigned n=GetSystemDirectoryA(p,sizeof(p)); if(n&&n<sizeof(p)&&append(p,sizeof(p),"\\d3d9.dll"))real_d3d=LoadLibraryA(p); if(real_d3d==self)real_d3d=0; log_line(real_d3d?"System d3d9.dll loaded":"ERROR: could not load system d3d9.dll"); InterlockedExchange(&init_state,2);}else while(InterlockedCompareExchange(&init_state,2,2)!=2)Sleep(1); return real_d3d;}
static void inspect_modules(void){const char *names[]={"engine.dll","client.dll","server.dll","materialsystem.dll","shaderapidx9.dll","vgui2.dll","vguimatsurface.dll","inputsystem.dll","tier0.dll","vstdlib.dll"}; for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i){char b[128]="Module: "; append(b,sizeof(b),names[i]); HMODULE h=GetModuleHandleA(names[i]); append(b,sizeof(b),h?(GetProcAddress(h,"CreateInterface")?" loaded; CreateInterface exported":" loaded; no CreateInterface export"):" not loaded yet"); log_line(b);}}
typedef unsigned U; typedef long HR;
#define V(o,i,t) ((t)(*(void ***)(o))[i])
#define BAD(x) ((x)<0)
typedef HR (WINAPI *ReleaseFn)(void *);
static void release(void *o){if(o)V(o,2,ReleaseFn)(o);}
static void lognum(const char *s,U n){char b[128]={0}; char h[11]="0x00000000"; const char *digits="0123456789ABCDEF";for(int i=0;i<8;i++)h[9-i]=digits[(n>>(4*i))&15];append(b,sizeof(b),s);append(b,sizeof(b),h);log_line(b);}
static void **comp,**sys; static void *dev11,*ctx11,*tex11,*tex_right; static U tw,th,tf; static int vr_attempt,frame_logged; static const char *last_failure; static HR last_error; static volatile LONG busy;
typedef void *(__cdecl *InterfaceFn)(const char *,int *);
static int start_vr(void){if(vr_attempt)return comp!=0;vr_attempt=1;char p[1024];if(!adjacent(self,p,sizeof(p),"openvr_api.dll"))return 0;HMODULE v=LoadLibraryA(p);if(!v){log_line("ERROR: openvr_api.dll missing");return 0;}typedef U (__cdecl *InitFn)(int *,int,const char *);InitFn init=(InitFn)GetProcAddress(v,"VR_InitInternal2");InterfaceFn iface=(InterfaceFn)GetProcAddress(v,"VR_GetGenericInterface");if(!init||!iface){log_line("ERROR: OpenVR exports missing");return 0;}int e=0;init(&e,1,0);if(e){lognum("VR init error: ",e);return 0;}sys=(void **)iface("FnTable:IVRSystem_022",&e);if(e||!sys){lognum("VR system error: ",e);return 0;}comp=(void **)iface("FnTable:IVRCompositor_028",&e);if(e||!comp){comp=0;lognum("VR compositor error: ",e);return 0;}log_line("Phase 5K: persistent OpenVR scene initialized");return 1;}
typedef struct {U a;unsigned short b,c;unsigned char d[8];} GUIDX;
static int start_d3d11(void){
 if(dev11)return 1;
 HMODULE m=LoadLibraryA("d3d11.dll"),x=LoadLibraryA("dxgi.dll"); if(!m||!x)return 0;
 typedef HR (WINAPI *Create11)(void *,U,HMODULE,U,const U *,U,U,void **,U *,void **);
 typedef HR (WINAPI *FactoryFn)(const GUIDX *,void **);typedef HR (WINAPI *EnumFn)(void *,U,void **);
 Create11 create=(Create11)GetProcAddress(m,"D3D11CreateDevice");FactoryFn factory=(FactoryFn)GetProcAddress(x,"CreateDXGIFactory1");
 if(!create||!factory){log_line("ERROR: DXGI 1.1 or D3D11 export missing");return 0;}
 int adapterIndex=-1;((void (WINAPI *)(int *))sys[7])(&adapterIndex);lognum("VR DXGI adapter index: ",adapterIndex);
 void *f=0,*adapter=0; GUIDX iid={0x770aae78,0xf26f,0x4dba,{0xa8,0x29,0x25,0x3c,0x83,0xd1,0xb3,0x87}};
 HR hr=factory(&iid,&f);if(BAD(hr)||!f){lognum("CreateDXGIFactory1 failed: ",hr);return 0;}
 log_line("DXGI 1.1 factory created before D3D11 device");
 if(adapterIndex>=0){hr=V(f,12,EnumFn)(f,(U)adapterIndex,&adapter);if(BAD(hr)||!adapter){lognum("EnumAdapters1 failed: ",hr);release(f);return 0;}}
 hr=create(adapter,adapter?0:1,0,0x20,0,0,7,&dev11,0,&ctx11);release(adapter);release(f);
 if(BAD(hr)){lognum("D3D11CreateDevice failed: ",hr);dev11=0;ctx11=0;return 0;}
 log_line("D3D11 upload device created");return 1;
}
static unsigned char *rgba;static U rgba_size;
static int reserve_rgba(U n){
 if(rgba&&rgba_size>=n)return 1;
 typedef void *(WINAPI *Alloc)(void *,U,U,U);typedef int (WINAPI *Free)(void *,U,U);
 HMODULE k=GetModuleHandleA("kernel32.dll");Alloc alloc=(Alloc)GetProcAddress(k,"VirtualAlloc");Free freefn=(Free)GetProcAddress(k,"VirtualFree");
 if(!alloc||!freefn)return 0;void *next=alloc(0,n,0x3000,4);if(!next)return 0;
 if(rgba)freefn(rgba,0,0x8000);rgba=next;rgba_size=n;return 1;
}
typedef struct {U format,type,usage,pool,multi,quality,w,h;} SurfDesc;
typedef struct {int pitch;void *bits;} Locked;
typedef struct {U w,h,mips,array,format,count,quality,usage,bind,cpu,misc;} TexDesc;
typedef struct {void *handle;int type,color;} VRTexture;
typedef struct {float u0,v0,u1,v1;} VRBounds;
typedef HR (WINAPI *GetBB)(void *,U,U,U,void **);
typedef HR (WINAPI *GetDesc)(void *,SurfDesc *);
typedef HR (WINAPI *CreateRT)(void *,U,U,U,U,U,int,void **,void *);
typedef HR (WINAPI *CreateOff)(void *,U,U,U,U,void **,void *);
typedef HR (WINAPI *CopyRT)(void *,void *,void *);
typedef HR (WINAPI *Stretch)(void *,void *,void *,void *,void *,U);
typedef HR (WINAPI *Lock)(void *,Locked *,void *,U);
typedef HR (WINAPI *Unlock)(void *);
typedef HR (WINAPI *CreateTex)(void *,const TexDesc *,const void *,void **);
typedef void (WINAPI *Update)(void *,void *,U,const void *,const void *,U,U);
/* OpenVR x86 tracked pose layout: 48-byte matrix, 24-byte velocities,
   4-byte result, two bools and padding. */
typedef struct {float m[3][4];float velocity[3],angular[3];int result;unsigned char valid,connected,pad[2];} Pose;
typedef char pose_size_check[sizeof(Pose)==80?1:-1];
/* ClientModePortalNormal slot 17, RVA 0x97510, receives CViewSetup*.
   Static disassembly shows origin at 0x2c and three camera angles at 0x38.
   Hook the actual view setup instead of writing engine input after Present. */
static DWORD owner_thread;
static DWORD current_thread(void){typedef DWORD (WINAPI *Fn)(void);Fn f=(Fn)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetCurrentThreadId");return f?f():0;}
static void set_owner(void *window){typedef DWORD (WINAPI *Fn)(void *,DWORD *);HMODULE u=GetModuleHandleA("user32.dll");Fn f=u?(Fn)GetProcAddress(u,"GetWindowThreadProcessId"):0;owner_thread=(window&&f)?f(window,0):current_thread();}
static int patch(void **slot,void *hook);
static float angle(float y,float x){float r;__asm__ volatile("fpatan" : "=t"(r) : "0"(x),"u"(y) : "st(1)");return r*57.29577951308232f;}
static float root(float x){float r;__asm__ volatile("fsqrt" : "=t"(r) : "0"(x));return r;}
static float wrap(float x){while(x>180)x-=360;while(x< -180)x+=360;return x;}
static float absf(float x){return x<0?-x:x;}
static int finitef(float x){union{float f;U i;}u;u.f=x;return (u.i&0x7f800000)!=0x7f800000;}
static void logfloat(const char *s,float f){union{float f;U i;}u;u.f=f;lognum(s,u.i);}
#include "head_smoothing.h"
#include "pose6.h"
static float sine(float a){float r=a*0.0174532925199433f;__asm__ volatile("fsin":"=t"(r):"0"(r));return r;}
static float cosine(float a){float r=a*0.0174532925199433f;__asm__ volatile("fcos":"=t"(r):"0"(r));return r;}
#include "camera_orientation.h"
static HeadFilter head_filter;
static U head_tau=0,position_enabled=1,units_per_meter=39,prediction_ms=11;
static int head_configured;
static U upright_portal_view=1, horizon_lock=1, late_camera=1;
#include "level_tracking.h"
static volatile LONG camera_lock;
static struct {float angles[3],origin[3];DWORD stamp;int valid;} camera_sample;
static U hands_enabled=1,buttons_enabled=1,aim_enabled=1,move_enabled=1;
static U right_grip_blue=1,grab_enabled=1;
static U carry_follow=1,carry_scale=100,carry_limit_cm=65;
static U snap_degrees=45,reticle_enabled=1,reticle_distance_cm=250;
static int right_stick_axis=-1;
static U snap_threshold=55;
static float snap_offset;
#include "snap_turn.h"
#include "aim_hud.h"
static volatile LONG reticle_lock;
static struct {float point[3];DWORD stamp;int valid;} reticle_sample;
typedef struct {float u,v;DWORD stamp;int valid;} AimMarker;
static AimMarker mono_marker,eye_marker[2];
static volatile LONG marker_lock;
static int stick_axis_override=-1;static U stick_deadzone=25;
static int gun_pitch_offset=0;
static U gun_reach_percent=70, gun_setback_cm=8;
#include "gun_reach.h"
static U stereo_enabled=1,ipd_override_mm=0,eye_scale=70;
static void *active_device,*eye_surface[2],*eye_cpu[2],*eye_tex[2];
static U eye_w,eye_h,eye_format;
static U pairs_captured,pairs_submitted,pairs_stale,thread_misses;
static volatile LONG present_thread;
static DWORD pair_thread,last_stereo_ms;
static U consecutive_stale;
#include "stereo_watchdog.h"
static volatile LONG stereo_failed;
static int stereo_pair,stereo_in_render,stereo_submitted;
static void drop_pair(void){stereo_pair=0;pair_thread=0;}
static void reset_eye_cache(void){
 drop_pair();for(int e=0;e<2;e++){release(eye_surface[e]);release(eye_cpu[e]);release(eye_tex[e]);eye_surface[e]=eye_cpu[e]=eye_tex[e]=0;}
 eye_w=eye_h=eye_format=0;
}

static void configure_head(void){
 if(head_configured)return;head_configured=1;
 typedef U (WINAPI *ReadInt)(const char *,const char *,int,const char *);
 ReadInt read=(ReadInt)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetPrivateProfileIntA");
 char path[1024];if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){head_tau=read("HeadTracking","SmoothingMs",0,path);position_enabled=read("HeadTracking","PositionEnabled",1,path);units_per_meter=read("HeadTracking","UnitsPerMeter",39,path);prediction_ms=read("HeadTracking","PredictionMs",11,path);upright_portal_view=read("HeadTracking","UprightPortalView",1,path)!=0;horizon_lock=read("HeadTracking","HorizonLock",1,path)!=0;late_camera=read("HeadTracking","LateCameraCorrection",1,path)!=0;}
 if(units_per_meter<10||units_per_meter>80)units_per_meter=39;if(prediction_ms>30)prediction_ms=30;
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){stereo_enabled=read("Stereo","Enabled",1,path)!=0;ipd_override_mm=read("Stereo","IPDOverrideMm",0,path);if(ipd_override_mm<45||ipd_override_mm>85)ipd_override_mm=0;eye_scale=read("Stereo","EyeScalePercent",70,path);if(eye_scale<40||eye_scale>100)eye_scale=70;}
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){hands_enabled=read("Controllers","Enabled",1,path)!=0;buttons_enabled=read("Controllers","TriggersEnabled",1,path)!=0;gun_pitch_offset=(int)read("Controllers","GunPitchOffset",0,path);if(gun_pitch_offset< -90||gun_pitch_offset>90)gun_pitch_offset=0;aim_enabled=read("Controllers","AimEnabled",1,path)!=0;move_enabled=read("Controllers","MovementEnabled",1,path)!=0;stick_axis_override=(int)read("Controllers","LeftStickAxis",-1,path);if(stick_axis_override<0||stick_axis_override>4)stick_axis_override=-1;stick_deadzone=read("Controllers","StickDeadzonePercent",25,path);if(stick_deadzone<15||stick_deadzone>60)stick_deadzone=25;}
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){gun_reach_percent=read("Controllers","GunReachPercent",70,path);gun_setback_cm=read("Controllers","GunSetbackCm",8,path);}
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){right_grip_blue=read("Controllers","RightGripBlue",1,path)!=0;grab_enabled=read("Controllers","GrabEnabled",1,path)!=0;}
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){carry_follow=read("Controllers","CarryFollow",1,path)!=0;carry_scale=read("Controllers","CarryFollowPercent",100,path);carry_limit_cm=read("Controllers","CarryLimitCm",65,path);}
 if(carry_scale<25||carry_scale>150)carry_scale=100;if(carry_limit_cm<10||carry_limit_cm>90)carry_limit_cm=65;
 lognum("CARRY: follow enabled: ",carry_follow);
 lognum("USE: right B grab enabled: ",grab_enabled);
 if(read&&adjacent(self,path,sizeof(path),"Portal2009VR.ini")){
  snap_degrees=read("Controllers","SnapTurnDegrees",45,path);right_stick_axis=(int)read("Controllers","RightStickAxis",-1,path);snap_threshold=read("Controllers","SnapTurnThresholdPercent",55,path);
  reticle_enabled=read("Controllers","AimReticle",1,path)!=0;reticle_distance_cm=read("Controllers","ReticleDistanceCm",250,path);
 }
 if(snap_threshold<35||snap_threshold>85)snap_threshold=55;
 if(snap_degrees>45)snap_degrees=45;if(right_stick_axis<0||right_stick_axis>4)right_stick_axis=-1;
 if(reticle_distance_cm<50||reticle_distance_cm>2000)reticle_distance_cm=250;
 lognum("TURN: snap degrees: ",snap_degrees);lognum("HUD: controller reticle enabled: ",reticle_enabled);
 log_line(right_grip_blue?"HAND: right grip = primary blue; right trigger = secondary":"HAND: legacy trigger mapping enabled");
 if(gun_reach_percent<30||gun_reach_percent>100)gun_reach_percent=70;if(gun_setback_cm>30)gun_setback_cm=8;
 lognum("HAND: horizontal reach percent: ",gun_reach_percent);lognum("HAND: model setback cm: ",gun_setback_cm);
 lognum("STEREO: eye capture scale percent: ",eye_scale);
 lognum("STEREO: enabled: ",stereo_enabled);
 lognum("HEAD: upright portal camera enabled: ",upright_portal_view);
 lognum("HEAD: horizon lock: ",horizon_lock);lognum("HEAD: late main camera correction: ",late_camera);
 lognum("HEAD: position enabled: ",position_enabled);lognum("HEAD: pose prediction ms: ",prediction_ms);
 if(head_tau>60)head_tau=60;
 lognum("HEAD: smoothing time constant ms: ",head_tau);
}
static DWORD ticks_ms(void);
/* Never block the render thread on a camera snapshot. */
static void publish_camera(const float *a,const float *o){
 if(InterlockedCompareExchange(&camera_lock,1,0)!=0)return;
 camera_sample.valid=a&&o;
 if(camera_sample.valid){for(int i=0;i<3;i++){camera_sample.angles[i]=a[i];camera_sample.origin[i]=o[i];}camera_sample.stamp=ticks_ms();}
 InterlockedExchange(&camera_lock,0);
}
static int read_camera(const float *o,float *a){
 if(InterlockedCompareExchange(&camera_lock,1,0)!=0)return 0;
 int ok=camera_sample.valid&&(DWORD)(ticks_ms()-camera_sample.stamp)<=100&&camera_origin_matches(o,camera_sample.origin);
 if(ok)for(int i=0;i<3;i++)a[i]=camera_sample.angles[i];
 InterlockedExchange(&camera_lock,0);return ok;
}
static void publish_reticle(const float *origin,const float *direction){
 if(InterlockedCompareExchange(&reticle_lock,1,0)!=0)return;
 reticle_sample.valid=origin&&direction&&reticle_enabled;
 if(reticle_sample.valid){float dist=(float)reticle_distance_cm*.01f*(float)units_per_meter;for(int i=0;i<3;i++)reticle_sample.point[i]=origin[i]+dist*direction[i];reticle_sample.stamp=ticks_ms();}
 InterlockedExchange(&reticle_lock,0);
}
static float head_elapsed_ms(int reset){
 typedef int (WINAPI *Counter)(long long *);
 static Counter counter;static long long freq,last;static DWORD last_ms;
 static int initialized,have_time;long long now;
 if(!initialized){initialized=1;HMODULE k=GetModuleHandleA("kernel32.dll");Counter f=(Counter)GetProcAddress(k,"QueryPerformanceFrequency");counter=(Counter)GetProcAddress(k,"QueryPerformanceCounter");if(!f||!f(&freq)||freq<=0)counter=0;}
 DWORD ms=ticks_ms();float dt=have_time?(float)(DWORD)(ms-last_ms):0.0f;last_ms=ms;
 if(counter&&counter(&now)){if(have_time&&last&&now>=last)dt=(float)(now-last)*1000.0f/(float)freq;last=now;}else last=0;
 have_time=1;return reset?0.0f:dt;
}
typedef void (__thiscall *ViewFn)(void *,void *);
static ViewFn original_view;static int view_installed,view_rejected,view_hits,view_motion,neutral,pose_status=-1,rec_held;static float center_yaw,center_pose[3][4];
/* OpenVR 022 legacy controller ABI: Windows x86 pack 8, 64 bytes. */
typedef struct {U packet,pad;unsigned long long pressed,touched;float axes[5][2];} ControllerState;
typedef char controller_size_check[sizeof(ControllerState)==64?1:-1];
static void *controller_engine;static int controller_engine_bad;
static int trigger_down[2],trigger_armed[2];
#include "fire_buttons.h"
static int controller_game(void){
 if(!owner_thread||current_thread()!=owner_thread){static int warned;if(!warned){warned=1;log_line("HAND: not on game window thread; controller hook inactive on this call");}return 0;}
 if(!controller_engine&&!controller_engine_bad){
  unsigned char *b=(unsigned char *)GetModuleHandleA("engine.dll");if(!b)return 0;
  typedef void *(__cdecl *Create)(const char *,int *);Create f=(Create)GetProcAddress(b,"CreateInterface");
  void *o=f?f("VEngineClient013",0):0;
  if(!o||*(void ***)o!=(void **)(b+0x30890c)){controller_engine_bad=1;log_line("HAND: engine interface validation failed; triggers disabled");return 0;}
  void **v=*(void ***)o;if(v[7]!=b+0xd5da0||v[26]!=b+0xd7b80){controller_engine_bad=1;log_line("HAND: engine command slot validation failed");return 0;}
  controller_engine=o;log_line("HAND: engine command interface verified");
 }
 if(!controller_engine)return 0;
 return V(controller_engine,26,unsigned char (__thiscall *)(void *))(controller_engine)!=0;
}
static U hand_index(int role){return ((U (WINAPI *)(int))sys[17])(role);}
static int hand_pose_valid(const Pose *p){
 if(!p->valid||!p->connected||p->result!=200)return 0;
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!finitef(p->m[i][j])||absf(p->m[i][j])>(j==3?100.0f:1.01f))return 0;
 return 1;
}
/* Left stick: legacy joystick axis, with neutral arming and hysteresis. */
static int move_down[4],move_armed,move_axis=-1;static U move_device=0xffffffffu;
static void controller_move(int active){
 static const char *on[]={"+forward 911","+back 912","+moveleft 913","+moveright 914"};
 static const char *off[]={"-forward 911","-back 912","-moveleft 913","-moveright 914"};
 ControllerState c={0};U idx=active&&move_enabled?hand_index(1):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(valid&&(idx!=move_device||move_axis<0)){
  move_device=idx;move_axis=stick_axis_override;
  if(move_axis<0)for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);if(!err&&t==2){move_axis=i;break;}}
  if(move_axis<0)move_axis=0; /* Touch legacy mappings usually use axis0. */
  lognum("MOVE: left stick axis: ",move_axis);move_armed=0;
 }
 float x=valid?c.axes[move_axis][0]:0,y=valid?c.axes[move_axis][1]:0;
 if(!finitef(x)||!finitef(y)||absf(x)>1.05f||absf(y)>1.05f)valid=0;
 float dz=(float)stick_deadzone*.01f;
 if(!valid){move_armed=0;move_device=0xffffffffu;}
 else if(absf(x)<dz*.65f&&absf(y)<dz*.65f)move_armed=1;
 if(valid&&snap_offset!=0.0f)snap_move_basis(snap_offset,&x,&y);
 float values[4]={y,-y,-x,x};
 for(int i=0;i<4;i++){
  int want=valid&&move_armed&&values[i]>(move_down[i]?dz*.65f:dz);
  if(want!=move_down[i]){const char *cmd=want?on[i]:off[i];V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);move_down[i]=want;log_line(cmd);}
 }
}
/* The beta FirePortal(bool, Vector*) accepts a world-space direction override.
   Only redirect the two verified player attack call sites, and only for the
   local single-player portal gun while a Touch trigger is active. */
typedef U (__thiscall *FirePortalFn)(void *,int,const float *);
static unsigned char *server_base;static FirePortalFn original_fire;
static int aim_installed,aim_rejected;static float gun_direction[3],body_yaw;static DWORD body_stamp;static int body_valid;static DWORD aim_stamp;static int aim_valid;
static U __fastcall hooked_fire(void *weapon,void *unused,int portal2,const float *dir){
 (void)unused;const float *use=dir;float d[3];
 if(!dir&&aim_enabled&&hands_enabled&&aim_valid&&owner_thread&&current_thread()==owner_thread&&
    (DWORD)(ticks_ms()-aim_stamp)<250&&portal2>=0&&portal2<=1&&trigger_down[portal2]&&weapon&&
    *(void ***)weapon==(void **)(server_base+0x4f11c4)){
  /* gpGlobals is the pointer used for curtime at +0xc in this build.
     Source 2009 maxClients is +0x14. Only listen-server single-player. */
  unsigned char *globals=*(unsigned char **)(server_base+0x5fcda0);
  U owner=*(U *)((unsigned char *)weapon+0x4dc);
  if(globals&&*(int *)(globals+0x14)==1&&owner!=0xffffffffu&&(owner&0xffffu)==1){
   for(int i=0;i<3;i++)d[i]=gun_direction[i];use=d;
   logfloat("AIM: controller shot X: ",d[0]);logfloat("AIM: controller shot Y: ",d[1]);logfloat("AIM: controller shot Z: ",d[2]);
  }
 }
 return original_fire(weapon,portal2,use);
}
static int patch_call(unsigned char *site,void *target){
 typedef int (WINAPI *Protect)(void *,U,U,U *);typedef int (WINAPI *Flush)(void *,const void *,U);
 HMODULE k=GetModuleHandleA("kernel32.dll");Protect protect=(Protect)GetProcAddress(k,"VirtualProtect");Flush flush=(Flush)GetProcAddress(k,"FlushInstructionCache");U old,tmp;
 if(!protect||!flush||!protect(site,5,0x40,&old))return 0;
 U rel=(U)target-(U)(site+5);for(int i=0;i<4;i++)site[1+i]=(unsigned char)(rel>>(8*i));
 flush((void *)-1,site,5);protect(site,5,old,&tmp);return 1;
}
static void install_aim(void){
 if(aim_installed||aim_rejected||!aim_enabled||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("server.dll");if(!b)return;
 U nt=*(U *)(b+0x3c);if(nt>4096||*(U *)(b+nt)!=0x4550||*(U *)(b+nt+0x50)<0x5fcda4){aim_rejected=1;return;}
 unsigned char *f=b+0x326ee0,*a=b+0x32751a,*c=b+0x32767a;void **vt=(void **)(b+0x4f11c4);
 if(f[0]!=0x81||f[1]!=0xec||f[2]!=0x18||f[3]!=1||f[0x61e]!=0xc2||f[0x61f]!=8||f[0x620]!=0||
    vt[274]!=b+0x3282b0||vt[275]!=b+0x328500||a[0]!=0xe8||c[0]!=0xe8||
    (U)(a+5)+*(U *)(a+1)!=(U)f||(U)(c+5)+*(U *)(c+1)!=(U)f){aim_rejected=1;log_line("AIM: server signature mismatch; stock aiming retained");return;}
 server_base=b;original_fire=(FirePortalFn)f;
 int left=patch_call(a,hooked_fire),right=patch_call(c,hooked_fire);
 if(left&&right){aim_installed=1;log_line("AIM: verified server FirePortal direction hooks installed");}
 else{if(left)patch_call(a,f);if(right)patch_call(c,f);aim_rejected=1;log_line("AIM: patch failed; stock aiming retained");}
}
/* Phase 5K: native pickup physics, scoped right-hand inputs.
   Both verified UpdateObject callsites belong to the player pickup path.
   No changes to entity origins, player view angles, or physics ownership. */
#include "carry_follow.h"
static unsigned char *carry_server;
static int carry_installed,carry_rejected,carry_ready;
static U carry_generation,carry_old_generation,carry_handle,carry_device;
static DWORD carry_stamp;
static float carry_start[3],carry_offset[3],carry_angles[3];
static void *carry_scope_player;
typedef unsigned char (__thiscall *CarryUpdateFn)(void *,void *,float);
typedef const float *(__thiscall *CarryAnglesFn)(void *);
typedef float *(__thiscall *CarryOriginFn)(void *,float *);
static CarryUpdateFn original_carry_update;
static CarryAnglesFn original_carry_angles;
static CarryOriginFn original_carry_origin;
static const float *__fastcall hooked_carry_angles(void *player,void *unused){
 (void)unused;
 if(carry_scope_player==player&&current_thread()==owner_thread)return carry_angles;
 return original_carry_angles(player);
}
static float *__fastcall hooked_carry_origin(void *player,void *unused,float *out){
 (void)unused;float *r=original_carry_origin(player,out);
 if(r&&carry_scope_player==player&&current_thread()==owner_thread)for(int i=0;i<3;i++)r[i]+=carry_offset[i];
 return r;
}
static unsigned char __fastcall hooked_carry_update(void *grab,void *unused,void *player,float error){
 (void)unused;
 if(!carry_follow||!carry_installed||!grab||!player||!sys||!hands_enabled||!neutral||!owner_thread||current_thread()!=owner_thread||carry_scope_player)
  return original_carry_update(grab,player,error);
 /* Check exact local listen-server player and live held entity handle. */
 unsigned char *globals=*(unsigned char **)(carry_server+0x5fcda0);
 unsigned char *list=*(unsigned char **)(carry_server+0x571298);
 if(!globals||*(int *)(globals+0x14)!=1||!list||*(void **)(list+0x14)!=player||*(void ***)player!=(void **)(carry_server+0x4ea28c))return original_carry_update(grab,player,error);
 U handle=*(U *)((unsigned char *)grab+0x2050);
 DWORD now=ticks_ms();
 if(handle==0xffffffffu||!body_valid||(DWORD)(now-body_stamp)>250||!((unsigned char (WINAPI *)(void))sys[38])()||!controller_game()||*((unsigned char *)player+0x12bc)){
  carry_ready=0;return original_carry_update(grab,player,error);
 }
 U idx=hand_index(2);static Pose poses[64];
 if(idx>=64){carry_ready=0;return original_carry_update(grab,player,error);}
 poses[idx].valid=poses[idx].connected=0;
 ((void (WINAPI *)(int,float,Pose *,U))sys[11])(1,(float)prediction_ms*.001f,poses,idx+1);
 Pose *p=&poses[idx];
 if(!hand_pose_valid(p)){carry_ready=0;return original_carry_update(grab,player,error);}
 float pos[3]={p->m[0][3],p->m[1][3],p->m[2][3]};
 float x=p->m[0][2],z=p->m[2][2],h=root(x*x+z*z);
 if(h<.001f){carry_ready=0;return original_carry_update(grab,player,error);}
 if(carry_new_session(carry_ready,carry_handle,handle,carry_device,idx,carry_old_generation,carry_generation,(DWORD)(now-carry_stamp))){
  for(int i=0;i<3;i++)carry_start[i]=pos[i];
  carry_ready=1;carry_handle=handle;carry_device=idx;carry_old_generation=carry_generation;
  log_line("CARRY: right-hand carry reference initialized");
 }
 carry_stamp=now;
 float yaw=wrap(body_yaw-center_yaw);
 carry_delta(carry_start,pos,cosine(yaw),sine(yaw),(float)units_per_meter*(float)carry_scale*.01f,(float)carry_limit_cm*.01f,carry_offset);
 carry_angles[0]=angle(p->m[1][2],h)+(float)gun_pitch_offset;
 if(carry_angles[0]>85)carry_angles[0]=85;if(carry_angles[0]<-85)carry_angles[0]=-85;
 carry_angles[1]=wrap(body_yaw+angle(x,z)-center_yaw);
 carry_angles[2]=0; /* Native carry routine controls object rotation. */
 carry_scope_player=player;
 unsigned char result=original_carry_update(grab,player,error);
 carry_scope_player=0;
 if(!result)carry_ready=0;
 static U updates;if(++updates==1)log_line("CARRY: native pickup update using right controller");
 if(updates%120==0){lognum("CARRY: tracked updates: ",updates);logfloat("CARRY: offset X: ",carry_offset[0]);logfloat("CARRY: offset Y: ",carry_offset[1]);logfloat("CARRY: offset Z: ",carry_offset[2]);}
 return result;
}
static void install_carry(void){
 if(carry_installed||carry_rejected||!carry_follow||!owner_thread||current_thread()!=owner_thread)return;
 unsigned char *b=(unsigned char *)GetModuleHandleA("server.dll");if(!b)return;
 U nt=*(U *)(b+0x3c);if(nt>4096||*(U *)(b+nt)!=0x4550||*(U *)(b+nt+0x50)<0x5fcda4){carry_rejected=1;return;}
 void **vt=(void **)(b+0x4ea28c),**pick=(void **)(b+0x4ef72c);
 unsigned char *f=b+0x322c80,*a=b+0x323bad,*c=b+0x32411d;
 if(vt[0]!=b+0x3035e0||vt[129]!=b+0xdc070||vt[130]!=b+0xdc2f0||vt[281]!=b+0x2d5b0||pick[0]!=b+0x323bf0||pick[95]!=b+0x323d90||
 f[0]!=0x55||f[1]!=0x8b||f[2]!=0xec||f[3]!=0x83||f[4]!=0xe4||f[5]!=0xf0||f[0xecc]!=0xc2||f[0xecd]!=8||
 a[0]!=0xe8||c[0]!=0xe8||(U)(a+5)+*(U *)(a+1)!=(U)f||(U)(c+5)+*(U *)(c+1)!=(U)f){carry_rejected=1;log_line("CARRY: beta signatures differ; stock pickup retained");return;}
 carry_server=b;original_carry_update=(CarryUpdateFn)f;original_carry_angles=(CarryAnglesFn)vt[130];original_carry_origin=(CarryOriginFn)vt[281];
 int pa=patch(&vt[130],hooked_carry_angles),po=pa&&patch(&vt[281],hooked_carry_origin);
 int ca=po&&patch_call(a,hooked_carry_update),cc=ca&&patch_call(c,hooked_carry_update);
 if(cc){carry_installed=1;log_line("CARRY: verified server pickup hooks installed");return;}
 if(ca)patch_call(a,f);if(po)patch(&vt[281],original_carry_origin);if(pa)patch(&vt[130],original_carry_angles);
 carry_rejected=1;log_line("CARRY: hook installation failed; stock pickup retained");
}

static void controller_snap(int active){
 static int armed,types[5],reported=-1;static unsigned mask;static U device=0xffffffffu;
 static DWORD diag_stamp;static float peaks[5];
 if(!snap_degrees||!active){armed=0;device=0xffffffffu;return;}
 U idx=hand_index(2);ControllerState c={0};
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 if(!valid){if(reported!=0){reported=0;log_line("TURN: right controller state unavailable");}armed=0;device=0xffffffffu;return;}
 if(reported!=1){reported=1;log_line("TURN: right controller state available");}
 if(idx!=device){device=idx;armed=0;
  lognum("TURN: right device index: ",idx);
  for(int i=0;i<5;i++){int err=0;int t=((int (WINAPI *)(U,int,int *))sys[23])(idx,3002+i,&err);types[i]=err?-1:t;peaks[i]=0;lognum("TURN: axis index: ",i);lognum("TURN: axis type: ",types[i]);}
  mask=snap_axis_mask(types,right_stick_axis);lognum("TURN: eligible axes mask: ",mask);diag_stamp=ticks_ms();
 }
 for(int i=0;i<5;i++)if(finitef(c.axes[i][0])&&absf(c.axes[i][0])<=1.05f&&absf(c.axes[i][0])>peaks[i])peaks[i]=absf(c.axes[i][0]);
 if((DWORD)(ticks_ms()-diag_stamp)>=2500){
  int seen=0;for(int i=0;i<5;i++)if(peaks[i]>.1f)seen=1;
  if(seen){for(int i=0;i<5;i++){lognum("TURN: peak X axis index: ",i);logfloat("TURN: peak absolute X bits: ",peaks[i]);}}
  for(int i=0;i<5;i++)peaks[i]=0;diag_stamp=ticks_ms();
 }
 int chosen,step=snap_axes_step(valid,c.axes,mask,(float)snap_threshold*.01f,&armed,&chosen);if(!step)return;
 snap_offset=snap_heading(snap_offset,(float)step*(float)snap_degrees);
 aim_valid=0;body_valid=0;publish_reticle(0,0);publish_camera(0,0);
 log_line(step>0?"TURN: VR heading snapped left":"TURN: VR heading snapped right");
 lognum("TURN: active right stick axis: ",chosen);logfloat("TURN: persistent yaw offset bits: ",snap_offset);
}
#include "grab_button.h"
static GrabButton grab_state={0,0,0xffffffffu};
static void controller_grab(int active){
 ControllerState c={0};U idx=active&&grab_enabled?hand_index(2):0xffffffffu;
 int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
 int change=grab_step(&grab_state,valid,idx,c.pressed);
 if(change){if(change>0){++carry_generation;carry_ready=0;}const char *cmd=change>0?"+use 921":"-use 921";
  V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
  log_line(change>0?"USE: right B pressed (+use 921)":"USE: right B released (-use 921)");}
}
static void controller_buttons(int tracking_ok){
 if(!owner_thread||current_thread()!=owner_thread)return;
 int in_game=controller_game();if(!controller_engine)return;
 int input_active=tracking_ok&&in_game&&hands_enabled&&sys&&((unsigned char (WINAPI *)(void))sys[38])();
 controller_snap(input_active);controller_move(input_active);controller_grab(input_active);int active=input_active&&buttons_enabled;
 if(!input_active){aim_valid=0;publish_reticle(0,0);}
 for(int i=0;i<2;i++){
  ControllerState c={0};U idx=active?hand_index(fire_role(right_grip_blue,i)):0xffffffffu;
  int valid=idx<64&&((unsigned char (WINAPI *)(U,ControllerState *,U))sys[33])(idx,&c,sizeof(c));
  int pressed=valid&&fire_pressed(right_grip_blue,i,c.pressed);
  int want=fire_gate(valid,pressed,&trigger_armed[i]);
  if(want!=trigger_down[i]){
   const char *cmd=i?(want?"+attack2 902":"-attack2 902"):(want?"+attack 901":"-attack 901");
   V(controller_engine,7,void (__thiscall *)(void *,const char *))(controller_engine,cmd);
   trigger_down[i]=want;log_line(cmd);
  }
 }
}
typedef void (__thiscall *GunViewFn)(void *,const float *,const float *);
static GunViewFn original_gunview;static int gun_installed,gun_rejected,gun_logged,gun_pose_status=-1;static U gun_calls;
static void __fastcall hooked_gunview(void *o,void *unused,const float *pos,const float *ang){
 (void)unused;configure_head();aim_valid=0;publish_reticle(0,0);
 if(!gun_calls++)log_line("HAND: player CalcViewModelView called");
 if(!sys||!hands_enabled||!neutral||!pos||!ang||!controller_game()){original_gunview(o,pos,ang);return;}
 U idx=hand_index(2);static Pose all[64];
 if(idx>=64){if(gun_pose_status!=0){gun_pose_status=0;log_line("HAND: right controller not assigned");}original_gunview(o,pos,ang);return;}
 all[idx].valid=all[idx].connected=0;
 ((void (WINAPI *)(int,float,Pose *,U))sys[11])(1,(float)prediction_ms*0.001f,all,idx+1);
 Pose *p=&all[idx];int ok=hand_pose_valid(p);if(ok!=gun_pose_status){gun_pose_status=ok;log_line(ok?"HAND: right controller tracked":"HAND: right controller pose invalid");}
 if(!ok){original_gunview(o,pos,ang);return;}
 for(int i=0;i<3;i++)if(!finitef(pos[i])||absf(pos[i])>1000000||!finitef(ang[i])||absf(ang[i])>360){original_gunview(o,pos,ang);return;}
 float reference_yaw=body_valid&&(DWORD)(ticks_ms()-body_stamp)<250?body_yaw:snap_heading(ang[1],snap_offset);
 float yaw=wrap(reference_yaw-center_yaw),off[3],newpos[3];
 pose_translation(center_pose,p->m,cosine(yaw),sine(yaw),(float)units_per_meter,1.5f,off);
 float x=p->m[0][2],z=p->m[2][2],h=root(x*x+z*z);
 if(h<0.001f){original_gunview(o,pos,ang);return;}
 float newang[3]={angle(p->m[1][2],h)+(float)gun_pitch_offset,wrap(reference_yaw+angle(x,z)-center_yaw),angle(-p->m[1][0],p->m[1][1])};
 float b[3][3];camera_basis(newang[0],newang[1],newang[2],b);
 for(int i=0;i<3;i++)gun_direction[i]=b[i][0];aim_stamp=ticks_ms();aim_valid=1;
 /* Visual-only: compress horizontal reach, preserve vertical reach, then move
    the model back along its forward axis. Do not change gameplay aim. */
 gun_visual_position(pos,off,gun_direction,(float)gun_reach_percent*.01f,(float)gun_setback_cm*.01f*(float)units_per_meter,newpos);
 original_gunview(o,newpos,newang);
 publish_reticle(pos,gun_direction);
 if(!gun_logged){gun_logged=1;log_line("HAND: compact controller reach applied to visible viewmodel (visual only)");}
 if(gun_calls%300==0){logfloat("HAND: gun yaw bits: ",newang[1]);logfloat("HAND: gun pitch bits: ",newang[0]);logfloat("HAND: gun X offset bits: ",off[0]);logfloat("HAND: gun Y offset bits: ",off[1]);logfloat("HAND: gun Z offset bits: ",off[2]);}
}
static void install_gunview(void){
 if(gun_installed||gun_rejected)return;unsigned char *b=(unsigned char *)GetModuleHandleA("client.dll");if(!b)return;
 U nt=*(U *)(b+0x3c);if(nt>4096||*(U *)(b+nt)!=0x4550||*(U *)(b+nt+0x50)<0x3dc374+221*4){gun_rejected=1;return;}
 void **v=(void **)(b+0x3dc374);unsigned char *f=b+0x1d6f00;
 if(v[0]!=b+0x1dbfe0||v[218]!=b+0x1db050||v[219]!=f||v[220]!=b+0xc7e40||f[0]!=0x83||f[1]!=0xec||f[2]!=0x3c||f[3]!=0x8b||f[0x16d]!=0xc2){gun_rejected=1;log_line("HAND: viewmodel table validation failed");return;}
 original_gunview=(GunViewFn)v[219];if(patch(&v[219],hooked_gunview)){gun_installed=1;log_line("HAND: player CalcViewModelView hook installed (slot 219)");}else{gun_rejected=1;log_line("HAND: viewmodel patch failed");}
}
static int recenter_key(void){typedef short (WINAPI *Key)(int);HMODULE u=GetModuleHandleA("user32.dll");Key f=u?(Key)GetProcAddress(u,"GetAsyncKeyState"):0;return f&&(f(0x77)&0x8000);}
static void __fastcall hooked_view(void *o,void *unused,void *setup){
 (void)unused;original_view(o,setup);if(!setup||!sys)return;
 if(!view_hits++)log_line("HEAD: client OverrideView called");
 if(owner_thread&&current_thread()!=owner_thread&&view_hits==1)log_line("HEAD: OverrideView on non-window thread; editing only its local camera setup");
 configure_head();install_aim();install_carry();
 Pose p={0};typedef void (WINAPI *GetPose)(int,float,Pose *,U);((GetPose)sys[11])(1,(float)prediction_ms*0.001f,&p,1);
 int status=(p.valid?1:0)|(p.connected?2:0)|(p.result<<2);
 if(status!=pose_status){pose_status=status;lognum("HEAD: pose valid: ",p.valid);lognum("HEAD: pose connected: ",p.connected);lognum("HEAD: tracking result: ",p.result);}
 controller_buttons(p.valid&&p.connected&&p.result==200);
 if(!p.valid||!p.connected||(p.result!=200&&p.result!=201)){neutral=0;body_valid=0;aim_valid=0;head_filter.ready=0;publish_camera(0,0);return;}
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!finitef(p.m[i][j])||absf(p.m[i][j])>(j==3?100.0f:1.01f))return;
 float x=p.m[0][2],z=p.m[2][2];
 float *a=(float *)((unsigned char *)setup+0x38),*origin=(float *)((unsigned char *)setup+0x2c);
 for(int i=0;i<3;i++)if(!finitef(a[i])||absf(a[i])>360||!finitef(origin[i])||absf(origin[i])>1000000)return;
 int key=recenter_key(),reset=!neutral||(key&&!rec_held);
 if(reset){aim_valid=0;carry_ready=0;if(root(x*x+z*z)<0.05f)return;center_yaw=angle(x,z);for(int i=0;i<3;i++)for(int j=0;j<4;j++)center_pose[i][j]=p.m[i][j];neutral=1;head_reset(&head_filter,0,0);log_line("HEAD: 6DoF reference set (F8 recenters)");}rec_held=key;
 float r[3][3];pose_relative(center_pose,p.m,r);
 /* Relative HMD orientation in Source axes. Columns are forward, left, up. */
 float h=root(r[0][2]*r[0][2]+r[2][2]*r[2][2]);
 float dy=angle(r[0][2],r[2][2]),dp=angle(r[1][2],h),dr=angle(-r[1][0],r[1][1]);
 /* In upright mode, derive pitch directly from gravity-aligned tracking
    space, not a possibly tilted recenter matrix. Keep only a yaw reference. */
 if(upright_portal_view){float level[3];level_head_angles(p.m,center_yaw,head_filter.ready?head_filter.yaw:0.0f,horizon_lock,level);dp=level[0];dy=level[1];dr=level[2];if(reset)head_reset(&head_filter,dy,dp);}
 float dt=head_elapsed_ms(reset);head_update(&head_filter,dy,dp,dt,(float)head_tau);
 if(head_tau){dy=head_filter.yaw;dp=head_filter.pitch;}
 /* Portal transitions can inject upside-down game pitch and roll. Keep
    the transformed horizontal heading, but make world up the tracking base.
    Never recenter the physical HMD on portal crossings. */
 float raw_pitch=a[0],raw_roll=a[2];
 float base_yaw=snap_heading(prepare_camera_base(a,upright_portal_view),snap_offset);
 a[1]=base_yaw;
 body_yaw=base_yaw;body_stamp=ticks_ms();body_valid=1;
 if(upright_portal_view){a[0]=dp;a[1]=wrap(base_yaw+dy);a[2]=dr;}else apply_rotation(a,dp,dy,dr);
 if(upright_portal_view){
  static int corrected;int tilted=absf(wrap(raw_pitch))>15.0f||absf(wrap(raw_roll))>15.0f;
  if(tilted&&!corrected){log_line("HEAD: game camera tilt suppressed; physical HMD orientation retained");logfloat("HEAD: game pitch bits: ",raw_pitch);logfloat("HEAD: game roll bits: ",raw_roll);logfloat("HEAD: game heading bits: ",base_yaw);}
  if(!tilted&&corrected)log_line("HEAD: game camera returned to upright range");
  corrected=tilted;
 }
 if(position_enabled&&p.result==200){float off[3];float yaw=wrap(base_yaw-center_yaw);pose_translation(center_pose,p.m,cosine(yaw),sine(yaw),(float)units_per_meter,0.65f,off);for(int i=0;i<3;i++)origin[i]+=off[i];
  static int pos_logged;if(!pos_logged&&absf(off[0])+absf(off[1])+absf(off[2])>0.5f){pos_logged=1;log_line("HEAD: physical translation applied to camera origin");}
  if(view_hits%300==0){logfloat("HEAD: position X units bits: ",off[0]);logfloat("HEAD: position Y units bits: ",off[1]);logfloat("HEAD: position Z units bits: ",off[2]);}
 }
 if(upright_portal_view&&late_camera)publish_camera(a,origin);
 if(!view_motion&&absf(dy)+absf(dp)+absf(dr)>1.0f){view_motion=1;log_line("HEAD: full rotational pose applied to camera setup");}
 if(view_hits%300==0){logfloat("HEAD: yaw delta float bits: ",dy);logfloat("HEAD: pitch delta float bits: ",dp);logfloat("HEAD: roll delta float bits: ",dr);}

}
static void install_view(void){
 if(view_installed||view_rejected)return;HMODULE h=GetModuleHandleA("client.dll");if(!h)return;
 unsigned char *base=(unsigned char *)h; /* verify PE image size, then exact table entries and prologue */
 U nt=*(U *)(base+0x3c);if(nt>4096||*(U *)(base+nt)!=0x4550||*(U *)(base+nt+0x50)<0x3de31c+18*4){view_rejected=1;log_line("HEAD: client image validation failed");return;}
 void **v=(void **)(base+0x3de31c);unsigned char *fn=base+0x97510;
 if(v[0]!=(void *)(base+0x1dfd20)||v[16]!=(void *)(base+0x243d50)||v[17]!=(void *)fn||v[18]!=(void *)(base+0x319220)||fn[0]!=0x83||fn[1]!=0xec||fn[2]!=0x40||fn[3]!=0x6a||fn[4]!=0xff){view_rejected=1;log_line("HEAD: unexpected client view table; no hook installed");return;}
 original_view=(ViewFn)v[17];if(patch(&v[17],hooked_view)){view_installed=1;log_line("HEAD: 2009 client OverrideView hook installed (slot 17, camera angles +0x38)");}else{view_rejected=1;log_line("HEAD: failed to patch OverrideView");}
}
static U frames;
/* A common symmetric tangent-space image, cropped separately to each
   eye's asymmetric projection, following the upstream Portal2VR method. */
static VRBounds eye_bounds[2]={{0,0,1,1},{0,0,1,1}};
static float half_x=1.0f,half_y=1.0f,fit_x=1.0f,fit_y=1.0f;
static float vr_fov,vr_aspect;
static AimMarker project_marker(const float *origin,const float *angles){
 AimMarker m={0};float point[3],basis[3][3];
 if(!reticle_enabled||!aim_enabled||!aim_installed||InterlockedCompareExchange(&reticle_lock,1,0)!=0)return m;
 int valid=reticle_sample.valid&&(DWORD)(ticks_ms()-reticle_sample.stamp)<200;
 if(valid)for(int i=0;i<3;i++)point[i]=reticle_sample.point[i];
 InterlockedExchange(&reticle_lock,0);if(!valid)return m;
 camera_basis(angles[0],angles[1],angles[2],basis);
 m.valid=aim_project(point,origin,basis,half_x,half_y,&m.u,&m.v);m.stamp=ticks_ms();return m;
}
static void save_marker(AimMarker *dst,AimMarker m){if(InterlockedCompareExchange(&marker_lock,1,0)==0){*dst=m;InterlockedExchange(&marker_lock,0);}}
static void draw_marker(AimMarker *src,U w,U h){
 AimMarker m={0};if(InterlockedCompareExchange(&marker_lock,1,0)!=0)return;m=*src;InterlockedExchange(&marker_lock,0);
 if(m.valid&&(DWORD)(ticks_ms()-m.stamp)<200){aim_draw(rgba,w,h,m.u,m.v);static int logged;if(!logged){logged=1;log_line("HUD: projected hand-aim reticle drawn");}}
}
static int projection_ready,render_installed,render_rejected,render_hits,full_logged,fit_logged;
static volatile LONG full_frame;
/* Present can run without a fresh main RenderView call (secondary views,
   menus, or multiple presents). Do not treat one missing call as a mode
   transition. Keep projection coverage through short gaps; return to fit
   only after two seconds without a validated main view. */
static int coverage_latched;
static DWORD coverage_last_ms;
static U coverage_misses;
static DWORD ticks_ms(void){
 typedef DWORD (WINAPI *TickFn)(void);
 static TickFn fn;
 if(!fn)fn=(TickFn)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetTickCount");
 return fn?fn():0;
}
static int select_coverage(void){
 DWORD now=ticks_ms();
 if(InterlockedExchange(&full_frame,0)!=0){
  if(!coverage_latched)log_line("DISPLAY: full coverage latched after validated main view");
  coverage_latched=1;coverage_last_ms=now;coverage_misses=0;
 }else if(coverage_latched){
  ++coverage_misses;
  static int gap_logged;if(!gap_logged){gap_logged=1;log_line("DISPLAY: transient missing main view; holding full coverage");}
  if((DWORD)(now-coverage_last_ms)>=2000){
   coverage_latched=0;log_line("DISPLAY: no validated main view for 2000 ms; returning to fit");
  }
 }
 return coverage_latched;
}
/* CViewRender::RenderView, slot 6. The caller at RVA 0x167032
   pushes (main view, HUD view, clear flags, draw flags), after writing
   FOV at +0x24 and aspect at +0x54 (RVA 0x166D59 and 0x166E17).
   The original begins by copying the main view; keep the HUD untouched. */
typedef void (__thiscall *RenderFn)(void *,void *,void *,int,int);
static RenderFn original_render;
#include "stereo_math.h"
/* IVRSystem_022 slot 4 returns the eye-to-head rigid transform by value.
   Rift CV1 has parallel eye axes. Reject materially canted eye optics rather
   than silently using incorrect stereo projections. */
typedef struct {float m[3][4];} EyeMatrix;
static float eye_local[2][3];static int eye_setup_ready;
static int init_eye_offsets(void){
 if(eye_setup_ready)return 1;
 typedef EyeMatrix (WINAPI *GetEye)(int);
 EyeMatrix m[2];for(int e=0;e<2;e++){m[e]=((GetEye)sys[4])(e);
  for(int i=0;i<3;i++)for(int j=0;j<4;j++)if(!finitef(m[e].m[i][j])||(j<3&&absf(m[e].m[i][j]-(i==j?1.0f:0.0f))>0.025f)||(j==3&&absf(m[e].m[i][j])>0.1f))return 0;
  for(int i=0;i<3;i++)eye_local[e][i]=m[e].m[i][3];
 }
 float ipd=eye_local[1][0]-eye_local[0][0];if(ipd<0.045f||ipd>0.085f)return 0;
 if(ipd_override_mm){float center=(eye_local[0][0]+eye_local[1][0])*0.5f;ipd=(float)ipd_override_mm*0.001f;eye_local[0][0]=center-ipd*0.5f;eye_local[1][0]=center+ipd*0.5f;}
 logfloat("STEREO: IPD meters bits: ",ipd);eye_setup_ready=1;return 1;
}
/* Snapshot the completed eye into a distinct non-MSAA default-pool surface.
   Do not CPU-read inside RenderView. At Present we read both snapshots. */
/* Persistent per-eye surfaces: no allocation or destruction on each frame.
   Scale only the captured pixels, not the game camera/projection. */
static int snapshot_eye(void *d,int e){
 void *bb=0,*rt=0;SurfDesc sd;HR hr=-1;const char *stage="STEREO: GetBackBuffer failed: ";
 if(BAD(hr=V(d,18,GetBB)(d,0,0,0,&bb))||!bb)goto fail;
 typedef HR (WINAPI *GetRT)(void *,U,void **);
 stage="STEREO: GetRenderTarget failed: ";if(BAD(hr=V(d,38,GetRT)(d,0,&rt))||!rt)goto fail;
 stage="STEREO: render target is not backbuffer: ";if(rt!=bb){hr=-1;goto fail;}
 stage="STEREO: backbuffer description failed: ";if(BAD(hr=V(bb,12,GetDesc)(bb,&sd)))goto fail;
 if(sd.w!=tw||sd.h!=th||(sd.format!=21&&sd.format!=22)){hr=-1;goto fail;}
 U w=sd.w*eye_scale/100,h=sd.h*eye_scale/100;
 /* MSAA resolve and resize in a single StretchRect is not portable. */
 if(sd.multi){w=sd.w;h=sd.h;static int msaa_warned;if(!msaa_warned){msaa_warned=1;lognum("STEREO: MSAA forces full-size capture; multisample type: ",sd.multi);}}
 if(!w||!h){hr=-1;goto fail;}
 if(eye_w!=w||eye_h!=h||eye_format!=sd.format){reset_eye_cache();eye_w=w;eye_h=h;eye_format=sd.format;lognum("STEREO: cached eye width: ",w);lognum("STEREO: cached eye height: ",h);}
 stage="STEREO: CreateRenderTarget failed: ";if(!eye_surface[e]&&(BAD(hr=V(d,28,CreateRT)(d,w,h,sd.format,0,0,0,&eye_surface[e],0))||!eye_surface[e]))goto fail;
 stage="STEREO: StretchRect failed: ";hr=V(d,34,Stretch)(d,bb,0,eye_surface[e],0,(w!=sd.w||h!=sd.h)?2:0);
 if(BAD(hr)&&(w!=sd.w||h!=sd.h))hr=V(d,34,Stretch)(d,bb,0,eye_surface[e],0,1);
 if(BAD(hr))goto fail;
 release(rt);release(bb);return 1;
 fail:lognum(stage,(U)hr);release(rt);release(bb);return 0;
}

static void __fastcall hooked_render(void *o,void *unused,void *setup,void *hud,int clear,int draw){
 (void)unused;
 if(!render_hits++)log_line("DISPLAY: RenderView hook called");
 if(stereo_in_render){original_render(o,setup,hud,clear,draw);return;}
 if(!setup||!projection_ready||!view_hits||!neutral||!tw||!th){original_render(o,setup,hud,clear,draw);return;}
 unsigned char *v=(unsigned char *)setup;
 int *rect=(int *)v;
 float *fov=(float *)(v+0x24),*aspect=(float *)(v+0x54);
 /* Only the full-size perspective main view, never portal subviews or ortho. */
 if(v[0x10]||rect[0]!=0||rect[1]!=0||rect[2]!=(int)tw||rect[3]!=(int)th||!finitef(*fov)||*fov<20||*fov>170||!finitef(*aspect)||*aspect<0||*aspect>5){
  if(!fit_logged){fit_logged=1;log_line("DISPLAY: secondary or invalid view ignored; coverage latch unchanged");lognum("DISPLAY: view x: ",rect[0]);lognum("DISPLAY: view y: ",rect[1]);lognum("DISPLAY: view width: ",rect[2]);lognum("DISPLAY: view height: ",rect[3]);logfloat("DISPLAY: original FOV bits: ",*fov);logfloat("DISPLAY: original aspect bits: ",*aspect);}
  original_render(o,setup,hud,clear,draw);return;
 }
 float old_fov=*fov,old_aspect=*aspect;
 float *main_angles=(float *)(v+0x38),old_angles[3],corrected_angles[3];
 int camera_corrected=0;
 if(upright_portal_view&&late_camera&&read_camera((float *)(v+0x2c),corrected_angles)){
  for(int i=0;i<3;i++){old_angles[i]=main_angles[i];main_angles[i]=corrected_angles[i];}
  camera_corrected=1;static int late_logged;if(!late_logged){late_logged=1;log_line("HEAD: gravity-aligned orientation applied at main RenderView");}
 }
 *fov=vr_fov;*aspect=vr_aspect;
 save_marker(&mono_marker,project_marker((float *)(v+0x2c),main_angles));
 if(!full_logged){full_logged=1;logfloat("DISPLAY: original horizontal FOV bits: ",old_fov);logfloat("DISPLAY: original aspect bits: ",old_aspect);logfloat("DISPLAY: VR horizontal FOV bits: ",vr_fov);logfloat("DISPLAY: VR aspect bits: ",vr_aspect);log_line("DISPLAY: full-coverage camera projection applied");}
 /* Use one tracking sample from OverrideView for both eyes. Keep the
    existing symmetric overscan projection and per-eye compositor crops. */
 if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)==current_thread()&&init_eye_offsets()){
  float *origin=(float *)(v+0x2c),*angles=(float *)(v+0x38),base[3],a[3],basis[3][3];
  for(int i=0;i<3;i++){base[i]=origin[i];a[i]=angles[i];}
  camera_basis(a[0],a[1],a[2],basis);
  drop_pair();stereo_in_render=1;int ok=1;
  for(int e=0;e<2;e++){
   float shift[3];stereo_offset(basis,eye_local[e],(float)units_per_meter,shift);
   for(int i=0;i<3;i++){origin[i]=base[i]+shift[i];angles[i]=a[i];}
   *fov=vr_fov;*aspect=vr_aspect;
   save_marker(&eye_marker[e],project_marker(origin,angles));
   original_render(o,setup,hud,clear|3,draw);
   if(!snapshot_eye(active_device,e)){ok=0;break;}
  }
  for(int i=0;i<3;i++){origin[i]=base[i];angles[i]=a[i];}
  *fov=vr_fov;*aspect=vr_aspect;
  if(ok){pair_thread=current_thread();stereo_pair=1;++pairs_captured;static int paired;if(!paired){paired=1;log_line("STEREO: two independent eye renders captured");}}
  else{drop_pair();InterlockedExchange(&stereo_failed,1);log_line("STEREO: snapshot failed; reverting to center camera for this session");original_render(o,setup,hud,clear|3,draw);}
  stereo_in_render=0;
 }else{
  if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)!=current_thread()){++thread_misses;static int thread_warned;if(!thread_warned){thread_warned=1;log_line("STEREO: render and Present threads differ; retaining mono on this view");}}
  if(stereo_enabled&&!stereo_failed&&active_device&&(DWORD)InterlockedCompareExchange(&present_thread,0,0)==current_thread()&&!eye_setup_ready){InterlockedExchange(&stereo_failed,1);log_line("STEREO: unsupported eye transforms; retaining mono");}
  original_render(o,setup,hud,clear,draw);
 }
 if(camera_corrected)for(int i=0;i<3;i++)main_angles[i]=old_angles[i];
 *fov=old_fov;*aspect=old_aspect;
 InterlockedExchange(&full_frame,1);
}
static void install_render(void){
 if(render_installed||render_rejected||!view_installed)return;
 HMODULE h=GetModuleHandleA("client.dll");if(!h)return;
 unsigned char *base=(unsigned char *)h;void **v=(void **)(base+0x3c20c4);unsigned char *fn=base+0x181120;
 if(v[5]!=(void *)(base+0x166b80)||v[6]!=(void *)fn||v[7]!=(void *)(base+0x1761e0)||fn[0]!=0x81||fn[1]!=0xec||fn[2]!=0xbc||fn[3]!=0x01||fn[4]!=0||fn[5]!=0){render_rejected=1;log_line("DISPLAY: RenderView signature mismatch; retaining fit mode");return;}
 original_render=(RenderFn)v[6];if(patch(&v[6],hooked_render)){render_installed=1;log_line("DISPLAY: 2009 CViewRender RenderView hook installed (slot 6)");}else{render_rejected=1;log_line("DISPLAY: RenderView hook failed");}
}
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static void get_eye_projection(void){
 float q[2][4];typedef void (WINAPI *Proj)(int,float *,float *,float *,float *);
 for(int e=0;e<2;e++){
  ((Proj)sys[2])(e,&q[e][0],&q[e][1],&q[e][2],&q[e][3]);
  for(int j=0;j<4;j++)if(!finitef(q[e][j])||absf(q[e][j])>10.0f){log_line("DISPLAY: invalid eye projection; using symmetric fallback");return;}
  if(q[e][0]>=-0.1f||q[e][1]<=0.1f||q[e][2]>=-0.1f||q[e][3]<=0.1f){log_line("DISPLAY: unexpected eye projection; using symmetric fallback");return;}
 }
 half_x=maxf(maxf(-q[0][0],q[0][1]),maxf(-q[1][0],q[1][1]));
 half_y=maxf(maxf(-q[0][2],q[0][3]),maxf(-q[1][2],q[1][3]));
 fit_x=minf(minf(-q[0][0],q[0][1]),minf(-q[1][0],q[1][1]));
 fit_y=minf(minf(-q[0][2],q[0][3]),minf(-q[1][2],q[1][3]));
 for(int e=0;e<2;e++){
  eye_bounds[e].u0=0.5f+0.5f*q[e][0]/half_x;
  eye_bounds[e].u1=0.5f+0.5f*q[e][1]/half_x;
  eye_bounds[e].v0=0.5f-0.5f*q[e][3]/half_y;
  eye_bounds[e].v1=0.5f-0.5f*q[e][2]/half_y;
  log_line(e?"DISPLAY: RIGHT eye bounds (float bits)":"DISPLAY: LEFT eye bounds (float bits)");
  logfloat(" uMin: ",eye_bounds[e].u0);logfloat(" uMax: ",eye_bounds[e].u1);
  logfloat(" vMin: ",eye_bounds[e].v0);logfloat(" vMax: ",eye_bounds[e].v1);
 }
 log_line("DISPLAY: separate asymmetric eye bounds initialized");
 vr_fov=2.0f*angle(half_x,1.0f);vr_aspect=half_x/half_y;
 if(finitef(vr_fov)&&finitef(vr_aspect)&&vr_fov>40&&vr_fov<160&&vr_aspect>0.3f&&vr_aspect<3.0f)projection_ready=1;
 logfloat("DISPLAY: target horizontal FOV bits: ",vr_fov);logfloat("DISPLAY: target aspect bits: ",vr_aspect);
}
static int upload_eye(void *d,int e){
 void **texture=&eye_tex[e];Locked lk;HR hr=-1;const char *stage="STEREO: missing eye surface: ";
 if(!eye_surface[e]||!eye_w||!eye_h)goto fail;
 stage="STEREO: CreateOffscreenPlainSurface failed: ";if(!eye_cpu[e]&&(BAD(hr=V(d,36,CreateOff)(d,eye_w,eye_h,eye_format,2,&eye_cpu[e],0))||!eye_cpu[e]))goto fail;
 void *cpu=eye_cpu[e];
 stage="STEREO: GetRenderTargetData failed: ";if(BAD(hr=V(d,32,CopyRT)(d,eye_surface[e],cpu)))goto fail;
 if(!*texture){TexDesc td={eye_w,eye_h,1,1,28,1,0,0,0x28,0,0};stage="STEREO: CreateTexture2D failed: ";if(BAD(hr=V(dev11,5,CreateTex)(dev11,&td,0,texture))||!*texture)goto fail;}
 stage="STEREO: allocation failed: ";if(!reserve_rgba(eye_w*eye_h*4))goto fail;
 stage="STEREO: LockRect failed: ";if(BAD(hr=V(cpu,13,Lock)(cpu,&lk,0,0x10)))goto fail;
 if(!lk.bits||lk.pitch<(int)(eye_w*4)){V(cpu,14,Unlock)(cpu);hr=-1;goto fail;}
 for(U y=0;y<eye_h;y++){U *dst=(U *)(rgba+y*eye_w*4);const U *src=(const U *)((const unsigned char *)lk.bits+y*(U)lk.pitch);for(U x=0;x<eye_w;x++){U c=src[x];dst[x]=0xff000000u|((c&0xffu)<<16)|(c&0xff00u)|((c>>16)&0xffu);}}
 V(cpu,14,Unlock)(cpu);draw_marker(&eye_marker[e],eye_w,eye_h);V(ctx11,48,Update)(ctx11,*texture,0,0,rgba,eye_w*4,0);return 1;
 fail:lognum(stage,(U)hr);return 0;
}
static int submit_stereo(void *d){
 if(!upload_eye(d,0)||!upload_eye(d,1)){InterlockedExchange(&stereo_failed,1);log_line("STEREO: eye upload failed; reverting to mono next frame");return 0;}
 static Pose poses[64];int hr=((int (WINAPI *)(void *,U,void *,U))comp[2])(poses,64,0,0);
 if(hr){lognum("STEREO: WaitGetPoses error: ",hr);return 0;}
 typedef int (WINAPI *Submit)(int,VRTexture *,VRBounds *,int);VRTexture l={eye_tex[0],0,1},r={eye_tex[1],0,1};
 int left=((Submit)comp[5])(0,&l,&eye_bounds[0],0),right=((Submit)comp[5])(1,&r,&eye_bounds[1],0);
 if(left||right){lognum("STEREO: left submit: ",left);lognum("STEREO: right submit: ",right);InterlockedExchange(&stereo_failed,1);return 0;}
 ((void (WINAPI *)(void))comp[8])();stereo_submitted=1;last_stereo_ms=ticks_ms();consecutive_stale=0;++pairs_submitted;static int success;if(!success){success=1;log_line("SUCCESS: independent LEFT and RIGHT eye textures submitted (STEREO TEST)");}return 1;
}
static void frame(void *d){
 if(stereo_in_render)return;
 if(active_device!=d){reset_eye_cache();stereo_submitted=0;if(active_device)release(active_device);active_device=d;V(d,1,ReleaseFn)(d);}
 InterlockedExchange(&present_thread,(LONG)current_thread());
 if(!start_vr()||!start_d3d11())return;if(!frames)get_eye_projection();++frames;static DWORD sample_ms;if(frames%120==1){DWORD now=ticks_ms();if(sample_ms){lognum("FRAME: elapsed ms for last 120 capture attempts: ",now-sample_ms);lognum("STEREO: fresh pairs captured in interval: ",pairs_captured);lognum("STEREO: fresh pairs submitted in interval: ",pairs_submitted);lognum("STEREO: stale presents in interval: ",pairs_stale);lognum("STEREO: render thread mismatches in interval: ",thread_misses);pairs_captured=pairs_submitted=pairs_stale=thread_misses=0;}sample_ms=now;}install_view();install_render();install_gunview();int full=select_coverage();if(frames%300==0){lognum("FRAME: captured frame count: ",frames);lognum("HEAD: camera hook calls: ",view_hits);}if(stereo_pair){
  if(pair_thread!=current_thread()){
   drop_pair();InterlockedExchange(&stereo_failed,1);
   log_line("STEREO: pair belongs to a different thread; live mono fallback latched");
  }else{
   int ok=submit_stereo(d);drop_pair();
   if(ok)return;
   InterlockedExchange(&stereo_failed,1);
   log_line("STEREO: pair submission failed; live mono fallback latched");
   /* WaitGetPoses/Submit may already have been called. Start mono next Present. */
   return;
  }
 }
 drop_pair();
 /* Avoid one-off mode changes but never hold an old stereo pair indefinitely. */
 if(stereo_submitted&&stereo_enabled&&!stereo_failed&&full){
  ++pairs_stale;++consecutive_stale;
  if(!stereo_stall(ticks_ms(),last_stereo_ms,consecutive_stale))return;
  InterlockedExchange(&stereo_failed,1);
  log_line("STEREO: fresh-pair watchdog expired; live mono fallback latched until restart");
  lognum("STEREO: consecutive missing pairs: ",consecutive_stale);
  lognum("STEREO: elapsed ms since fresh pair: ",ticks_ms()-last_stereo_ms);
 }
 consecutive_stale=0;
 stereo_submitted=0;void *bb=0,*resolved=0,*cpu=0;SurfDesc sd;Locked lk;HR hr=0;const char *stage="GetBackBuffer";
 hr=V(d,18,GetBB)(d,0,0,0,&bb);if(BAD(hr)||!bb)goto done;
 stage="GetDesc";hr=V(bb,12,GetDesc)(bb,&sd);if(BAD(hr))goto done;
 if(sd.format!=21&&sd.format!=22){stage="Unsupported D3D9 format";hr=sd.format;goto done;}
 if(sd.multi){stage="CreateRenderTarget";hr=V(d,28,CreateRT)(d,sd.w,sd.h,sd.format,0,0,0,&resolved,0);if(BAD(hr)||!resolved)goto done;stage="StretchRect";hr=V(d,34,Stretch)(d,bb,0,resolved,0,0);if(BAD(hr))goto done;}
 stage="CreateOffscreenPlainSurface";hr=V(d,36,CreateOff)(d,sd.w,sd.h,sd.format,2,&cpu,0);if(BAD(hr)||!cpu)goto done;
 stage="GetRenderTargetData";hr=V(d,32,CopyRT)(d,resolved?resolved:bb,cpu);if(BAD(hr))goto done;
 U format=28; /* DXGI_FORMAT_R8G8B8A8_UNORM */ if(!tex11||tw!=sd.w||th!=sd.h||tf!=format){release(tex11);release(tex_right);tex11=tex_right=0;TexDesc td={sd.w,sd.h,1,1,format,1,0,0,0x28,0,0};stage="CreateTexture2D";hr=V(dev11,5,CreateTex)(dev11,&td,0,&tex11);if(BAD(hr)||!tex11)goto done;tw=sd.w;th=sd.h;tf=format;lognum("Backbuffer width: ",tw);lognum("Backbuffer height: ",th);lognum("D3D9 backbuffer format: ",sd.format);lognum("D3D11 upload format: ",format);}
 stage="RGBA allocation";if(!sd.w||!sd.h||sd.w>8192||sd.h>8192||!reserve_rgba(sd.w*sd.h*4)){hr=-1;goto done;}
 stage="LockRect";hr=V(cpu,13,Lock)(cpu,&lk,0,0x10);if(BAD(hr))goto done;
 if(!lk.bits||lk.pitch<(int)(sd.w*4)){V(cpu,14,Unlock)(cpu);stage="Invalid readback pitch";hr=-1;goto done;}
 /* Preserve the source aspect in tangent space, not in pixel space.
    Fit within the intersection of both eye frusta to avoid clipping. */
 float source_aspect=(float)sd.w/(float)sd.h;
 float image_half_y=0.80f*minf(fit_y,fit_x/source_aspect);
 float image_half_x=image_half_y*source_aspect;
 U dw=(U)((float)sd.w*image_half_x/half_x),dh=(U)((float)sd.h*image_half_y/half_y);
 if(!dw)dw=1;if(!dh)dh=1;if(dw>sd.w)dw=sd.w;if(dh>sd.h)dh=sd.h;
 if(full){dw=sd.w;dh=sd.h;}
 U ox=(sd.w-dw)/2,oy=(sd.h-dh)/2;
 if(full){
  for(U y=0;y<sd.h;y++){U *dst=(U *)(rgba+y*sd.w*4);const U *src=(const U *)((const unsigned char *)lk.bits+y*(U)lk.pitch);
   for(U x=0;x<sd.w;x++){U c=src[x];dst[x]=0xff000000u|((c&0xffu)<<16)|(c&0xff00u)|((c>>16)&0xffu);}}
 }else for(U y=0;y<sd.h;y++){unsigned char *dst=rgba+y*sd.w*4;int inside=y>=oy&&y<oy+dh;const unsigned char *src=inside?(const unsigned char *)lk.bits+((y-oy)*sd.h/dh)*(U)lk.pitch:0;
  for(U x=0;x<sd.w;x++){if(inside&&x>=ox&&x<ox+dw){const unsigned char *pix=src+((x-ox)*sd.w/dw)*4;dst[0]=pix[2];dst[1]=pix[1];dst[2]=pix[0];}else dst[0]=dst[1]=dst[2]=0;dst[3]=255;dst+=4;}}
 static int last_full=-1;
 if(full!=last_full){last_full=full;log_line(full?"DISPLAY: full-coverage mono texture":"DISPLAY: safe centered fit texture");lognum("DISPLAY: image width: ",dw);lognum("DISPLAY: image height: ",dh);}

 V(cpu,14,Unlock)(cpu);if(full)draw_marker(&mono_marker,sd.w,sd.h);V(ctx11,48,Update)(ctx11,tex11,0,0,rgba,sd.w*4,0);
 /* WaitGetPoses with a correctly sized, aligned array of 64 TrackedDevicePose_t structs. */
 static Pose poses[64];stage="WaitGetPoses";hr=((int (WINAPI *)(void *,U,void *,U))comp[2])(poses,64,0,0);if(hr)goto done;
 VRTexture t={tex11,0,1};typedef int (WINAPI *Submit)(int,VRTexture *,VRBounds *,int);stage="Submit left: ";hr=((Submit)comp[5])(0,&t,&eye_bounds[0],0);if(hr)goto done;stage="Submit right: ";hr=((Submit)comp[5])(1,&t,&eye_bounds[1],0);if(hr)goto done;((void (WINAPI *)(void))comp[8])();if(!frame_logged){log_line("SUCCESS: mono frame submitted with separate eye projection bounds");frame_logged=1;}static int full_submitted;if(full&&!full_submitted){full_submitted=1;log_line("SUCCESS: full-coverage mono frame submitted to both eyes");}goto cleanup;
 done: if(last_failure!=stage||last_error!=hr){lognum(stage,(U)hr);last_failure=stage;last_error=hr;}
 cleanup: release(cpu);release(resolved);release(bb);
}
typedef HR (WINAPI *Present)(void *,const void *,const void *,void *,const void *);
typedef HR (WINAPI *CreateDevice)(void *,U,U,void *,U,void *,void **);
typedef HR (WINAPI *GetSC)(void *,U,void **);
typedef HR (WINAPI *SCPresent)(void *,const void *,const void *,void *,const void *,U);
typedef HR (WINAPI *ResetFn)(void *,void *);static ResetFn orig_reset;static void **reset_table;
static HR WINAPI hooked_reset(void *d,void *params){reset_eye_cache();stereo_submitted=0;tw=th=0;return orig_reset(d,params);}
static Present orig_present;static CreateDevice orig_create;static SCPresent orig_sc;static void **create_table,**present_table,**sc_table;
static int patch(void **slot,void *hook){typedef int (WINAPI *Protect)(void *,U,U,U *);Protect protect=(Protect)GetProcAddress(GetModuleHandleA("kernel32.dll"),"VirtualProtect");U old,tmp;if(!protect||!protect(slot,4,0x40,&old))return 0;*slot=hook;protect(slot,4,old,&tmp);return 1;}
static HR WINAPI hooked_present(void *d,const void *a,const void *b,void *c,const void *e){int own=InterlockedCompareExchange(&busy,1,0)==0;if(own)frame(d);HR hr=orig_present(d,a,b,c,e);if(own)InterlockedExchange(&busy,0);return hr;}
static HR WINAPI hooked_sc(void *s,const void *a,const void *b,void *c,const void *e,U flags){int own=InterlockedCompareExchange(&busy,1,0)==0;void *d=0;if(own){typedef HR (WINAPI *GetDev)(void *,void **);if(!BAD(V(s,8,GetDev)(s,&d))&&d){frame(d);release(d);}}HR hr=orig_sc(s,a,b,c,e,flags);if(own)InterlockedExchange(&busy,0);return hr;}
static HR WINAPI hooked_create(void *o,U a,U b,void *c,U e,void *p,void **d){HR hr=orig_create(o,a,b,c,e,p,d);if(!BAD(hr)&&d&&*d){set_owner(c);void **v=*(void ***)*d;if(!reset_table){orig_reset=(ResetFn)v[16];if(patch(&v[16],hooked_reset))reset_table=v;}if(!present_table){orig_present=(Present)v[17];if(patch(&v[17],hooked_present)){present_table=v;log_line("D3D9 device Present hook installed");}}void *s=0;if(!BAD(V(*d,14,GetSC)(*d,0,&s))&&s){v=*(void ***)s;if(!sc_table){orig_sc=(SCPresent)v[3];if(patch(&v[3],hooked_sc)){sc_table=v;log_line("D3D9 swapchain Present hook installed");}}release(s);}}return hr;}
void *WINAPI ProxyCreate9(unsigned version){HMODULE m=system_d3d();if(!m)return 0;typedef void *(WINAPI *Fn)(unsigned);Fn f=(Fn)GetProcAddress(m,"Direct3DCreate9");if(!f)return 0;void *r=f(version);if(r&&!create_table){void **v=*(void ***)r;orig_create=(CreateDevice)v[16];if(patch(&v[16],hooked_create)){create_table=v;log_line("Phase 5K: D3D9 CreateDevice hook installed");}else log_line("ERROR: could not install CreateDevice hook");}return r;}

void WINAPI ProxySetOptions(DWORD options){HMODULE m=system_d3d(); if(m){typedef void (WINAPI *Fn)(DWORD); Fn f=(Fn)GetProcAddress(m,"D3DPERF_SetOptions"); if(f)f(options);}}
int WINAPI DllMain(HMODULE h,DWORD reason,void *reserved){(void)reserved;if(reason==1)self=h;return 1;}
void * __cdecl memcpy(void *dst,const void *src,unsigned n){unsigned char *d=dst;const unsigned char *s=src;while(n--)*d++=*s++;return dst;}

int _fltused=0;
