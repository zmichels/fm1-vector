/* Independent implementation from Hohnerlein, Rest & Smith, ICMC 2016.
 * The edge stays in phase across carrier wraps, even at fractional orders.
 * No allocation, display, device I/O or wall clock inside the renderer. */
#include "vector.h"
#include "motion.h"
#include "solids.h"
#define VECTOR_FM1 1
#ifdef VECTOR_FM1
#include "fastmath.h"
#define sinf fm_sinf
#define floorf fm_floorf
#define expf fm_expf
#define fabsf fm_fabsf
#define sqrtf fm_sqrtf
#else
#include <math.h>
#endif

#define TAU 6.2831853071795864769f
#define UNIT (1.0f / 4294967296.0f)
#define SUB 2
#define PERIOD 16
#define COUNT 1024
static float sine[COUNT+1];
typedef struct {
    Patch want, now;
    float sr, smooth, smooth_p, dt, phase_time, speed;
    uint32_t angle, spin_inc, frame_inc;
    int locked;
    uint32_t master, master_inc;
    int winding, pair[2], prior[2], direction, started;
    float cross, phase, phase_goal, seconds, sweep, mix_xy;
    float wc[3], orbit, polar, balance;
    float sharp, azimuth, skew;
    float mix[MODE_COUNT], order, roundness;
    const Solid *solid, *last_solid;
    float last_yaw,last_tilt,last_roll,last_depth;
    float projected[16][3];
    uint32_t axis_angle[2];
    float axis_goal[2],axis_rate[2],basis[5],basis_step[5],basis_end[5];
    float size,size_goal,size_step,size_end;
    int rotating;
    int n, write;
    uint32_t scan, p, u, phase_inc, edge_inc;
    float a, tooth, gain, pm, offset;
    float hist[16][2];
} Osc;
static Osc v;
static float clip(float x,float lo,float hi) {return x<lo?lo:x>hi?hi:x;}
static float fract(float a) {return a-floorf(a);}
static float lerp(float a,float b,float t) {return a+(b-a)*t;}
static float sin_turn(float x) {
    float a=fract(x)*COUNT;
    int k=(int)a;
    if (k>=COUNT) k=0;
    return lerp(sine[k],sine[k+1],a-(int)a);
}
static float cos_turn(float x){return sin_turn(x+.25f);}
/* A cosine traverse with a continuous attack and reversal. On engagement
   find the nearest phase on the current leg, keeping the hand-set value. */
static float traverse(float t){return .5f-.5f*cos_turn(t);}
static float phase_for(float morph){
    float lo=0,hi=.5f;
    for(int i=0;i<16;i++){
        float mid=.5f*(lo+hi);
        if(traverse(mid)<morph)lo=mid;
        else hi=mid;
    }
    return .5f*(lo+hi);
}
static int valid_pair(int r){
    return r>=0x11 && r<0x60 && (r&15)>0 && (r&15)<=8;
}
void vector_program(float phase_turns,int windings,int a,int b,float seconds) {
    v.winding=windings<1?1:windings>3?3:windings;
    v.phase_goal=clip(phase_turns,-.5f,.5f);
    if(!v.started){
        v.phase=v.phase_goal;
        for(int k=0;k<3;k++)v.wc[k]=(k+1==v.winding);
    }
    if(!valid_pair(a))a=0x23;
    if(!valid_pair(b))b=0x34;
    if(v.pair[0]!=a||v.pair[1]!=b){
        v.prior[0]=v.pair[0];v.prior[1]=v.pair[1];
        v.pair[0]=a;v.pair[1]=b;
        v.cross=v.started?0:1;
    }
    seconds=seconds>0?clip(seconds,1,120):0;
    if(seconds>0 && !v.seconds){
        float t=phase_for(v.now.depth);
        v.sweep=v.direction<0?1-t:t;
    }
    v.seconds=seconds;
}
float vector_position(void){return v.mix_xy;}
float vector_angle(void){return v.angle*UNIT;}
float vector_frame_hz(void){return v.frame_inc*UNIT*(v.sr*SUB);}
float vector_spin_hz(void){return v.speed;}
int vector_locked(void){return v.locked;}
void vector_axes(float x_hz,float y_hz,float size){
    v.axis_goal[0]=clip(x_hz,-2,2);
    v.axis_goal[1]=clip(y_hz,-2,2);
    v.size_goal=clip(size,0,1.2f);
    if(!v.started){
        v.size_end=v.size=v.size_goal;
        for(int i=0;i<2;i++)v.axis_rate[i]=v.axis_goal[i];
    }
}
/* Integrate independently of note pitch. Fixed-point angles retain very
   slow signed rotations indefinitely. Interpolate the two visible rows
   of Ry * Rx between ticks so a fast sweep has no control-rate steps. */
