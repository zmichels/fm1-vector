#ifndef VECTOR_BANK_H
#define VECTOR_BANK_H
#include <stdint.h>

/* Read-only device data. Hundredths and thirds both fit exactly in 1/300.
   Pitch, monitor gain and running motion are independent of the drawings. */
typedef struct {
    char name[12];
    uint16_t order300;
    int16_t phase;             /* degrees */
    uint8_t mode, teeth, depth, a, b, loops, snap;
    int8_t half_turns;
} Drawing;
unsigned shape_count(void);
const Drawing *shape_at(unsigned i);
#endif
