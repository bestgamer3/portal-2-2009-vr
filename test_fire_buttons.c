#include <assert.h>
#include "fire_buttons.h"
int main(void){int a=0; assert(fire_role(1,0)==2&&fire_role(1,1)==2); assert(fire_role(0,0)==2&&fire_role(0,1)==1);assert(fire_pressed(1,0,1ULL<<2));assert(!fire_pressed(1,0,1ULL<<33));assert(fire_pressed(1,1,1ULL<<33));assert(!fire_pressed(1,1,1ULL<<2));assert(fire_pressed(0,0,1ULL<<33));assert(fire_pressed(0,1,1ULL<<33));assert(!fire_gate(1,1,&a));assert(!fire_gate(1,0,&a));assert(fire_gate(1,1,&a));assert(!fire_gate(0,1,&a));assert(!fire_gate(1,1,&a));assert(!fire_gate(1,0,&a));assert(fire_gate(1,1,&a));return 0;}