static void axes_tick(void){
    v.size=v.size_end;
    v.size_end=lerp(v.size,v.size_goal,v.smooth);
    if(fabsf(v.size_goal-v.size_end)<.00001f)v.size_end=v.size_goal;
    v.size_step=(v.size_end-v.size)/PERIOD;
    if(!v.rotating&&!v.axis_goal[0]&&!v.axis_goal[1])return;
    int moving=0;
    for(int i=0;i<2;i++){
        float r=lerp(v.axis_rate[i],v.axis_goal[i],v.smooth_p);
        if(fabsf(r-v.axis_goal[i])<.000001f)r=v.axis_goal[i];
        v.axis_rate[i]=r;
        uint32_t step=(uint32_t)(fabsf(r)*(v.dt/UNIT)+.5f);
        v.axis_angle[i]+=r<0?0u-step:step;
        if(step||v.axis_angle[i])moving=1;
    }
    v.rotating=moving;
    const float a=v.axis_angle[0]*UNIT,b=v.axis_angle[1]*UNIT;
    const float sx=sin_turn(a),cx=cos_turn(a),sy=sin_turn(b),cy=cos_turn(b);
    const float next[5]={cy,sy*sx,sy*cx,cx,-sx};
    for(int i=0;i<5;i++){
        v.basis[i]=v.basis_end[i];
        v.basis_end[i]=next[i];
        v.basis_step[i]=(next[i]-v.basis[i])/(PERIOD*SUB);
    }
}
void vector_set(const Patch *p) {
    v.want=*p;
    v.want.order=clip(p->order,2.1f,12.f);
    v.want.hz=clip(p->hz,24,1100);
    v.want.teeth=clip(p->teeth,0,1);
    v.want.depth=clip(p->depth,0,1);
    v.want.spin=clip(p->spin,-2,2);
    v.want.turns=clip(p->turns,-6,6);
    v.want.scrub=clip(p->scrub,-1,1);
    v.want.push=clip(p->push,-1,1);
    if(p->mode<0 || p->mode>=MODE_COUNT)v.want.mode=0;
    if(v.want.mode==WIRE)v.want.order=floorf(clip(p->order,3,11)+.5f);
}
void vector_init(float sr,const Patch *patch) {
    v=(Osc){0};
    if (!sine[COUNT/4]) for(int i=0;i<=COUNT;i++)sine[i]=sinf(TAU*i/COUNT);
    sine[COUNT]=sine[COUNT/2]=0;
    motion_init(sr);
    v.sr=sr; v.dt=PERIOD/sr;
    v.size=v.size_goal=v.size_end=1;
    v.basis_end[0]=v.basis_end[3]=1;
    v.smooth=1-expf(-v.dt/.018f);
    v.smooth_p=1-expf(-v.dt/.007f);
    vector_set(patch);
    v.now=v.want;
    v.mix[v.want.mode]=1;
    v.order=v.want.order;
    v.solid=solids;
    v.pair[0]=v.prior[0]=0x23;
    v.pair[1]=v.prior[1]=0x34;
    v.winding=1;
    v.mix_xy=v.now.depth;
    v.direction=1;
    v.cross=1;
    v.wc[0]=1;
}
float vector_scan(void){return v.scan*(2.f*UNIT);}
float vector_order(void) {return v.order;}
/* Use the reduced order of the destination, never the intermediate
   hundredths crossed by a moving Order knob. */
