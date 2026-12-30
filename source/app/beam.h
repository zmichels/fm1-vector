/* VECTOR • panel and interrupt boundary. All angles in degrees, except
 * turns (thousandths of a turn per drawing) and rx, ry, drift (millihertz).
 * The Z axis shares the original Drift control. Size is a percentage. */
#pragma once
#include "plat.h"
#include "vector.h"
#include "motion.h"
#include "bank.h"
typedef struct {
    int order300,phase,teeth,roll,tilt,depth,turns,drift;
    int rx,ry,size;
    int mode,a,b,loops,snap;
    int root,midi,oct,cents,scale,sec,touch,returning;
} VScene;
typedef struct {
    VScene p;
    int play,run,hold,pressure;
    unsigned cmd;
} VInput;
enum { VP_RECALL=1,VP_RECORD=2,VP_TOGGLE=4,VP_PAUSE=8,VP_PANIC=16 };
typedef struct {
    int depth,loop,progress,seconds10,locked,span;
    unsigned head;
} VView;
enum { VP_TRACE=4096 };
extern VInput vp_input;
extern VView vp_view;
extern volatile int8_t vp_trace[VP_TRACE][2];
void beam_init(void);
void beam_render(int32_t *lr,uint32_t n,uint32_t master);
