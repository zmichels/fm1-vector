/* Stereo X/Y output for the FM-1. The audio interrupt owns the oscillator,
 * input events, gesture buffer and pre-monitor trail. No display I/O here. */
#include "beam.h"
#include "fastmath.h"

#define VP_SR (24000000.f/544.f)
VInput vp_input;
VView vp_view;
PLAT_SPARE volatile int8_t vp_trace[VP_TRACE][2];
static float vp_gain;
static unsigned vp_total;
static int vp_reset;

static void configure_beam(int fresh) {
    const VScene *s=&vp_input.p;
    Patch p={
        .order=s->order300/300.f,
        .teeth=s->mode==WIRE?.5f+s->tilt/180.f:s->teeth*.01f,
        .spin=s->drift*.001f,
        .depth=s->depth*.0001f,
        .hz=440.f*fm_exp2f((s->midi-69+s->cents*.01f)/12.f),
        .scrub=s->mode==RATIO?0:s->phase/180.f,
        .push=vp_input.pressure*s->touch/12700.f,
        .mode=s->mode,.hold=vp_input.hold,
        .turns=s->turns*.001f
    };
    if(fresh)vector_init(VP_SR,&p);
    else vector_set(&p);
    int phase=s->mode==RATIO?s->phase:s->mode==WIRE?s->roll:0;
    vector_program(phase/360.f,s->loops,s->a,s->b,vp_input.run?s->sec:0);
    vector_axes(s->rx*.001f,s->ry*.001f,s->size*.01f);
}

void beam_init(void){
    vp_gain=0;vp_total=0;vp_reset=0;
    vp_view=(VView){0};
    configure_beam(1);
}

void beam_render(int32_t *lr,uint32_t n,uint32_t master){
    static float xy[256*2];
    if(!n)return;
    unsigned cmd=vp_input.cmd;
    vp_input.cmd=0;
    if(cmd&VP_PANIC){
        vp_gain=0;motion_clear();
    }
    /* A preset alone resets the beam. Ramp the old sound out over one
       block, then start the new coordinates together at zero amplitude.
       Pitch, algorithm and hands-on shape edits never reset phase. */
    if(cmd&VP_RECALL)vp_reset=1;
    int fading=vp_reset&&vp_gain>0;
    if(fading)vp_input.cmd=cmd&(VP_RECORD|VP_TOGGLE|VP_PAUSE);
    else{
        if(vp_reset)vp_total=0;
        configure_beam(vp_reset);
        vp_reset=0;
        if((cmd&VP_PAUSE)&&motion_state()==MOTION_PLAYING)motion_toggle();
        if(cmd&VP_RECORD)motion_record();
        if(cmd&VP_TOGGLE)motion_toggle();
    }
    /* The same conservative trim and de-zipper apply to both axes.
       The physical master still opens from true silence. */
    float target=vp_input.play&&!fading?(master>4096?4096:master)*(8388607.f*.32f/4096):0;
    float step=(target-vp_gain)/n;
    while(n){
        unsigned chunk=n>256?256:n;
        vector_render(xy,(int)chunk);
        for(unsigned i=0;i<chunk;i++){
            unsigned j=vp_total++&(VP_TRACE-1);
            float x=xy[2*i],y=xy[2*i+1];
            /* The square preview has 67 px per half axis. Reserve room
             * for a full-scale vertex at the maximum 120% Size. */
            vp_trace[j][0]=(int8_t)(x*72.f);
            vp_trace[j][1]=(int8_t)(y*72.f);
            vp_gain+=step;
            *lr++=(int32_t)(x*vp_gain);
            *lr++=(int32_t)(y*vp_gain);
        }
        n-=chunk;
    }
    vp_gain=target;
    vp_view.head=vp_total;
    float hz=vector_frame_hz();
    int frames=vp_input.p.turns%1000?2:1;
    int span=hz>0?clamp((int)(frames*VP_SR/hz+1),2,VP_TRACE-1024):2;
    vp_view.span=vp_total<(unsigned)span?(int)vp_total:span;
    vp_view.depth=(int)(vector_position()*10000+.5f);
    vp_view.loop=motion_state();
    vp_view.progress=(int)(motion_progress()*222.f);
    vp_view.seconds10=(int)(motion_seconds()*10+.5f);
    vp_view.locked=vector_locked();
}
