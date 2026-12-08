#include <assert.h>
#include "grab_button.h"
int main(void){
 GrabButton s={0,0,0xffffffffu};
 assert(grab_step(&s,1,2,2)==0); /* held at startup */
 assert(grab_step(&s,1,2,0)==0);
 assert(grab_step(&s,1,2,1ULL<<7)==0); /* A */
 assert(grab_step(&s,1,2,1ULL<<2)==0); /* grip */
 assert(grab_step(&s,1,2,1ULL<<33)==0); /* trigger */
 assert(grab_step(&s,1,2,2)==1);
 assert(grab_step(&s,1,2,2)==0);
 assert(grab_step(&s,1,2,0)==-1);
 assert(grab_step(&s,1,2,2)==1);
 assert(grab_step(&s,0,2,2)==-1); /* tracking/input lost */
 assert(grab_step(&s,1,2,2)==0); /* no press until released */
 assert(grab_step(&s,1,2,0)==0);
 assert(grab_step(&s,1,2,2)==1);
 assert(grab_step(&s,1,3,2)==-1); /* controller changed */
 assert(grab_step(&s,1,3,2)==0);
 assert(grab_step(&s,1,3,0)==0);
 assert(grab_step(&s,1,3,2|(1ULL<<33))==1); /* simultaneous firing */
 assert(grab_step(&s,1,3,0)==-1);
 return 0;
}
