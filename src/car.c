#include "simple_json.h"
#include "simple_logger.h"

#include "car.h"

#include "entity.h"
#include "gf3d_vgraphics.h"
#include "gfc_matrix.h"
#include "gfc_vector.h"
#include "model.h"

#define PI 3.14159265f
#define TWO_PI 6.2831853f

static void car_torque_graph_from_filename(CarData *carData,
                                           const char *filename);

void car_init(Entity *ent, const char *filename, const char *carName) {

    SJson *json = NULL, *data = NULL, *car = NULL, *obbData = NULL,
          *transmission = NULL;
    const char *str1;

    CarData *carData;

    int i, c;
    slog("car_init");
    if (!ent) {
        slog("no entity to initialize car");
        return;
    }
    if (!filename) {
        slog("no filename for carData");
    }
    if (!carName) {
        slog("no car to get from car data");
    }

    json = sj_load(filename);
    if (!json) {
        slog("failed to load car data");
    }
    data = sj_object_get_value(json, "cars");
    if (!data) {
        slog("no car data");
        sj_free(json);
    }
    c = sj_array_get_count(data);

    for (i = 0; i < c; i++) {
        car = sj_array_get_nth(data, i);
        str1 = sj_object_get_value_as_string(car, "name");

        if (strcmp(str1, carName) == 0) {
            // car found!

            carData = gfc_allocate_array(sizeof(CarData), 1);
            gfc_line_cpy(carData->name, str1);
            str1 = NULL;
            str1 = sj_object_get_value_as_string(car, "power_graph");
            car_torque_graph_from_filename(carData, str1);

            obbData = sj_object_get_value(car, "OBB");

            if (!obbData) {
                slog("no bounds found for car %s", carData->name);
            } else {

                obb_from_json(&carData->bounds, obbData);

                slog("%g %g %g",
                     gfc_vector3d_to_slog(carData->bounds.half_size));
            }

            sj_object_get_value_as_float(car, "final_drive",
                                         &carData->finalDrive);
            sj_object_get_value_as_float(car, "reverse", &carData->reverse);
            sj_object_get_value_as_float(car, "wheel_radius",
                                         &carData->wheelRadius);
            sj_object_get_value_as_float(car, "mass", &carData->mass);
            sj_object_get_value_as_float(car, "max_braking_force",
                                         &carData->maxBrakeMagnitude);
            sj_object_get_value_as_int(car, "redline", &carData->redline);
            sj_object_get_value_as_int(car, "fuel_cutoff",
                                       &carData->fuelCutoffRPM);
            sj_object_get_value_as_float(car, "engine_braking_coefficient",
                                         &carData->engineBrakingC);
            sj_object_get_value_as_float(car, "shift_time",
                                         &carData->shiftTime);
            sj_object_get_value_as_float(car, "wheel_base",
                                         &carData->wheelBase);
            sj_object_get_value_as_float(car, "bumper_to_wheel",
                                         &carData->bumperToWheel);
            sj_object_get_value_as_float(car, "max_steering_angle",
                                         &carData->maxSteeringAngle);

            carData->maxSteeringAngle = carData->maxSteeringAngle * (PI / 180);

            transmission = sj_object_get_value(car, "gear_ratios");

            carData->numGears = sj_array_get_count(transmission);
            for (i = 0; (i < carData->numGears) && (i < MAX_GEAR_RATIOS); i++) {
                SJson *gear = sj_array_get_nth(transmission, i);
                sj_get_float_value(gear, &carData->ratios[i][0]);
            }
            ent->data = carData;

            sj_free(json);
            return;
        }
    }
    slog("car '%s' not found", carName);
    sj_free(json);
    return;
}

