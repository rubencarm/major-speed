#ifndef __CAR_H_
#define __CAR_H_

#include "entity.h"
#include "gfc_primitives.h"
#include "gfc_types.h"
#include "obb.h"
#include "physics.h"

typedef float Torque;
typedef int RPM;

typedef struct {
    Torque torque;
    RPM rpm;
} GraphPoint;

typedef struct {
    GraphPoint *data;
    Uint32 count;
} TorqueGraph;

#define MAX_GEAR_RATIOS 8 // because more than 8 gears is stupid

typedef struct carData { // we need so much stuff
    GFC_TextLine name;

    float frontSuspensionStiffness;
    float frontSuspensionLength;
    float rearSuspensionStiffness;
    float rearSuspensionLength;

    float finalDrive;
    float reverse;
    float ratios[MAX_GEAR_RATIOS][5];

    float maxBrakeMagnitude;

    TorqueGraph torqueGraph;
    float engineBrakingC;

    GFC_Vector3D cameraOffset;

    RPM rpm;
    RPM fuelCutoffRPM;
    RPM redline;
    int gear;
    int numGears;

    float maxSteeringAngle;
    float wheelSpeed;
    float wheelRadius;

    float throttle; // from 0 to 1
    float brake;    // from 0 to 1
    float steering; // from -1 (left) to 1 (right)
    float mass;
    int lookControl; // 0 is straight, 1 for left, 2 for right...i think 3 for
                     // behind?

    OBB bounds;

    Bool grounded;
    Bool isPlayer;

} CarData;

#define car_data(ent) ((CarData *)((ent)->data))

void car_init(Entity *, const char *, const char *);

Torque car_torque_lookup(CarData *carData, RPM rpm);
void car_camera_update(Entity *carEnt, GFC_Matrix4 view, int dir);
void car_physics_update(Entity *carEnt, PhysObject *carPhys, float dt);

#endif
