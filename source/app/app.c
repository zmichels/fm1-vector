/* VECTOR dev 4. FM-1 panel, touch, MIDI and monitor. Included in the fm1-base
 * unity translation unit. No patch storage writes. SAVE lives in RAM. */
#include "beam.h"

enum { VP_HOME,VP_EDIT,VP_GLO,VP_XYZ };
enum { VP_SPLIT,VP_NOTES,VP_MORPH };
static const uint8_t vp_white[]=PLAT_WHITE_KEYS,vp_black[]=PLAT_BLACK_KEYS;
static const uint8_t vp_pairs[]={0x11,0x12,0x13,0x21,0x23,0x25,0x31,0x32,0x34,0x35,0x43,0x45,0x47,0x53,0x54,0x56,0x57,0x58};
static const int16_t vp_locks[]={-6000,-5000,-4000,-3000,-2000,-1000,-500,0,500,1000,2000,3000,4000,5000,6000};
static const uint8_t vp_scales[][8]={
    {0,2,3,5,7,8,10,12},{0,2,3,5,7,9,10,12},{0,2,4,5,7,9,11,12},
    {0,3,5,7,10,12,15,17},{0,2,4,7,9,12,14,16},{0,2,4,6,8,10,12,14}
};
static const char *const vp_layouts[]={"SPLIT","NOTES","MORPH"};
static const char *const vp_modes[]={"ORBIT","RATIO","CONTOUR","PHASE","WIRE"};
/* Key tokens are panel indices or an external source, channel and raw
 * note number. Preserve the identity even when notes share an octave. */
