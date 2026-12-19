#include <SDL.h>

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_actions.h"
#include "gfc_audio.h"
#include "gfc_config_def.h"
#include "gfc_input.h"
#include "gfc_matrix.h"
#include "gfc_string.h"
#include "gfc_vector.h"

#include "gf2d_actor.h"
#include "gf2d_font.h"
#include "gf2d_mouse.h"
#include "gf2d_sprite.h"

#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
#include "gf3d_vgraphics.h"

#include "car.h"
#include "draw.h"
#include "entity.h"
#include "level.h"
#include "model.h"
#include "physics.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 0;
static float fps = 0;
static char fps_str[32];
static char rpm_str[32];

void parse_arguments(int argc, char *argv[]);
void game_frame_delay(void);

void exitGame(void) { _done = 1; }

int main(int argc, char *argv[]) {
    // local variables
    Model *car = NULL;
    Model *track = NULL;
    GFC_Sphere sphere;

    sphere.x = 1;
    sphere.y = 1;
    sphere.z = 1;
    sphere.r = 1;

    // Sprite *bg;
    GFC_Matrix4 mat1 = {0};
    GFC_Matrix4 *view = gf3d_vgraphics_get_view_matrix();
    GFC_Vector3D pos = {0};
    Entity *carEnt = NULL;
    // initializtion
    parse_arguments(argc, argv);
    init_logger("gf3d.log", 0);
    slog("gf3d begin");
    // gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    gfc_action_init(1024);
    // gf3d init
    gf3d_vgraphics_init("config/setup.cfg");
    gf2d_font_init("config/font.cfg");
    gf2d_actor_init(1000);
    entity_init(1);

    // game init
    srand(SDL_GetTicks());
    slog_sync();
    // bg = gf2d_sprite_load_image("images/bg_flat.png");
    gf2d_mouse_load("actors/mouse.actor");

    track = model_load("models/track/track.model");
    car = model_load("models/yonda_classy/yonda_classy.model");

    carEnt = entity_new();
    slog("carent %p\n", carEnt);

    draw3d_draw_init();

    /* car data, should move to car.c, integrate with phyiscs*/
    carEnt->model = car;
    carEnt->colorMod = GFC_COLOR_WHITE;
    carEnt->position = gfc_vector3d(0, 0, 0.8);
    carEnt->scale = gfc_vector3d(1, 1, 1);
    carEnt->rotation = gfc_vector3d(0, 0, 0);
    // carEnt->think = car_physics_think;
    // carEnt->update = car_physics_update;
    int fc = 0;
    carEnt->type = CarEntity;
    car_init(carEnt, "cars/cars.def", "Yonda Classy");
    ((CarData *)carEnt->data)->cameraOffset = gfc_vector3d(-4, 0, 1);
    pos = gfc_vector3d(0, 10, 0);
    gfc_matrix4_from_vectors(mat1, gfc_vector3d(0, 0, 0), gfc_vector3d(0, 0, 0),
                             gfc_vector3d(1, 1, 1));
    GFC_Box aabb;
    OBB obb;
    aabb = gfc_box(0, 0, 0, 10000, 1, 10000);
    obb = obb_from_gfc_box(aabb);

    CarData *cd = carEnt->data;
    cd->isPlayer = true;
    /* end of car */

    /* physics system */

    gfc_sound_init_config("configs/audio.cfg");
    physics_init(5);
    PhysObject *carPhys = physics_obj_new();
    carPhys->owner = carEnt;
    physics_system_activate(carPhys);
    carPhys->bounds = car_data(carEnt)->bounds;
    carPhys->invmass = 1.0f / (cd->mass);

    carPhys->position = gfc_vector3d(0, 0, 10);
    level_load("levels/flattrack.level");

    /* end of physics */

    slog_sync();
    while (!_done) {
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();
        // camera updaes

        gf3d_vgraphics_render_start();
        {

            entity_system_update();
            entity_system_think();
            physics_system_update();
            gf2d_font_draw_line_tag(fps_str, FT_H1, GFC_COLOR_WHITE,
                                    gfc_vector2d(10, 10));

            if (cd->rpm < cd->redline - 200) {
                gf2d_font_draw_line_tag(rpm_str, FT_H1, GFC_COLOR_WHITE,
                                        gfc_vector2d(10, 50));
            } else {
                gf2d_font_draw_line_tag(rpm_str, FT_H1, GFC_COLOR_RED,
                                        gfc_vector2d(10, 50));
            }
            snprintf(rpm_str, 32, "RPM: %.4d", cd->rpm);
            gf2d_mouse_draw();
            draw3d_draw_obb(obb, GFC_COLOR_RED);
            draw3d_draw_obb(carPhys->bounds, GFC_COLOR_RED);
            model_queue_render(track, mat1, GFC_COLOR_WHITE);
            entity_draw_think();
            gfc_input_controller_slog(0);
        }
        gf3d_vgraphics_render_end();

        /* handle controls, should move to function, perhaps per controller */
        if (gfc_input_command_down("exit"))
            _done = 1; // exit condition
        if (gfc_input_command_down("panup")) {
            gfc_vector3d_add(pos, pos, gfc_vector3d(0, 0.1, 0.1));
            gfc_matrix4_view(*view, pos, gfc_vector3d(0, 0, -1),
                             gfc_vector3d(0, 0, 1));
        }

        if (gfc_input_command_down("panleft")) {
            cd->lookControl = 1;
        }
        if (gfc_input_command_down("panright")) {
            cd->lookControl = 2;
        }

        if (gfc_input_command_down("panleft") &&
            gfc_input_command_down("panright")) {

            cd->lookControl = 0;
        }

        if (gfc_input_command_down("throttle")) {
            cd->throttle = 1;
        }
        if (gfc_input_command_released("throttle")) {
            cd->throttle = 0;
        }

        if (gfc_input_command_down("brake")) {
            cd->brake = 1;
        }
        if (gfc_input_command_released("brake")) {
            cd->brake = 0;
        }

        if (gfc_input_command_down("steer_left")) {
            cd->steering = 1;
        }
        if (gfc_input_command_released("steer_left")) {
            cd->steering = 0;
        }

        if (gfc_input_command_down("steer_right")) {
            cd->steering = -1;
        }
        if (gfc_input_command_released("steer_right")) {
            cd->steering = 0;
        }
        if (gfc_input_command_down("steer_right") &&
            gfc_input_command_down("steer_left")) {
            cd->steering = 0;
        }
        if (gfc_input_command_released("panleft")) {
            cd->lookControl = 0;
        }
        if (gfc_input_command_released("panright")) {
            cd->lookControl = 0;
        }

        if (gfc_input_command_pressed("shift_up")) {
        }
        if (gfc_input_command_pressed("shift_down")) {
        }
        if (fc >= 50) {
            snprintf(fps_str, 32, "FPS: %.3g", fps);
            fc = 0;
        }
        fc++;
        game_frame_delay();
    }
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());
    // cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    return 0;
}

void parse_arguments(int argc, char *argv[]) {
    int a;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--debug") == 0) {
            __DEBUG = 1;
        }
    }
}

void game_frame_delay(void) {
    Uint32 diff;
    static Uint64 now;
    static Uint64 then;
    Uint64 freq = SDL_GetPerformanceFrequency();

    then = now;
    slog_sync(); // make sure logs get written when we have time to write it
    now = SDL_GetPerformanceCounter();
    diff = (now - then);
    if (diff < frame_delay) {
    }
    fps = (double)freq / diff;
    //     slog("fps: %f",fps);
}
/*eol@eof*/
