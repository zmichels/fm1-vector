/* 240 x 240, live X/Y preview from the same samples as the stereo outputs.
 * No fonts or trigonometry in the audio interrupt. */
#define VP_INK RGB(6,16,20)
#define VP_WELL RGB(15,35,41)
#define VP_GRID RGB(27,56,62)
#define VP_DIM RGB(164,195,193)
#define VP_MINT RGB(133,255,198)
#define VP_LIT RGB(210,255,234)
#define VP_SKY RGB(110,200,255)
#define VP_SUN RGB(255,206,113)
#define VP_REC RGB(255,125,100)
static const char *const vp_pages[]={"HOME","EDIT","GLO","XYZ"};
static const char *const vp_scale_names[]={"Minor","Dorian","Major","Min P","Maj P","Whole"};
static const char *const vp_solid_names[]={"Cube","Prism","Pyramid","Octa","Tetra","Hex Pr","Icosa","Cubocta","Hyper"};
static const char *vp_title(void){
    const Drawing *d=shape_at(ui.patch);
    return d?d->name:"Snapshot";
}
static char *vp_num(char *s,int v){
    char d[12];int n=0;
    char *p=s;if(v<0){*p++='-';v=-v;}
    do{d[n++]=(char)('0'+v%10);v/=10;}while(v);
    while(n)*p++=d[--n];
    *p=0;return s;
}
static char *vp_fixed(char *s,int v){
    char *p=s;
    if(v<0){*p++='-';v=-v;}
    vp_num(p,v/1000);
    if(v%1000){
        while(*p)p++;
        *p++='.';
        for(int d=100;d>0;d/=10){
            *p++=(char)('0'+v/d%10);
            if(!(v%d))break;
        }
        *p=0;
    }
    return s;
}
static char *vp_note_name(char *s,int n){
    static const char *const names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    const char *k=names[n%12];char *p=s;
    while(*k)*p++=*k++;
    vp_num(p,n/12-1);return s;
}
static char *vp_suffix(char *s,char c){
    char *p=s;while(*p)p++;*p++=c;*p=0;return s;
}
static const char *vp_knob_name(int k){
    VScene *p=&ui.p;
    if(ui.page==VP_XYZ){
        static const char *const labels[]={"X Hz","Y Hz","Z Hz","SIZE"};
        return labels[k];
    }
    if(ui.page==VP_GLO){
        if(!k)return ui.layout==VP_NOTES?"NOTE":"ROOT";
        if(k==3)return ui.layout==VP_NOTES?"PRESS":"SCALE";
        return k==1?"FINE":"SWEEP";
    }
    if(k==3)return "MORPH";
    if(k==2)return ui.page==VP_EDIT?"SPIN":"DRIFT";
    if(ui.page==VP_EDIT){
        if(p->mode==WIRE)return k?(p->order300==3300?"Z-W":"ROLL"):"SOLID";
        if(p->mode==RATIO)return k?"PAIR B":"PAIR A";
        return k?(p->mode==ORBIT?"LOOPS":"PHASE"):"GRID";
    }
    if(p->mode==WIRE)return k?"TILT":"YAW";
    return k?"TEETH":p->mode==RATIO?"PHASE":"ORDER";
}
static const char *vp_value(int k,char *s){
    VScene *p=&ui.p;
    if(ui.page==VP_XYZ)return k==3?vp_suffix(vp_num(s,p->size),'%'):vp_fixed(s,*vp_axis(k));
    if(ui.page==VP_GLO){
        if(k==0)return vp_note_name(s,ui.layout==VP_NOTES?p->midi:p->root);
        if(k==1)return vp_num(s,p->cents);
        if(k==2)return vp_suffix(vp_num(s,p->sec),'s');
        return ui.layout==VP_NOTES?vp_suffix(vp_num(s,p->touch),'%'):vp_scale_names[p->scale];
    }
    if(k==3)return vp_suffix(vp_num(s,(vp_depth()+50)/100),'%');
    if(k==2)return vp_fixed(s,ui.page==VP_EDIT?p->turns:p->drift);
    if(ui.page==VP_EDIT){
        if(p->mode==WIRE)return k?vp_num(s,p->roll):vp_solid_names[p->order300/300-3];
        if(p->mode==RATIO){
            int v=k?p->b:p->a;
            s[0]=(char)('0'+(v>>4));s[1]=':';s[2]=(char)('0'+(v&15));s[3]=0;return s;
        }
        static const char *const grids[]={"0.01","1/2","1/3","1"};
        if(!k)return grids[p->snap];
        return vp_num(s,p->mode==ORBIT?p->loops:p->phase);
    }
    if(p->mode==WIRE)return vp_num(s,k?p->tilt:p->phase);
    if(k)return vp_suffix(vp_num(s,p->teeth),'%');
    if(p->mode==RATIO)return vp_num(s,p->phase);
    if(p->order300%3){
        vp_suffix(vp_num(s,p->order300/100),'/');
        return vp_suffix(s,'3');
    }
    return vp_fixed(s,p->order300/3*10);
}
static const char *vp_action(void){
    if(ui.live.loop==MOTION_RECORDING)return "REC";
    if(ui.live.loop==MOTION_PLAYING)return "LOOP";
    if(ui.run)return "AUTO";
    if(!vp_sweepable()&&!ui.hold)return "MOVE";
    if(ui.live.loop==MOTION_PAUSED)return "PAUSE";
    return "HAND";
}
static void vp_center(int x,int y,const felucca_font_t *f,const char *s,uint16_t c){
    cv_text(x-text_w(f,s)/2,y,f,s,c);
}
static void vp_preview(void){
    for(int i=-3;i<=3;i++){
        int len=i?2:5;
        cv_rect(120+i*20,92-len,1,len*2+1,VP_GRID);
        cv_rect(120-len,92+i*20,len*2+1,1,VP_GRID);
    }
    /* Keep the signal on a square grid, with positive Y pointing up.
       A full frame is usually only a few hundred successive samples. */
    int span=ui.live.span;
    unsigned begin=ui.live.head-span;
    int lastx=0,lasty=0,stride=1+span/1024;
    for(int i=0;i<span;i+=stride){
        unsigned j=(begin+i)&(VP_TRACE-1);
        int x=120+vp_trace[j][0],y=clamp(92-vp_trace[j][1],25,159);
        if(i){
            cv_line(lastx,lasty+1,x,y+1,RGB(29,117,88));
            cv_line(lastx,lasty,x,y,VP_MINT);
        }
        lastx=x;lasty=y;
    }
    if(span)cv_rect(lastx-1,lasty-1,3,3,VP_LIT);
}
static void vp_panel(void){
    char s[18];
    cv_begin(240,240,VP_INK);
    cv_rect(0,0,240,24,VP_WELL);
    int slot=ui.patch+1;
    s[0]=(char)('0'+slot/10);s[1]=(char)('0'+slot%10);s[2]=0;
    vp_center(16,4,&FONT_B,s,VP_MINT);
    const char *name=vp_title();
    int big=text_w(&FONT_M,name)<=116;
    cv_text(33,big?0:4,big?&FONT_M:&FONT_B,name,C_WHITE);
    vp_center(171,4,&FONT_B,vp_note_name(s,ui.p.midi),VP_SUN);
    cv_rect(192,3,44,18,ui.play?VP_MINT:VP_DIM);
    vp_center(214,4,&FONT_B,!ui.play?"MUTE":ui.gate?"GATE":"PLAY",VP_INK);
    vp_preview();
    cv_text(5,28,&FONT_XS,vp_modes[ui.p.mode],VP_DIM);
    /* A note badge, never lit by clock, allows a silent cable check. */
    if(ui.last_input&&(int32_t)(ui.midi_until-plat_ms())>0){
        cv_rect(3,42,43,15,VP_WELL);
        cv_text(5,43,&FONT_XS,ui.last_input&VP_TRS?"TRS":"USB",VP_MINT);
        vp_center(36,43,&FONT_XS,vp_num(s,1+((ui.last_input>>7)&15)),VP_SUN);
    }
    /* Independent lane lights stay legible when all four streams arrive
     * together. Leave the port and channel badge dedicated to notes. */
    uint32_t now=plat_ms();
    unsigned lanes=0;
    for(int k=0;k<4;k++){
        if(ui.cc_until[k]&&(int32_t)(ui.cc_until[k]-now)>0)lanes|=1u<<k;
        else ui.cc_until[k]=0;
    }
    if(lanes){
        cv_rect(3,59,43,15,VP_WELL);
        cv_text(5,60,&FONT_XS,"CC",VP_SKY);
        for(int k=0;k<4;k++)cv_rect(23+k*5,63,3,7,lanes>>k&1?VP_MINT:VP_GRID);
    }
    vp_center(215,28,&FONT_XS,vp_action(),ui.live.loop==MOTION_RECORDING?VP_REC:VP_SKY);
    cv_text(5,131,&FONT_XS,ui.live.locked?"LOCK":"SPIN",VP_DIM);
    cv_text(5,144,&FONT_B,vp_suffix(vp_fixed(s,ui.p.turns),'x'),VP_SUN);
    vp_center(215,131,&FONT_XS,vp_layouts[ui.layout],VP_DIM);
    if(ui.layout!=VP_NOTES)vp_center(215,144,&FONT_B,vp_note_name(s,ui.p.root),VP_SKY);
    else vp_center(215,144,&FONT_B,vp_num(s,ui.p.oct),VP_SKY);
    cv_rect(4,163,52,17,VP_MINT);
    vp_center(30,163,&FONT_B,vp_pages[ui.page],VP_INK);
    const char *info=ui.message;
    if(!info){
        if(ui.buttons>>B_SEL&1)info=ui.page==VP_XYZ?"FINE  /  CC 16-19":"FINE CONTROL";
        else if(ui.live.loop==MOTION_RECORDING)info="REC  /  MORPH";
        else if(!ui.play)info="PLAY TO HEAR";
        else if(ui.gate&&!ui.total)info="WAITING FOR NOTE";
        else if(ui.live.loop==MOTION_PLAYING)info="SEQ TO PAUSE";
        else if(ui.live.loop==MOTION_PAUSED)info="SEQ TO RESUME";
        else if(ui.page==VP_XYZ)info="HOME  /  MORPH";
        else if(ui.page==VP_HOME)info="HOME  /  XYZ";
        else if(ui.layout==VP_SPLIT)info="MORPH  /  PITCH";
        else if(ui.layout==VP_NOTES)info="CHROMATIC KEYS";
        else info=ui.p.returning?"MORPH SPRING":"MORPH LATCH";
    }
    vp_center(148,163,text_w(&FONT_B,info)>174?&FONT_XS:&FONT_B,info,VP_DIM);
    if(ui.live.loop)cv_rect(9,160,ui.live.progress,2,ui.live.loop==MOTION_RECORDING?VP_REC:VP_SKY);
    static const uint16_t accents[]={VP_MINT,VP_SKY,VP_SUN,VP_MINT};
    for(int k=0;k<4;k++){
        int x=30+k*60;
        cv_rect(x-28,185,56,51,VP_WELL);
        vp_center(x,188,&FONT_XS,vp_knob_name(k),accents[k]);
        const char *val=vp_value(k,s);
        big=text_w(&FONT_M,val)<=52;
        const felucca_font_t *font=big?&FONT_M:text_w(&FONT_B,val)<=54?&FONT_B:&FONT_XS;
        vp_center(x,big?203:207,font,val,C_WHITE);
        if(ui.page==VP_XYZ){
            cv_rect(x-28,233,56,3,VP_GRID);
            if(k==3){
                cv_rect(x-28,233,ui.p.size*56/120,3,VP_MINT);
                cv_rect(x-28+100*56/120,232,1,4,VP_LIT);
            }else{
                int bar=vp_rate_index(*vp_axis(k));
                if(bar>0)cv_rect(x+1,233,bar,3,accents[k]);
                if(bar<0)cv_rect(x+bar,233,-bar,3,accents[k]);
                cv_rect(x,232,1,4,VP_LIT);
            }
        }else if(k==3&&ui.page!=VP_GLO){
            cv_rect(x-28,233,56,3,VP_GRID);
            cv_rect(x-28,233,clamp(vp_depth()*56/10000,0,56),3,VP_MINT);
        }
    }
    static const uint8_t pages[]={B_HOME,B_EDIT,B_GLO,B_HOME};
    uint32_t btn=ui.buttons|(1u<<pages[ui.page]),dim=0,lit=ui.held;
    if(ui.play)btn|=LED_PLAY_GREEN;
    if(ui.p.returning)btn|=1u<<B_ENV;
    if(ui.run||(!vp_sweepable()&&!ui.hold))btn|=1u<<B_LFO;
    if(ui.live.loop==MOTION_RECORDING)btn|=1u<<B_REC;
    if(ui.live.loop==MOTION_PLAYING)btn|=1u<<B_SEQ;
    if(ui.layout!=VP_SPLIT)btn|=1u<<B_ARP;
    if(ui.layout!=VP_NOTES){
        for(int i=0;i<11;i++)if(ui.p.turns==vp_locks[i+2]&&!ui.p.drift)dim|=1u<<vp_black[i];
        int n=ui.layout==VP_SPLIT?7:15;
        dim|=1u<<vp_white[clamp((vp_depth()*n+5000)/10000,0,n)];
    }
    for(int k=0;k<NKEYS;k++)if(vp_note(k)==ui.p.midi)lit|=1u<<k;
    plat_lights(btn,lit,0,dim,2);
    cv_blit(0,0);
}
static void vp_append(char *s,const char *v){
    int n=0;while(s[n])n++;
    if(n&&n<189)s[n++]=' ';
    while(*v&&n<189)s[n++]=*v++;
    s[n]=0;
}
static void vp_readout(void){
    char msg[192]={0},s[18];
    vp_append(msg,vp_pages[ui.page]);vp_append(msg,vp_title());
    vp_append(msg,ui.play?"PLAY":"STOP");vp_append(msg,vp_modes[ui.p.mode]);
    vp_append(msg,vp_note_name(s,ui.p.midi));vp_append(msg,vp_layouts[ui.layout]);
    vp_append(msg,vp_action());
    for(int k=0;k<4;k++){vp_append(msg,vp_knob_name(k));vp_append(msg,vp_value(k,s));}
    vp_append(msg,"CPU");vp_append(msg,vp_num(s,clamp((int)plat_cpu_pct(),0,999)));
    vp_append(msg,"XRUN");vp_append(msg,vp_num(s,clamp((int)plat_xruns(),0,9999999)));
    vp_append(msg,"SPIN");vp_append(msg,vp_fixed(s,ui.p.turns));
    vp_append(msg,"TRS");vp_append(msg,vp_num(s,ui.trs));
    vp_append(msg,"USB");vp_append(msg,vp_num(s,ui.usb));
    if(ui.gate)vp_append(msg,ui.total?"GATE ON":"GATE OFF");
    if(ui.message)vp_append(msg,ui.message);
    ann_say(msg,0,ANN_NOW);
}
