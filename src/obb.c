#include "obb.h"

/* this file seems so bare, theres no manager???? */

OBB obb(vec3 center, float l, float w, float h, vec3 rotation) {
    OBB obb = {0};
    obb.center = center;
    obb.half_size.x = l / 2.0f;
    obb.half_size.y = w / 2.0f;
    obb.half_size.z = h / 2.0f;
    obb.rotation = rotation;
    return obb;
}

OBB obb_from_gfc_box(GFC_Box box) {
    OBB obb = {0};
    obb.center = gfc_vector3d(box.x, box.y, box.z);
    obb.half_size.x = box.d / 2.0f;
    obb.half_size.y = box.w / 2.0f;
    obb.half_size.z = box.h / 2.0f;
    return obb;
}