enum { VP_MIDI=0x1000, VP_TRS=0x800, VP_MAX_EXTERNAL=64 };
enum { VP_CC_X=16, VP_CC_Y, VP_CC_Z, VP_CC_SIZE };
static struct {
    VScene p,snapshot;
    VView live;
    int play,run,hold,pressure,patch,saved,page,layout,fine_used;
    int spring,nnotes,total,gate;
    uint16_t stack[NKEYS+VP_MAX_EXTERNAL],last_pitch,last_input;
    uint32_t midi_until,cc_until[4];
    int trs,usb;
    uint32_t held,buttons,suppress,refresh,until;
    const char *message;
    unsigned cmd;
} ui;
static void vp_hint(const char *s){ui.message=s;ui.until=plat_ms()+1250;}
static int vp_wrap(int v,int n){return (v%n+n)%n;}
static int vp_sweepable(void){return ui.p.mode==RATIO||ui.p.mode==CONTOUR||ui.p.mode==WIRE;}
static int vp_main_page(void){return ui.p.mode==WIRE?VP_XYZ:VP_HOME;}
static int vp_depth(void){
    return ui.run||ui.live.loop==MOTION_PLAYING||ui.pressure?ui.live.depth:ui.p.depth;
}
static void vp_manual(void){
    if(ui.run||ui.live.loop==MOTION_PLAYING){
        ui.p.depth=ui.live.depth;ui.run=0;
        if(ui.live.loop==MOTION_PLAYING){
            ui.cmd|=VP_PAUSE;
            ui.live.loop=MOTION_PAUSED;
        }
    }
}
static void vp_release(void){
    if(ui.spring>=0)ui.p.depth=ui.spring;
    ui.spring=-1;ui.total=ui.nnotes=ui.pressure=0;
    ui.last_pitch=ui.last_input=0;
    ui.suppress|=ui.held;
}
static void vp_load(int slot){
    vp_release();
    VScene *p=&ui.p;
    ui.patch=vp_wrap(slot,(int)shape_count()+ui.saved);
    const Drawing *d=shape_at(ui.patch);
    if(!d)*p=ui.snapshot;
    else {
        p->mode=d->mode;p->order300=d->order300;p->teeth=d->teeth;
        p->tilt=(d->teeth*9+2)/5-90;
        p->depth=100*d->depth;p->turns=d->half_turns*500;
        p->phase=d->phase;p->a=d->a;p->b=d->b;
        p->loops=d->loops;p->snap=d->snap;p->drift=p->roll=0;
        p->rx=p->ry=0;p->size=100;
    }
    ui.page=vp_main_page();ui.run=0;ui.hold=!vp_sweepable();
    ui.live=(VView){.depth=p->depth};
    ui.cmd=VP_RECALL;ui.message=0;
}
static int vp_degree(void){
    for(int i=0;i<8;i++)if(ui.p.root+vp_scales[ui.p.scale][i]==ui.p.midi)return i;
    return 0;
}
static int vp_top(void){return clamp(84-vp_scales[ui.p.scale][7],24,72);}
static void vp_tune(int n){
    VScene *p=&ui.p;
    p->midi=clamp(n,24,84);
    if(p->midi<53+12*p->oct||p->midi>79+12*p->oct)
        p->oct=clamp((p->midi-53-(p->midi<53?11:0))/12,-2,0);
}
static void vp_octave(int d){
    VScene *p=&ui.p;
    if(ui.layout==VP_NOTES){
        if(p->oct+d>0||p->oct+d< -2||p->midi+d*12<24||p->midi+d*12>84){
            vp_hint("END OF KEY RANGE");return;
        }
        p->oct+=d;p->midi+=d*12;
    }else{
        int k=vp_degree(),root=p->root+12*d;
        if(root<24||root>vp_top()){vp_hint("END OF SCALE RANGE");return;}
        p->root=root;vp_tune(root+vp_scales[p->scale][k]);
    }
}
static void vp_lock(int delta){
    int dir=delta>0?1:-1,i=dir>0?0:14;
    /* Seek the first strictly higher or lower detent from arbitrary spin. */
    if(dir>0){while(i<14&&vp_locks[i]<=ui.p.turns)i++;}
    else {while(i>0&&vp_locks[i]>=ui.p.turns)i--;}
    ui.p.turns=vp_locks[clamp(i+delta-dir,0,14)];
    ui.p.drift=0;
}
static void vp_grid(int delta){
    static const int width[]={3,150,100,300};
    int w=width[ui.p.snap];
    ui.p.order300=w*clamp((ui.p.order300+w/2)/w+delta,(630+w-1)/w,3600/w);
}
static int vp_pair(int code,int delta){
    int i=0,n=(int)sizeof vp_pairs;
    while(i<n-1&&vp_pairs[i]!=code)i++;
    return vp_pairs[clamp(i+delta,0,n-1)];
}
static void vp_mode(int n){
    VScene *p=&ui.p;
    if(ui.run)vp_manual();
    p->mode=vp_wrap(p->mode+n,MODE_COUNT);
    if(p->mode==WIRE){
        p->order300=900;p->phase=32;p->teeth=65;p->tilt=27;p->depth=10000;p->roll=0;
    }
    ui.hold=!vp_sweepable();ui.run=0;
    vp_hint(vp_modes[p->mode]);
}
/* Use many slow detents near zero. A fine adjustment may be between two
 * detents, so seek the first value strictly in the requested direction. */
static const int16_t vp_rates[]={
    0,2,4,7,10,15,20,30,40,50,65,80,100,125,150,200,250,300,400,500,
    650,800,1000,1250,1500,1750,2000
};
enum { VP_LAST_RATE=sizeof vp_rates/sizeof *vp_rates-1 };
static int vp_rate_at(int i){return i<0?-vp_rates[-i]:vp_rates[i];}
static int vp_rate_index(int value){
    int i=0;
    if(value>0){while(i<VP_LAST_RATE&&vp_rate_at(i)<value)i++;}
    if(value<0){while(i> -VP_LAST_RATE&&vp_rate_at(i)>value)i--;}
    return i;
}
static int vp_rate_turn(int value,int n,int fine){
    if(fine)return clamp(value+n,-2000,2000);
    int i=vp_rate_index(value),v=vp_rate_at(i);
    if(n>0&&v>value)n--;
    if(n<0&&v<value)n++;
    return vp_rate_at(clamp(i+n,-VP_LAST_RATE,VP_LAST_RATE));
}
static int *vp_axis(int k){return k==0?&ui.p.rx:k==1?&ui.p.ry:&ui.p.drift;}

