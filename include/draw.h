#ifndef DRAW_H_
#define DRAW_H_

#include "gfc_primitives.h"

#include "gf3d_mesh.h"
#include "model.h"
#include "obb.h"

typedef struct {
    Model *cube;
    Model *sphere;
    Model *cylinder;
} DrawData;

void draw3d_draw_init(void);
void draw3d_draw_sphere(GFC_Sphere sphere, GFC_Color colorMod);
void draw3d_draw_box(GFC_Box box, GFC_Color colorMod);
void draw3d_draw_obb(OBB obb, GFC_Color colorMod);

#endif // DRAW_H_