Torque car_torque_lookup(CarData *carData, RPM rpm) {
    TorqueGraph torqueGraph = carData->torqueGraph;
    int i;
    int c = torqueGraph.count;
    float t;
    GraphPoint high = {0}, low = {0};
    RPM currHigh = 0;

    if (torqueGraph.data == NULL) {

        return -0;
    }
    i = 0;
    if (rpm == 0) {
        return torqueGraph.data[0].torque;
    }
    if (rpm >= carData->fuelCutoffRPM) {
        return 0;
    }
    while ((currHigh < rpm) && i < c) {
        currHigh = torqueGraph.data[i].rpm;
        high = torqueGraph.data[i];
        if (i > 0) {
            low = torqueGraph.data[i - 1];
        }
        i++;
    }
    t = (float)((rpm - low.rpm) / (float)(high.rpm - low.rpm));
    return (1 - t) * low.torque + t * high.torque;
}

void car_slog_torque_graph(const char *name, TorqueGraph graph);

void car_torque_graph_from_filename(CarData *data, const char *filename) {

    TorqueGraph torqueGraph = {0};
    SJson *json, *graph, *gpoint;
    int i, c;
    GraphPoint point;
    json = sj_load(filename);
    if (!json) {
        return;
    }

    graph = sj_object_get_value(json, "graph");
    if (!graph) {
        sj_free(json);
    }

    c = sj_array_get_count(graph);

    torqueGraph.data = gfc_allocate_array(sizeof(GraphPoint), c);
    torqueGraph.count = c;

    for (i = 0; i < c; i++) {
        gpoint = sj_array_get_nth(graph, i);
        sj_object_get_value_as_int(gpoint, "rpm", &point.rpm);
        sj_object_get_value_as_float(gpoint, "torque", &point.torque);
        torqueGraph.data[i] = point;
        point.rpm = 0;
        point.torque = 0;
    }
    sj_free(json);

    data->torqueGraph = torqueGraph;

    // car_slog_torque_graph("yonda classy", data->torqueGraph);
}

void car_slog_torque_graph(const char *name, TorqueGraph graph) {
    int i, c;
    c = graph.count;
    slog("torque graph: \"%s\"", name);
    for (i = 0; i < c; i++) {
        slog("torque: %g rpm: %d", graph.data[i].torque, graph.data[i].rpm);
    }
}

void car_camera_update(Entity *carEnt, GFC_Matrix4 view, int dir) {

    GFC_Vector3D forward = {0};
    GFC_Vector3D cameraPos = {0};

    forward.x = carEnt->mat[0][1];
    forward.y = carEnt->mat[1][1];
    forward.z = carEnt->mat[2][1];

    if (dir) {
        if (dir == 1) {
            gfc_vector3d_rotate_about_z(&forward, 4.71239);
        }
        if (dir == 2) {
            gfc_vector3d_rotate_about_z(&forward, 1.5081);
        }
    }

    gfc_vector3d_normalize(&forward);
    gfc_vector3d_negate(forward, forward); // backwards now lol
    gfc_vector3d_set_magnitude(&forward, 20);
    gfc_vector3d_add(cameraPos, carEnt->position, forward);
    gfc_vector3d_add(cameraPos, cameraPos, gfc_vector3d(0, 0, 3));
    gfc_matrix4_view(view, cameraPos, carEnt->position, gfc_vector3d(0, 0, 1));
}