/* Absolute 7-bit controls address the scene even while a different panel
 * page is open. Stay precise near rest and reach both +/-2 Hz endpoints.
 * Interpolate in mHz at eight-code intervals (seven from 120 to 127). */
static int vp_cc_rate(int value){
    static const int16_t mhz[]={0,10,50,100,250,500,1000,1500,2000};
    int d=value<64?64-value:value-64;
    int i=d==64?7:d/8;
    int width=value>=120?7:8;
    int rate=mhz[i]+((mhz[i+1]-mhz[i])*(d-i*8)+width/2)/width;
    return value<64?-rate:rate;
}
static void vp_xyz_cc(int cc,int value){
    int k=cc-VP_CC_X;
    if(cc==VP_CC_SIZE)ui.p.size=clamp(value,0,120);
    else *vp_axis(k)=vp_cc_rate(value);
    ui.cc_until[k]=plat_ms()+650;
}
static void vp_turn(int knob,int n,int fine){
    VScene *p=&ui.p;
    if(ui.page==VP_XYZ){
        if(knob==3)p->size=clamp(p->size+n*(fine?1:2),0,120);
        else{
            int *rate=vp_axis(knob);
            *rate=vp_rate_turn(*rate,n,fine);
        }
        return;
    }
    if(ui.page==VP_GLO){
        int degree=vp_degree();
        if(knob==1)p->cents=clamp(p->cents+n,-50,50);
        else if(knob==2)p->sec=clamp(p->sec+n,1,120);
        else if(ui.layout==VP_NOTES){
            if(knob==0)vp_tune(p->midi+n);
            else p->touch=clamp(p->touch+n*(fine?1:2),0,100);
        }else{
            if(knob==3)p->scale=clamp(p->scale+n,0,5);
            p->root=clamp(p->root+(!knob?n:0),24,vp_top());
            vp_tune(p->root+vp_scales[p->scale][degree]);
        }
        return;
    }
    if(knob==3){
        vp_manual();ui.spring=-1;
        p->depth=clamp(p->depth+n*(fine?25:200),0,10000);return;
    }
    if(knob==2){
        if(ui.page==VP_EDIT){p->turns=clamp(p->turns+n*(fine?5:50),-6000,6000);p->drift=0;}
        else p->drift=clamp(p->drift+n*(fine?5:50),-2000,2000);
        return;
    }
    if(p->mode==WIRE){
        if(ui.page==VP_EDIT){
            if(!knob)p->order300=clamp(p->order300+300*n,900,3300);
            else p->roll=clamp(p->roll+n*(fine?1:3),-180,180);
        }else if(!knob)p->phase=clamp(p->phase+n*(fine?1:3),-180,180);
        else {p->tilt=clamp(p->tilt+n*(fine?1:3),-90,90);p->teeth=((p->tilt+90)*5+4)/9;}
    }else if(ui.page==VP_EDIT){
        if(p->mode==RATIO){
            if(!knob)p->a=vp_pair(p->a,n);else p->b=vp_pair(p->b,n);
        }else if(!knob){p->snap=clamp(p->snap+n,0,3);vp_grid(0);}
        else if(p->mode==ORBIT)p->loops=clamp(p->loops+n,1,3);
        else p->phase=clamp(p->phase+n*(fine?1:5),-180,180);
    }else if(knob)p->teeth=clamp(p->teeth+n*(fine?1:2),0,100);
    else if(p->mode==RATIO)p->phase=clamp(p->phase+n*(fine?1:5),-180,180);
    else vp_grid(n);
}
static int vp_note(int k){
    if(ui.layout==VP_NOTES)return 53+k+12*ui.p.oct;
    if(ui.layout==VP_SPLIT)for(int i=8;i<16;i++)if(k==vp_white[i])
        return ui.p.root+vp_scales[ui.p.scale][i-8];
    return -1;
}
static int vp_output(void){return ui.play&&(!ui.gate||ui.total);}
static void vp_top_pitch(void){
    if(!ui.total)return;  /* Leave the final drawing tuned on release. */
    int token=ui.stack[ui.total-1];
    ui.last_pitch=token;
    if(token<VP_MIDI){ui.p.midi=vp_note(token);return;}
    int n=token&127;
    while(n<24)n+=12;
    while(n>84)n-=12;
    ui.p.midi=n;
}
static void vp_remove(int at){
    if(ui.stack[at]<VP_MIDI)ui.nnotes--;
    ui.total--;
    for(int j=at;j<ui.total;j++)ui.stack[j]=ui.stack[j+1];
}
static void vp_key_event(int token,int down){
    for(int i=0;i<ui.total;i++)if(ui.stack[i]==token){
        vp_remove(i);
        if(!down&&i==ui.total)vp_top_pitch();
        break;
    }
    if(!down)return;
    if(token<VP_MIDI)ui.nnotes++;
    else if(ui.total-ui.nnotes==VP_MAX_EXTERNAL){
        /* A flood or a lost note-off must never evict a physical key. */
        int i=0;
        while(ui.stack[i]<VP_MIDI)i++;
        vp_remove(i);
    }
    ui.stack[ui.total++]=(uint16_t)token;
    vp_top_pitch();
}
static void vp_midi_in(void){
    uint32_t packet;int port;
    /* One bounded foreground consumer. Drain clocks and unsupported packets
     * too, without echoing them, starting playback or resetting the beam. */
    for(int i=0;i<64&&plat_midi_in(&packet,&port);i++){
        if(port!=PORT_TRS&&port!=PORT_USB)continue;
        int status=packet>>8&255,type=status>>4;
        int a=packet>>16&255,b=packet>>24;
        if((int)(packet&15)!=type||a>=128||b>=128)continue;
        int source=VP_MIDI|(port==PORT_TRS?VP_TRS:0)|((status&15)<<7);
        if(type==9||type==8){
            int down=type==9&&b;
            if(down){
                int *count=port==PORT_TRS?&ui.trs:&ui.usb;
                if(*count<9999999)(*count)++;
                ui.last_input=source;
                ui.midi_until=plat_ms()+1400;
            }
            vp_key_event(source|a,down);
        }else if(type==11&&a>=VP_CC_X&&a<=VP_CC_SIZE){
            vp_xyz_cc(a,b);
        }else if(type==11&&(a==120||a==123)){
            int current=(ui.last_pitch&~127)==source;
            for(int j=ui.total-1;j>=0;j--)
                if((ui.stack[j]&~127)==source)vp_remove(j);
            if(current){
                vp_top_pitch();
                if(a==120&&!ui.total)ui.play=0;
            }
        }
    }
}
static void vp_keys(uint32_t mask,uint32_t down,uint32_t up){
    mask&=~ui.suppress;down&=mask;
    int pressure=0;
    for(int k=0;k<NKEYS;k++)if(up>>k&1)vp_key_event(k,0);
    for(int k=0;k<NKEYS;k++)if((down>>k&1)&&vp_note(k)>=0)vp_key_event(k,1);
    if(ui.layout==VP_NOTES){
        for(int k=0;k<20;k++)if(mask>>k&1)pressure=clamp(touch_pressure(k),pressure,127);
        if(pressure&&ui.p.touch&&pressure!=ui.pressure)vp_manual();
        ui.pressure=pressure;return;
    }
    int width=ui.layout==VP_SPLIT?8:16,sum=0,active=0,white_changed=0;
    for(int i=0;i<width;i++){
        int k=vp_white[i];
        if(down>>k&1){
            vp_manual();
            if(ui.p.returning&&ui.spring<0)ui.spring=ui.p.depth;
        }
        if((down|up)>>k&1)white_changed=1;
        if(mask>>k&1){active++;sum+=i;}
    }
    if(white_changed){
        if(active){
            int den=active*(width-1);
            ui.p.depth=(10000*sum+den/2)/den;
        }else if(ui.spring>=0){ui.p.depth=ui.spring;ui.spring=-1;}
    }
    for(int i=0;i<11;i++)if(down>>vp_black[i]&1){
        ui.p.drift=0;ui.p.turns=vp_locks[i+2];
    }
}
static void vp_send(void){
    uint32_t f=plat_lock();
    vp_input.p=ui.p;
    vp_input.play=vp_output();vp_input.run=ui.run;vp_input.hold=ui.hold;
    vp_input.pressure=ui.pressure;
    if(ui.cmd&(VP_RECALL|VP_PANIC))vp_input.cmd=ui.cmd;
    else vp_input.cmd|=ui.cmd;
    plat_unlock(f);ui.cmd=0;
}
void app_init(void){
    memset(&ui,0,sizeof ui);ui.spring=-1;
    ui.p=(VScene){.root=45,.midi=50,.oct=-1,.sec=16};
    vp_load(7);
    /* The performance opening is the moving 4D study. Ordinary recall of
       08 still returns the stationary factory drawing for composition. */
    ui.p.tilt=-25;ui.p.teeth=36;ui.p.drift=50;ui.run=1;
    ui.cmd=0;vp_input.cmd=0;vp_send();beam_init();
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){beam_render(lr,n,master_q12);}
void app_panic(void){
    ui.play=0;vp_release();ui.cmd=VP_PANIC;vp_send();
}
void app_say(const char *a,const char *b){
    static char s[32];
    int i=0;
    while(a&&*a&&i<22)s[i++]=*a++;
    if(b&&*b)s[i++]=' ';
    while(b&&*b&&i<24)s[i++]=*b++;
    s[i]=0;vp_hint(s);
    if(ann_on())ann_say(s,0,ANN_NOW);
}
void app_input_only(void){
    vp_midi_in();
    touch_poll();
    uint32_t buttons=plat_buttons(),mask=touch_keys();
    uint32_t press=buttons&~ui.buttons,release=ui.buttons&~buttons;
    uint32_t down=mask&~ui.held,up=ui.held&~mask&~ui.suppress;
    ui.suppress&=mask;
    ui.held=mask;ui.buttons=buttons;
    uint32_t f=plat_lock();ui.live=vp_view;plat_unlock(f);
    int m[NE],fine=(buttons>>B_SEL)&1;
    if(press>>B_SEL&1)ui.fine_used=0;
    for(int i=0;i<NE;i++){
        m[i]=clamp(plat_enc(i),-200,200);
        if(m[i]&&fine)ui.fine_used=1;
    }
    if(press>>B_PLAY&1){
        if(buttons>>B_GLO&1){
            ui.gate^=1;
            vp_hint(ui.gate?"NOTES  /  GATE":"NOTES  /  LATCH");
        }else{
            ui.play^=1;ui.message=0;
            if(!ui.play)vp_release();
        }
    }
    if(press>>B_HOME&1){
        ui.page=ui.page==VP_XYZ?VP_HOME:ui.page==VP_HOME?VP_XYZ:vp_main_page();
        ui.message=0;
    }
    if(press>>B_EDIT&1){ui.page=ui.page==VP_EDIT?vp_main_page():VP_EDIT;ui.message=0;}
    if(press>>B_GLO&1){ui.page=ui.page==VP_GLO?vp_main_page():VP_GLO;ui.message=0;}
    if(press>>B_ARP&1){
        vp_release();ui.layout=(ui.layout+1)%3;vp_hint(vp_layouts[ui.layout]);
    }
    if(press>>B_ENV&1){
        ui.p.returning^=1;ui.spring=-1;vp_hint(ui.p.returning?"MORPH SPRING":"MORPH LATCH");
    }
    if(press>>B_FX&1){
        ui.p.drift=-ui.p.drift;ui.p.turns=-ui.p.turns;
        if(ui.page==VP_XYZ){ui.p.rx=-ui.p.rx;ui.p.ry=-ui.p.ry;}
    }
    if((release>>B_SEL&1)&&!ui.fine_used){
        ui.p.drift=0;ui.p.turns=((ui.p.turns+6250)/500-12)*500;
        if(ui.page==VP_XYZ){ui.p.rx=ui.p.ry=0;vp_hint("XYZ STOPPED");}
        else vp_hint("SPIN SNAPPED");
    }
    if(press>>B_OCTUP&1)vp_octave(1);
    if(press>>B_OCTDN&1)vp_octave(-1);
    if(m[EN_PRESET])vp_load(ui.patch+m[EN_PRESET]);
    if(m[EN_SELECT])vp_mode(m[EN_SELECT]);
    if(m[EN_ALGO])vp_lock(m[EN_ALGO]);
    for(int i=0;i<4;i++)if(m[EN_K1+i])vp_turn(i,m[EN_K1+i],fine);
    if(press>>B_LFO&1){
        if(!vp_sweepable())ui.hold^=1;
        else if(ui.live.loop==MOTION_RECORDING)vp_hint("FINISH REC FIRST");
        else if(ui.run)vp_manual();
        else {vp_manual();ui.run=1;}
    }
    if(press>>B_REC&1){
        if(ui.live.loop!=MOTION_RECORDING)vp_manual();
        ui.cmd|=VP_RECORD;
    }else if(press>>B_SEQ&1){
        if(!ui.live.loop)vp_hint("REC A MORPH FIRST");
        else if(ui.live.loop==MOTION_PLAYING)vp_manual();
        else {if(ui.run)vp_manual();ui.cmd|=VP_TOGGLE;}
    }
    vp_keys(mask,down,up);
    if(press>>B_SAVE&1){
        ui.snapshot=ui.p;ui.snapshot.depth=vp_depth();ui.saved=1;
        vp_hint("49 SAVED IN RAM");
    }
    vp_send();
}
#include "panel.c"
void app_ui_init(void){touch_on(1);vp_panel();}
void app_frame(void){
    app_input_only();
    uint32_t now=plat_ms();
    if(ui.message&&(int32_t)(now-ui.until)>=0)ui.message=0;
    if(!ui.refresh||now-ui.refresh>=34){vp_panel();ui.refresh=now;}
    if(ann_on()&&ann_where())vp_readout();
    ann_tick(now);
}
#ifdef PLAT_HOST
int app_expect(const char *name,int *got){
#define VX(k,v) if(!strcmp(name,k)){*got=(int)(v);return 1;}
    VX("play",ui.play) VX("slot",ui.patch+1) VX("saved",ui.saved)
    VX("page",ui.page) VX("layout",ui.layout) VX("auto",ui.run) VX("hold",ui.hold)
    VX("pressure",ui.pressure) VX("held",ui.held) VX("notes",ui.nnotes)
    VX("trs",ui.trs) VX("usb",ui.usb) VX("external",ui.total-ui.nnotes)
    VX("gate",ui.gate) VX("output",vp_output())
    VX("midi",ui.p.midi) VX("root",ui.p.root) VX("scale",ui.p.scale) VX("oct",ui.p.oct)
    VX("cents",ui.p.cents) VX("seconds",ui.p.sec) VX("mode",ui.p.mode)
    VX("phase",ui.p.phase) VX("tilt",ui.p.tilt) VX("roll",ui.p.roll)
    VX("order",ui.p.order300) VX("teeth",ui.p.teeth) VX("turns",ui.p.turns)
    VX("drift",ui.p.drift) VX("depth",ui.p.depth) VX("touch",ui.p.touch)
    VX("rx",ui.p.rx) VX("ry",ui.p.ry) VX("size",ui.p.size)
    VX("a",ui.p.a) VX("b",ui.p.b) VX("loops",ui.p.loops) VX("snap",ui.p.snap)
    VX("locked",ui.live.locked) VX("motion",ui.live.loop) VX("time10",ui.live.seconds10)
#undef VX
    return 0;
}
#endif
