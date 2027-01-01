#ifndef CAM_H
#define CAM_H

#include "vec3.h"

#define FOV_SMOOTHING 6
#define MOVEMENT_SMOOTHING 7
#define ROTATION_SMOOTHING 3

#define CAMERA_SNEAK_DISTANCE 0.3
#define CAMERA_STEP_DISTANCE 1
#define CAMERA_SPRINT_DISTANCE 2.5

#define CAMERA_JUMP_SPEED 10
#define CAMERA_GRAVITY_SPEED 22

#define CAMERA_X_ROTATION_INC M_PI / 8
#define CAMERA_Y_ROTATION_INC M_PI / 8

#define CAMERA_X_ROTATION_MAX 3 * M_PI / 8
#define CAMERA_X_ROTATION_MIN -3 * M_PI / 8

struct camera {
	float y_speed;
    vec3 position;
    vec3 rotation;
    bool on_ground;
};

void move_camera( struct camera* camera, char* key );

#endif