static uint32_t denominator(float goal) {
    static const uint8_t keys[]={1,2,3,4,5,6,10,20,25,50,100};
    for(unsigned i=0;i<sizeof keys/sizeof keys[0];i++) {
        uint32_t q=keys[i], a=(uint32_t)(goal*q+.5f);
        if(fabsf(goal-a/(float)q)<1.e-6f)return q;
    }
    return 0;
}
static void clocks(float goal) {
    const Patch *b=&v.want;
    const float per_hz=4294967296.f/(v.sr*SUB);
    const float carrier=v.now.hz*per_hz;
    /* An even frame increment makes half turns exact, too. Derive the
       other clocks from this integer once, including reverse rotation. */
    v.master_inc=2u*(uint32_t)(carrier*.25f+.5f);
    uint32_t q=denominator(goal);
    uint32_t base=q?2u*(uint32_t)(carrier/(2*q)+.5f):0;
    v.phase_inc=(uint32_t)(carrier+.5f);
    v.edge_inc=(uint32_t)(carrier*v.order+.5f);
    if(q && v.order==goal) {
        v.phase_inc=base*q;
        v.edge_inc=base*(uint32_t)(q*goal+.5f);
    }
    v.frame_inc=(b->mode==RATIO || b->mode==WIRE)?v.master_inc:(q?base:v.phase_inc);
    float target=b->spin+b->turns*vector_frame_hz();
    /* A short slew for hand changes. Stop interpolating at the target,
       then lock with integer arithmetic so a held trace cannot precess. */
    /* When playing a note with the same lock, follow the pitch glide
       exactly. A second lag here would turn the figure on each key. */
    if(!v.started || (v.locked && v.now.turns==b->turns && b->spin==0 &&
       v.now.mode==b->mode && (b->mode==RATIO || v.order==goal)))
        v.speed=target;
    v.now.turns=b->turns;
    v.now.mode=b->mode;
    v.speed=lerp(v.speed,target,v.smooth_p);
    if(fabsf(v.speed-target)<.0001f+.00001f*fabsf(target))v.speed=target;
    float h=2*fabsf(b->turns);
    int exact=(v.speed==target && b->spin==0 && h==(uint32_t)h);
    v.locked=exact && h>0 && (b->mode==RATIO || (q && v.order==goal));
    uint32_t inc=exact?(v.frame_inc/2)*(uint32_t)h:
                       (uint32_t)(fabsf(v.speed)*per_hz+.5f);
    v.spin_inc=v.speed<0?0u-inc:inc;
}
/* Project the small set of vertices at control rate. At audio rate we only
   traverse consecutive points on the closed edge walk. No pen-up gaps. */
