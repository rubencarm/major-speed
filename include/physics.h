#ifndef PHYSICS_H_
#define PHYSICS_H_

#include <SDL.h>

#include "gfc_matrix.h"
#include "gfc_primitives.h"
#include "gfc_types.h"
#include "gfc_vector.h"
#include "obb.h"

#include "entity.h"

#define GRAV_ACCEL (-9.8) // meters per second

typedef GFC_Vector3D vec3;
typedef GFC_Vector2D vec2;

typedef GFC_Matrix4 mat4;
typedef GFC_Matrix3 mat3;
typedef GFC_Matrix2 mat2;

typedef struct {

    vec3 position;
    vec3 velocity;
    vec3 acceleration;
    vec3 force;
    vec3 orientation;
    float mass;
    float invmass;
    Bool grounded;
    Bool _inUse;
    Entity *owner;
    OBB bounds;

} PhysObject;

/*@brief initialize physics system*/
void physics_init(Uint32 count);
/*@brief update each physics object that needs to be updated*/
void physics_system_update(void);
/*@brief update the object on the rendering and entity side*/
void physics_system_entity_update(void);
void physics_system_activate(PhysObject *phys_object);
void physics_system_deactivate(PhysObject *phys_object);
PhysObject *physics_obj_new(void);
#endif // PHYSICS_H_
