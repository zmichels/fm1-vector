/* SPDX-License-Identifier: MPL-2.0
 * Read-only browser monitor. Compiled only in a temporary copy of app.c.
 * Reuse the device's own labels, note names and drawing frame boundaries.
 */
#ifdef PLAT_WEB
#undef __attribute__
extern float web_xy[VP_TRACE][2];
__attribute__((used,visibility("default"))) int *vector_info(void) {
    static int out[23];
    static char pitch[12], storage[4][18], notes[16][12];
    out[0]=ui.page;out[1]=ui.patch;out[2]=ui.play;out[3]=ui.layout;
    out[4]=ui.p.mode;out[5]=ui.gate;out[6]=ui.p.order300;out[7]=ui.saved;
    out[8]=(int)vp_title();out[9]=(int)vp_action();
    out[10]=(int)vp_note_name(pitch,ui.p.midi);
    for(int i=0;i<4;i++) {
        out[11+i]=(int)vp_knob_name(i);
        out[15+i]=(int)vp_value(i,storage[i]);
    }
    for(int i=0;i<16;i++){
        int note=vp_note(vp_white[i]);
        if(note>=0)vp_note_name(notes[i],note);
        else notes[i][0]=0;
    }
    out[19]=(int)notes;out[20]=(int)web_xy;
    out[21]=vp_view.head;out[22]=vp_view.span;
    return out;
}
#endif