static void project_solid(void){
    const Solid *solid=v.solid;
    const float yaw=v.now.scrub*.5f, tilt=(v.now.teeth-.5f)*.5f;
    if(solid==v.last_solid && v.last_yaw==yaw && v.last_tilt==tilt &&
       v.last_roll==v.phase && v.last_depth==v.mix_xy)return;
    v.last_solid=solid;
    v.last_yaw=yaw;v.last_tilt=tilt;v.last_roll=v.phase;v.last_depth=v.mix_xy;
    const float cy=cos_turn(yaw), sy=sin_turn(yaw), ct=cos_turn(tilt), st=sin_turn(tilt);
    const float ca=cos_turn(v.phase), sa=sin_turn(v.phase);
    const float cxw=cos_turn(v.mix_xy*.5f),sxw=sin_turn(v.mix_xy*.5f);
    for(unsigned i=0;i<solid->vertices;i++){
        Vertex point=solid->points[i];
        float x=point.x,y=point.y,z=point.z;
        int hyper=solid==&solids[8];
        if(hyper){
            /* The two cubes start at opposite W. Morph rotates in XW,
               the second angle in ZW. Project from W=1.5. The tesseract
               has radius sqrt(4/3), so the eye never touches a vertex.
               Use sqrt(1.5^2/(4/3)-1) to bound the radius at one. */
            float w=(i&8)?.577350269f:-.577350269f;
            float x1=x*cxw-w*sxw, w1=x*sxw+w*cxw;
            float z1=z*ca-w1*sa,w2=z*sa+w1*ca;
            float k=.829156198f/(1.5f-w2);
            x=x1*k;y*=k;z=z1*k;
        }else z*=v.mix_xy;
        float u=x*cy+z*sy, t=y*ct-(z*cy-x*sy)*st;
        v.projected[i][0]=hyper?u:u*ca-t*sa;
        v.projected[i][1]=hyper?t:u*sa+t*ca;
        v.projected[i][2]=y*st+(z*cy-x*sy)*ct;
    }
}
static void wire_pair(float *x,float *y,float *z){
    const Solid *s=v.solid;
    float position=(v.master*UNIT)*s->edges;
    unsigned edge=(unsigned)position;
    /* Rounding a phase just below one to float can hit the end. */
    if(edge>=s->edges){position=0;edge=0;}
    float fraction=position-edge;
    const float *a=v.projected[s->path[edge]], *b=v.projected[s->path[edge+1]];
    *x=lerp(a[0],b[0],fraction);
    *y=lerp(a[1],b[1],fraction);
    *z=lerp(a[2],b[2],fraction);
}
static void control(void) {
    axes_tick();
    const Patch *b=&v.want;
    Patch *p=&v.now;
    const float dt=v.dt,s=v.smooth;
    p->hz=lerp(p->hz,b->hz,v.smooth_p);
    if(fabsf(p->hz-b->hz)<.02f)p->hz=b->hz;
    p->teeth=lerp(p->teeth,b->teeth,s);
    float depth_target=b->depth;
    if((b->mode==RATIO || b->mode==CONTOUR || b->mode==WIRE) && v.seconds>0){
        if(!b->hold)v.sweep=fract(v.sweep+dt/v.seconds);
        depth_target=traverse(v.sweep);
        v.direction=v.sweep<.5f?1:-1;
    }
    /* Loop the performance trajectory at control rate. Leave note, spin
       and timbre free to play while the captured shape evolves. */
    depth_target=motion_tick(clip(depth_target+b->push,0,1));
    p->depth=lerp(p->depth,depth_target,s);
    if(fabsf(p->depth-depth_target)<.00001f)p->depth=depth_target;
    p->scrub=lerp(p->scrub,b->scrub,s);
    for(int i=0;i<MODE_COUNT;i++) {
        float dest=(b->mode==i);
        v.mix[i]=lerp(v.mix[i],dest,s*.55f);
        if(fabsf(dest-v.mix[i])<.00005f)v.mix[i]=dest;
    }
    if(!b->hold && (b->mode==ORBIT || b->mode==PHASE))
        v.phase_time=fract(v.phase_time+dt*.076f);
    float depth=p->depth;
    v.mix_xy=depth;
    v.phase=lerp(v.phase,v.phase_goal,s);
    if(b->mode==WIRE)v.solid=&solids[(unsigned)b->order-3];
    if(v.mix[WIRE]>0)project_solid();
    if(v.mix[WIRE]==1 && b->mode==WIRE){
        v.order=b->order;
        clocks(v.order);
        v.started=1;
        return;
    }
    v.skew=v.phase+.5f*p->scrub;
    v.azimuth=v.phase_time+.5f*p->scrub;
    v.orbit=v.mix[ORBIT]*depth*.74f;
    v.polar=.25f+v.azimuth;
    v.balance=cos_turn(v.phase_time);
    for(int k=0;k<3;k++){
        float target=(v.winding==k+1);
        v.wc[k]=lerp(v.wc[k],target,s);
        if(fabsf(v.wc[k]-target)<.0001f)v.wc[k]=target;
    }
    v.sharp=3.f*p->teeth;
    /* The hand sets Order. Contour interpolates the radius along one
       common angular path, preserving the edge and carrier clocks. */
    v.roundness=v.mix[CONTOUR]*(1.f-depth);
    float goal=b->order;
    v.order=lerp(v.order,goal,s);
    if(fabsf(v.order-goal)<.0005f)v.order=goal;
    float teeth=p->teeth;
    /* All angles below are in turns. Bound the radius by scaling both axes
       equally, keeping the denominator away from the pole at a quarter turn. */
    v.a=.5f/v.order;
    v.tooth=.88f*teeth*(.25f-v.a);
    v.gain=cos_turn(v.a+v.tooth);
    v.pm=.39f*v.mix[PHASE]*depth;
    v.offset=.25f+.5f*p->scrub*(v.mix[CONTOUR]+v.mix[ORBIT]);
    clocks(goal);
    v.started=1;
}
/* 15-tap symmetric half-band decimator, same coefficients and latency on X,Y.
   Leave headroom for overshoot, with the same attenuation on both axes. */
