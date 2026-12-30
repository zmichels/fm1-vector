/* One mono Morph gesture. Call from the renderer's control thread. */
#ifndef VECTOR_MOTION_H
#define VECTOR_MOTION_H

enum { MOTION_EMPTY, MOTION_RECORDING, MOTION_PLAYING, MOTION_PAUSED };

void motion_init(float sample_rate);
void motion_clear(void);
void motion_record(void); /* Start a fresh loop or finish recording. */
void motion_toggle(void); /* Finish recording, pause or resume. */
/* Call once every 16 stereo samples. Empty, recording and paused use the
   manual value. Copy the last live Morph to manual on pause for takeover. */
float motion_tick(float manual_depth);
int motion_state(void);
float motion_progress(void); /* Recording capacity used or playback phase. */
float motion_seconds(void);  /* Length recorded, including during capture. */

#endif
