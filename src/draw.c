#include "simple_json.h"
#include "simple_logger.h"

#include "draw.h"

#include "gfc_matrix.h"
#include "model.h"
#include "obb.h"

static DrawData draw_data = {0};

void draw3d_draw_init(void) {
    draw_data.cube = model_load("models/primitives/cube.model");
    draw_data.sphere = model_load("models/primitives/sphere.model");
    draw_data.cylinder = model_load("models/primitives/cylinder.model");
}

void draw3d_draw_sphere(GFC_Sphere sphere, GFC_Color colorMod) {

    GFC_Matrix4 mat;
    GFC_Vector3D scale = gfc_vector3d(1, 1, 1);
    scale.x = scale.y = scale.z = sphere.r;
    gfc_matrix4_from_vectors(mat, gfc_vector3d(sphere.x, sphere.y, sphere.z),
                             gfc_vector3d(0, 0, 0), scale);
    model_highlight_queue_render(draw_data.sphere, mat, colorMod);
}

void draw3d_draw_box(GFC_Box box, GFC_Color colorMod) {
    GFC_Matrix4 mat;
    GFC_Vector3D scale;
    scale = gfc_vector3d(box.d / 2.0, box.w / 2.0, box.h / 2.0);
    gfc_matrix4_from_vectors(mat, gfc_vector3d(box.x, box.y, box.z),
                             gfc_vector3d(0, 0, 0), scale);
    model_highlight_queue_render(draw_data.cube, mat, colorMod);
}

void draw3d_draw_obb(OBB obb, GFC_Color colorMod) {
    GFC_Matrix4 mat;
    GFC_Vector3D scale;
    scale = gfc_vector3d(obb.half_size.x, obb.half_size.y, obb.half_size.z);
    gfc_matrix4_from_vectors(
        mat, gfc_vector3d(obb.center.x, obb.center.y, obb.center.z),
        obb.rotation, scale);
    model_highlight_queue_render(draw_data.cube, mat, colorMod);
}