static float filtered(int ch,int k) {
#define PAIR(i) (v.hist[(k-(i))&15][ch]+v.hist[(k-14+(i))&15][ch])
    return .754f*(.5f*v.hist[(k-7)&15][ch]-.0016822f*PAIR(0)+.012385f*PAIR(2)
                    -.051457f*PAIR(4)+.2907542f*PAIR(6));
#undef PAIR
}
/* Each endpoint describes a complete path on the same time axis.
   Mix corresponding points rather than sweeping either frequency. For
   even X, a quarter-cycle at the common harmonic separates the branches. */
static void figure(int code,float *x,float *y) {
    unsigned a=(unsigned)code>>4,b=code&15;
    float bias=(a&1)?0.f:.25f/a;
    *x=cos_turn((v.master*a)*UNIT);
    *y=sin_turn((v.master*b)*UNIT+bias+v.skew);
}
static void morph_pair(const int code[2],float *x,float *y) {
    float ax,ay,bx,by;
    figure(code[0],&ax,&ay);
    figure(code[1],&bx,&by);
    *x=lerp(ax,bx,v.mix_xy);
    *y=lerp(ay,by,v.mix_xy);
}
static float sharpen(float z) {
    return z*(1+v.sharp)/(1+v.sharp*fabsf(z));
}
static void ratio_pair(float *x,float *y) {
    float a,b;
    morph_pair(v.pair,&a,&b);
    if(v.cross<1){
        float px,py;
        morph_pair(v.prior,&px,&py);
        float t=v.cross*v.cross*(3-2*v.cross);
        a=lerp(px,a,t);b=lerp(py,b,t);
        v.cross+=1.f/(.045f*v.sr*SUB);
    }
    a=sharpen(a);b=sharpen(b);
    *x=.696f*a;
    *y=.696f*b;
}
static void polygon_pair(float *x,float *y) {
    float edge=v.u*UNIT, theta=v.p*UNIT;
    float radius=v.gain/cos_turn(v.a*(2*edge-1)+v.tooth);
    radius=lerp(radius,.66f,v.roundness);
    theta+=v.offset+v.pm*sin_turn(edge+v.azimuth);
    float c=cos_turn(theta),s=sin_turn(theta);
    *x=radius*c;*y=radius*s;
    if(v.orbit>0){
        /* A local orbit is tied to each traversal of an edge. Two opposite
           windings trade amplitude, passing through a radial line halfway. */
        float real=0,imag=0;
        for(int k=0;k<3;k++)if(v.wc[k]>0){
            float t=(k+1)*edge+v.polar;
            real+=v.wc[k]*cos_turn(t);
            imag+=v.wc[k]*sin_turn(t);
        }
        imag*=v.balance;
        *x=lerp(*x,real*c-imag*s,v.orbit);
        *y=lerp(*y,real*s+imag*c,v.orbit);
    }
}
void vector_render(float *out,int frames) {
    for(int i=0;i<frames;i++){
        if(!v.n)control();
        v.n=(v.n+1)%PERIOD;
        for(int j=0;j<SUB;j++){
            float x=0,y=0,z=0;
            if(v.mix[WIRE]<1 && v.mix[RATIO]<1)polygon_pair(&x,&y);
            if(v.mix[RATIO]>0){
                float a,b;ratio_pair(&a,&b);
                x=lerp(x,a,v.mix[RATIO]);
                y=lerp(y,b,v.mix[RATIO]);
            }
            if(v.mix[WIRE]>0){
                float a,b;
                wire_pair(&a,&b,&z);
                if(v.mix[WIRE]==1){x=a;y=b;}
                else{x=lerp(x,a,v.mix[WIRE]);y=lerp(y,b,v.mix[WIRE]);z*=v.mix[WIRE];}
            }
            if(v.rotating){
                float *m=v.basis;
                float rx=m[0]*x+m[1]*y+m[2]*z;
                y=m[3]*y+m[4]*z;
                x=rx;
                for(int k=0;k<5;k++)m[k]+=v.basis_step[k];
            }
            /* Rotate each XY point at the internal sample rate. Holding
               the animation never interrupts this audio oscillator. */
            if(v.angle){
                float t=v.angle*UNIT,c=cos_turn(t),s=sin_turn(t);
                float rx=x*c-y*s;
                y=x*s+y*c;
                x=rx;
            }
            v.angle+=v.spin_inc;
            v.write=(v.write+1)&15;
            v.hist[v.write][0]=x;
            v.hist[v.write][1]=y;
            v.master+=v.master_inc;
            v.p+=v.phase_inc;
            v.u+=v.edge_inc;
        }
        /* Two substeps per output sample, one increment in a counter
           spanning two drawings. This only triggers the scope strips. */
        v.scan+=v.frame_inc;
        out[i*2]=v.size*filtered(0,v.write);
        out[i*2+1]=v.size*filtered(1,v.write);
        v.size+=v.size_step;
    }
}

