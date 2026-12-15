#include "simple_logger.h"

#include "gfc_list.h"

#include "car.h"
#include "gf3d_vgraphics.h"
#include "obb.h"
#include "physics.h"

#define PHYSICS_TS (1.0 / 120.0)

typedef struct {

    GFC_List *physics_list;
    PhysObject *physics_objects;
    Uint32 count;
    Uint64 frequency;
    Uint64 prev_time;
    double accumulator;

} PhysicsManager;

static PhysicsManager phys_man = {0};

void physics_init(Uint32 count) {
    if (!count) {
        slog(
            "how you gonna allocate a physics manager with no physics objects");
    }
    phys_man.physics_objects = gfc_allocate_array(sizeof(PhysObject), count);
    phys_man.count = count;
    if (!phys_man.physics_objects) {
        slog("failed to initialize physics system, couldnt allocate array for "
             "physics objects");
        exit(1);
        return;
    }
    phys_man.physics_list = gfc_list_new();
    phys_man.frequency = SDL_GetPerformanceFrequency();
    slog("frequency: %ld", phys_man.frequency);
    phys_man.prev_time = SDL_GetPerformanceCounter();
    slog("last time: %ld", phys_man.prev_time);
}

void physics_update(double dt, PhysObject *phys_object);

void physics_system_update(void) {
    int i, c = gfc_list_get_count(phys_man.physics_list);
    Uint64 curr_time = SDL_GetPerformanceCounter();
    PhysObject *curr;
    double dt = (double)(curr_time - phys_man.prev_time) / phys_man.frequency;

    phys_man.prev_time = curr_time;
    if (phys_man.accumulator > 0.25) {
        dt = 0.25;
    }
    phys_man.accumulator += dt;

    while (phys_man.accumulator > dt) {
        for (i = 0; i < c; i++) {
            curr = gfc_list_get_nth(phys_man.physics_list, i);
            physics_update(dt, curr);
        }
        phys_man.accumulator -= dt;
    }
}

PhysObject *physics_new(void) { return NULL; }

void physics_system_activate(PhysObject *phys_object) {
    int n = -1;
    n = gfc_list_get_item_index(phys_man.physics_list, phys_object);
    if (n != -1) {
        slog("physics object already active");
    }
    gfc_list_append(phys_man.physics_list, phys_object);
}

void physics_system_deactivate(PhysObject *phys_object) {
    int n = -1;
    n = gfc_list_get_item_index(phys_man.physics_list, phys_object);
    if (n == -1) {
        slog("physics object not active");
    }
    gfc_list_delete_nth(phys_man.physics_list, n);
}

void physics_obj_free(PhysObject *phys_object) {
    int n = -1;
    n = gfc_list_get_item_index(phys_man.physics_list, phys_object);
    if (n != -1) {
        physics_system_deactivate(phys_object);
    }
    phys_object->_inUse = 0;
}

PhysObject *physics_obj_new(void) {
    int i, c;
    c = phys_man.count;
    slog("physics obj count: %d", c);
    for (i = 0; i < c; i++) {
        if (phys_man.physics_objects[i]._inUse) {
            slog("physics object %d", i);
            continue;
        }
        return &phys_man.physics_objects[i];
    }
    slog("no free physics objects left");
    return NULL;
}

void physics_update(double dt, PhysObject *phys_object) {
    mat4 *view = gf3d_vgraphics_get_view_matrix();
    phys_object->velocity.z += GRAV_ACCEL * dt;
    phys_object->position.z += phys_object->velocity.z * dt;
    // handle collisions with new position
    gfc_vector3d_copy(phys_object->owner->position, phys_object->position);
    car_camera_update(phys_object->owner, *view, 0);
}
