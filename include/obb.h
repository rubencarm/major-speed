#ifndef OBB_H_
#define OBB_H_

#include "gfc_matrix.h"
#include "gfc_primitives.h"
#include "gfc_vector.h"

typedef GFC_Vector3D vec3;
typedef GFC_Matrix3 mat3;

typedef struct {
    vec3 center;
    vec3 half_size;
    vec3 rotation;
} OBB;

/**
 * @brief create and return an OBB
 */
OBB obb(vec3 center, float l, float w, float h, vec3 rotation);
/**
 * @brief create an OBB from a GFC_Box
 */
OBB obb_from_gfc_box(GFC_Box box);

#endif // OBB_H_