#ifdef __wasm__
/* The browser passes controls through these plain values, never through UI state. */
static float xy[4096], prior[1024];
static int fade;
float *buffer(void) {return xy;}
void configure(float sr,float n,float tooth,float spin,float depth,float hz,
               float scrub,float squeeze,int mode,int hold,float phase,int loops,int a,int b,float seconds,float turns,
               float rx,float ry,float size) {
    Patch p={n,tooth,spin,depth,hz,scrub,squeeze,mode,hold,turns};
    if(sr>0)vector_init(sr,&p);
    else vector_set(&p);
    vector_program(phase,loops,a,b,seconds);
    if(size>=0)vector_axes(rx,ry,size);
}
void recall_xy(float n,float tooth,float spin,float depth,float hz,
               float scrub,float squeeze,int mode,int hold,float phase,int loops,int a,int b,float seconds,float turns,
               float rx,float ry,float size) {
    Patch p={n,tooth,spin,depth,hz,scrub,squeeze,mode,hold,turns};
    vector_render(prior,512);
    vector_init(v.sr,&p);
    vector_program(phase,loops,a,b,seconds);
    if(size>=0)vector_axes(rx,ry,size);
    fade=512;
}
void process_xy(int n) {
    if(n<1 || n>2048)return;
    vector_render(xy,n);
    for(int i=0;i<n && fade;i++,fade--){
        float amount=fade*(1.f/512);
        int k=2*(512-fade);
        xy[2*i]=lerp(xy[2*i],prior[k],amount);
        xy[2*i+1]=lerp(xy[2*i+1],prior[k+1],amount);
    }
}
#endif
