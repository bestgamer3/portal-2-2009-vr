#ifndef FIRE_BUTTONS_H
#define FIRE_BUTTONS_H
/* Source attack slot: 0 primary/blue, 1 secondary/orange (green with assets). */
static int fire_role(unsigned remap,int slot){return remap||slot==0?2:1;}
static int fire_pressed(unsigned remap,int slot,unsigned long long pressed){return (int)((pressed>>(remap&&slot==0?2:33))&1u);}
static int fire_gate(int valid,int pressed,int *armed){if(!valid)*armed=0;else if(!pressed)*armed=1;return valid&&pressed&&*armed;}
#endif