void car_physics_update(Entity *carEnt, PhysObject *carPhys, float dt) {

    CarData *carData = car_data(carEnt);
    vec3 direction = gfc_vector3d(0, 1, 0);
    vec3 reverseDirection;
    vec3 drivingForce;
    vec3 rollingFrictionForce;
    vec3 brakingForce;
    vec3 engineBraking;
    vec3 totalForce;
    float rotation;
    float angularYawVelocity;
    float steeringAngle;
    float rollingFrictionMagnitude;
    float brakingForceMagnitude;
    float drivingMagnitude;
    vec3 displacement;
    vec3 changeInVelocity;
    mat4 *view;

    rotation = carPhys->orientation.z;

    angularYawVelocity =
        (gfc_vector3d_magnitude(carPhys->velocity) / carData->wheelBase) *
        tanf(carData->maxSteeringAngle * carData->steering);

    slog("angular velo %g, wheelbase %g", angularYawVelocity,
         carData->wheelBase);

    rotation = rotation + angularYawVelocity * dt;

    carPhys->orientation.z = rotation;

    gfc_vector3d_rotate_about_z(&direction, rotation);

    slog("%g %g %g", gfc_vector3d_to_slog(direction));
    totalForce = gfc_vector3d(0, 0, 0);

    gfc_vector3d_negate(reverseDirection, direction);

    carData->rpm = ((60 * gfc_vector3d_magnitude(carPhys->velocity)) /
                    (TWO_PI * carData->wheelRadius)) *
                   carData->ratios[carData->gear][0] * carData->finalDrive;

    if (carData->shiftTimer <= 0.005) {
        if (carData->rpm >= carData->redline * 0.90) {
            if (carData->gear < carData->numGears - 1) {
                carData->gear++;
                carData->shiftTimer = carData->shiftTime;
                carData->rpm =
                    ((60 * gfc_vector3d_magnitude(carPhys->velocity)) /
                     (TWO_PI * carData->wheelRadius)) *
                    carData->ratios[carData->gear][0] * carData->finalDrive;
            }
        } else if (carData->rpm < carData->redline * 0.35) {
            if (carData->gear >= 1) {
                carData->gear--;
                carData->shiftTimer = carData->shiftTime;
                carData->rpm =
                    ((60 * gfc_vector3d_magnitude(carPhys->velocity)) /
                     (TWO_PI * carData->wheelRadius)) *
                    carData->ratios[carData->gear][0] * carData->finalDrive;
            }
        }
    } else if (carData->shiftTimer > 0) {
        carData->shiftTimer -= dt;
        if (carData->shiftTimer < 0) {
            carData->shiftTimer = 0;
        }
    }

    Torque engineTorque = car_torque_lookup(carData, carData->rpm);
    slog("torque %g N*m", engineTorque);
    Torque outputTorque = engineTorque * carData->ratios[carData->gear][0] *
                          carData->finalDrive * carData->throttle;

    carPhys->acceleration = gfc_vector3d(0, 0, 0);

    drivingMagnitude = outputTorque / carData->wheelRadius;
    gfc_vector3d_scale(drivingForce, direction, drivingMagnitude);

    if (gfc_vector3d_magnitude(carPhys->velocity) >= 0.05) {
        // rolling resistance
        rollingFrictionMagnitude = 0.022 * carData->mass * 9.8;
        gfc_vector3d_scale(rollingFrictionForce, reverseDirection,
                           rollingFrictionMagnitude);
        // brake force
        brakingForceMagnitude = carData->brake * carData->maxBrakeMagnitude;
        gfc_vector3d_scale(brakingForce, reverseDirection,

                           brakingForceMagnitude);

        // brake at the same time
        gfc_vector3d_add(totalForce, totalForce, brakingForce);
        // rolling resistance, kinda realistic
        gfc_vector3d_add(totalForce, totalForce, rollingFrictionForce);
    }

    if (!carData->throttle) {
        // engine braking
        gfc_vector3d_scale(engineBraking, reverseDirection,
                           carData->engineBrakingC *
                               gfc_vector3d_magnitude(carPhys->velocity));
    }

    gfc_vector3d_add(totalForce, totalForce, drivingForce);

    gfc_vector3d_scale(totalForce, totalForce, carPhys->invmass);

    gfc_vector3d_add(carPhys->acceleration, carPhys->acceleration, totalForce);
    gfc_vector3d_scale(changeInVelocity, carPhys->acceleration, dt);
    gfc_vector3d_add(carPhys->velocity, carPhys->velocity, changeInVelocity);

    gfc_vector3d_scale(displacement, carPhys->velocity, dt);
    gfc_vector3d_add(carPhys->position, carPhys->position, displacement);

    if (carData->isPlayer) {
        view = gf3d_vgraphics_get_view_matrix();
        car_camera_update(carEnt, *view, carData->lookControl);
    }
}

/*eof@eol*/
