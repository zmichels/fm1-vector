#ifndef VECTOR_SOLIDS_H
#define VECTOR_SOLIDS_H
#include <stdint.h>

/* Unit circumradius, Y up, Z depth. Each path has edges+1 indices and
   ends on its first point. Pairing adjacent odd-degree vertices lets
   the beam retrace the minimum number of edges without pen lifts. */
typedef struct { float x,y,z; } Vertex;
typedef struct {
    const Vertex *points;
    const uint8_t *path;
    unsigned edges, vertices;
} Solid;

/* Positive signs follow the bits of the vertex index (X,Y,Z,W).
   The cube uses just the first eight points. */
#define V_C .577350269f
#define V_CUBE {-V_C,-V_C,-V_C},{ V_C,-V_C,-V_C},{-V_C, V_C,-V_C},{ V_C, V_C,-V_C}, \
               {-V_C,-V_C, V_C},{ V_C,-V_C, V_C},{-V_C, V_C, V_C},{ V_C, V_C, V_C}
static const Vertex cube_points[]={V_CUBE, V_CUBE};
static const Vertex tetra_points[]={
    {-V_C,-V_C,-V_C},{V_C,V_C,-V_C},{V_C,-V_C,V_C},{-V_C,V_C,V_C}
};
#undef V_CUBE
#undef V_C
static const Vertex prism_points[]={
    {0,.755928946f,-.654653671f},{-.654653671f,-.377964473f,-.654653671f},{.654653671f,-.377964473f,-.654653671f},
    {0,.755928946f, .654653671f},{-.654653671f,-.377964473f, .654653671f},{.654653671f,-.377964473f, .654653671f}
};
static const Vertex pyramid_points[]={
    {-.684653197f,-.25f,-.684653197f},{.684653197f,-.25f,-.684653197f},
    {-.684653197f,-.25f, .684653197f},{.684653197f,-.25f, .684653197f},{0,1,0}
};
static const Vertex octa_points[]={
    {-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}
};
#define V_HEX(z) { .894427191f,0,z},{ .447213595f, .774596669f,z},{-.447213595f, .774596669f,z}, \
                 {-.894427191f,0,z},{-.447213595f,-.774596669f,z},{ .447213595f,-.774596669f,z}
static const Vertex hex_points[]={V_HEX(-.447213595f), V_HEX(.447213595f)};
#undef V_HEX

/* Cyclic permutations of (±a, ±b, 0) with b/a golden or equal. */
#define V_SHELL(a,b) {-a,-b,0},{a,-b,0},{-a,b,0},{a,b,0}, \
                     {-b,0,-a},{-b,0,a},{b,0,-a},{b,0,a}, \
                     {0,-a,-b},{0,a,-b},{0,-a,b},{0,a,b}
static const Vertex icosa_points[]={V_SHELL(.525731112f,.850650808f)};
static const Vertex cubocta_points[]={V_SHELL(.707106781f,.707106781f)};
#undef V_SHELL

static const uint8_t cube_path[]={0,4,6,2,3,7,6,2,0,4,5,1,3,7,5,1,0};
static const uint8_t prism_path[]={0,3,5,2,1,4,3,0,2,5,4,1,0};
static const uint8_t pyramid_path[]={0,4,3,2,0,1,4,2,3,1,0};
static const uint8_t octa_path[]={0,5,3,1,2,4,3,0,2,5,1,4,0};
static const uint8_t tetra_path[]={0,3,2,1,3,0,2,1,0};
static const uint8_t hex_path[]={0,6,11,5,4,10,11,5,0,6,7,1,2,8,9,3,4,10,9,3,2,8,7,1,0};
static const uint8_t icosa_path[]={
    0,4,5,0,10,11,2,3,7,6,8,9,3,11,7,1,0,8,1,10,5,4,9,2,5,11,10,7,6,3,2,4,8,9,6,1,0
};
static const uint8_t cubocta_path[]={0,5,2,4,8,6,3,7,11,2,9,4,0,8,1,10,5,11,3,9,6,1,7,10,0};
static const uint8_t tesseract_path[]={
    0,1,9,8,10,11,15,13,5,4,6,2,10,14,15,7,3,11,9,13,12,8,0,2,3,1,5,7,6,14,12,4,0
};
#define V_SOLID(p,t,n) {p##_points,t##_path,sizeof(t##_path)-1,n}
static const Solid solids[]={
    V_SOLID(cube,cube,8),
    V_SOLID(prism,prism,6),
    V_SOLID(pyramid,pyramid,5),
    V_SOLID(octa,octa,6),
    V_SOLID(tetra,tetra,4),
    V_SOLID(hex,hex,12),
    V_SOLID(icosa,icosa,12),
    V_SOLID(cubocta,cubocta,12),
    V_SOLID(cube,tesseract,16)
};
#undef V_SOLID
#endif
