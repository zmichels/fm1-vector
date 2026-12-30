/* VECTOR, an X/Y oscillator. X and Y share a drawing clock. */
#ifndef VECTOR_H
#define VECTOR_H
#include <stdint.h>
enum { ORBIT, RATIO, CONTOUR, PHASE, WIRE, MODE_COUNT };
typedef struct {
    /* WIRE uses order 3..11 for the solid, teeth for tilt, scrub for yaw. */
    float order, teeth, spin, depth, hz, scrub, push;
    int mode, hold;
    /* Total rotation rate = spin (Hz) + turns * drawings per second.
       Zero spin and integer / half-integer turns give exact locks. */
    float turns;
} Patch;
void vector_init(float sample_rate, const Patch *patch);
void vector_set(const Patch *patch);
/* A and B are harmonic pairs, e.g. 0x23 = 2:3. Manual when seconds=0. */
void vector_program(float phase_turns,int windings,int a,int b,float seconds);
/* Signed turns per second. Z is Patch.spin. Unity size preserves X/Y. */
void vector_axes(float x_hz,float y_hz,float size);
float vector_position(void);
float vector_angle(void);
float vector_frame_hz(void);
float vector_spin_hz(void);
int vector_locked(void);
/* Drawing counter in turns, modulo two to cover half-speed locks. */
float vector_scan(void);
void vector_render(float *interleaved_xy, int frames);
float vector_order(void);
#endif
