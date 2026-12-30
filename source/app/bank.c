#include "bank.h"
#include "vector.h"
#include <stddef.h>

/* The standalone panel reads these offsets directly from WebAssembly. */
_Static_assert(sizeof(Drawing)==24 && offsetof(Drawing,order300)==12 &&
               offsetof(Drawing,phase)==14 && offsetof(Drawing,mode)==16 &&
               offsetof(Drawing,half_turns)==23, "Drawing layout changed");

#define POLY(name,model,order,teeth,morph,phase,loops,grid,spin) \
    {name,(uint16_t)(300*(order)+.5),phase,model,teeth,morph,0x35,0x57,loops,grid,(int8_t)(2*(spin))}
#define PAIR(name,a,b,morph,spin) \
    {name,900,0,RATIO,0,morph,a,b,1,1,(int8_t)(2*(spin))}

/* Solid index = order - 3. Here phase means yaw and teeth stores tilt. */
#define FRAME(name,index,yaw,tilt,morph) POLY(name,WIRE,(index)+3,tilt,morph,yaw,1,3,0)

static const Drawing bank[]={
    /* Original six, with motion parked. */
    POLY("Star",    ORBIT,   2.5,  0,  0,  0,1,1,0),
    POLY("Iris",    PHASE,   7./3, 3, 43,  0,1,2,0),
    POLY("Rings",   ORBIT,   5,   16, 56,  0,1,1,0),
    PAIR("Duet",    0x35,0x57,0,2),
    POLY("Relay",   CONTOUR, 3.5, 37,100,  0,1,1,0),
    POLY("Bloom",   PHASE,   2.2,  1, 29,  0,1,0,1),

    FRAME("Cube",      0, 32,65,100),
    FRAME("Hypercube", 8, 24,61,  0),

    /* Plane figures. */
    POLY("Circle",  CONTOUR, 6,    0,  0,  0,1,3,0),
    POLY("Triangle",CONTOUR, 3,    0,100,  0,1,3,0),
    POLY("Box",     CONTOUR, 4,    0,100, 45,1,3,0),
    POLY("Pentagon",CONTOUR, 5,    0,100,  0,1,3,0),
    POLY("Hexagon", CONTOUR, 6,    0,100, 30,1,3,0),
    POLY("Octagon", CONTOUR, 8,    0,100,  0,1,3,0),
    POLY("Octagram",CONTOUR, 8./3, 0,100,  0,1,2,0),
    POLY("Decagram",CONTOUR,10./3, 0,100,  0,1,2,0),

    /* More 3D objects and an alternate 4D projection. */
    FRAME("Prism",     1, 28,61,100),
    FRAME("Pyramid",   2, 34,66,100),
    FRAME("Tetra",     4, 12,60,100),
    FRAME("Octa",      3, 29,64,100),
    FRAME("Hex prism", 5, 29,66,100),
    FRAME("Icosa",     6, 19,64,100),
    FRAME("Cubocta",   7, 28,62,100),
    FRAME("Portal",    8, 42,53, 25),

    POLY("Turbine", CONTOUR,12,   73,100,  0,1,3,0),
    PAIR("Infinity", 0x12,0x13, 0,0),
    PAIR("Fish",     0x11,0x12,50,0),
    PAIR("Butterfly",0x21,0x25,50,0),
    PAIR("Hourglass",0x12,0x32,50,0),
    PAIR("Sprig",    0x13,0x32,50,0),
    PAIR("Comet",    0x11,0x32,50,0),
    PAIR("Loom",     0x25,0x34, 0,0),

    /* Edge orbits and phase folds. */
    POLY("Pinwheel",ORBIT,   2.5,  0, 20,  0,1,1,0),
    POLY("Trinity", ORBIT,   3,    0, 65,  0,1,1,0),
    POLY("Clover",  ORBIT,   4,    0, 20,-90,1,1,0),
    POLY("Lotus",   ORBIT,   5,    0, 35,-90,1,1,0),
    POLY("Coil",    ORBIT,   3,    0, 25,  0,3,1,0),
    POLY("Spiro",   ORBIT,   7,    0, 75,  0,2,1,0),
    POLY("Aperture",PHASE,   2.5,  0,100,  0,1,1,0),
    POLY("Reactor", PHASE,   3,    0, 40,180,1,1,0),
    POLY("Sunburst",PHASE,   2.2,  0, 40,180,1,0,0),
    POLY("Vortex",  PHASE,   2.5,  0, 55, 90,1,1,0),

    /* Spin is part of the geometry. Half locks close in two frames. */
    PAIR("Kite",     0x31,0x21,0,.5),
    PAIR("Trellis",  0x57,0x35,0,.5),
    PAIR("Chime",    0x32,0x34,0,1),
    PAIR("Owl",      0x23,0x25,0,4),
    PAIR("Eclipse",  0x31,0x13,0,4),
    PAIR("Lantern",  0x57,0x54,0,4),
};
unsigned shape_count(void){return sizeof bank / sizeof bank[0];}
const Drawing *shape_at(unsigned i){return i < shape_count() ? bank+i : NULL;}
