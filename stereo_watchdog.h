#ifndef STEREO_WATCHDOG_H
#define STEREO_WATCHDOG_H
/* Hold a previous pair only briefly; once the stream stalls, latch the
   center-camera fallback for the rest of this session. Unsigned subtraction
   also handles the Windows tick counter wrapping. */
static int stereo_stall(unsigned now,unsigned last,unsigned misses){
 return misses>=6u || (unsigned)(now-last)>=150u;
}
#endif
