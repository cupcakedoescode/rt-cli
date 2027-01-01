#include <math.h> // fmaxf()
#include <string.h> // strcmp()
#include "camera.h"

void move_camera( struct camera* camera, char* key ) {
    vec3 forward = { 0, 0, 1 };
    forward = vec3_rotate_y( forward, camera->rotation.y );
    vec3 right = vec3_rotate_y( forward, M_PI / 2 );

    if ( !strcmp( key, "\e[A" ) || !strcmp( key, "\e[1;2A" ) ) { // up arrow / shift + up
        camera->rotation.x = fmaxf( CAMERA_X_ROTATION_MIN, camera->rotation.x - CAMERA_X_ROTATION_INC );
    }
    else if ( !strcmp( key, "\e[B" ) || !strcmp( key, "\e[1;2B" ) ) { // down arrow / shift + down
        camera->rotation.x = fminf( camera->rotation.x + CAMERA_X_ROTATION_INC, CAMERA_X_ROTATION_MAX );
    }
    else if ( !strcmp( key, "\e[C" ) || !strcmp( key, "\e[1;2C" ) ) { // right arrow / shift + right
        camera->rotation.y += CAMERA_Y_ROTATION_INC;
    }
    else if ( !strcmp( key, "\e[D" ) || !strcmp( key, "\e[1;2D" ) ) { // left arrow / shift + left
        camera->rotation.y -= CAMERA_Y_ROTATION_INC;
    }
    else if ( !strcmp( key, "\e[B" ) || !strcmp( key, "\e[1;2B" ) ) { // down arrow / shift + down
        camera->rotation.x = fminf( camera->rotation.x + CAMERA_X_ROTATION_INC, CAMERA_X_ROTATION_MAX );
    }
    else if ( !strcmp( key, "w" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( forward, CAMERA_STEP_DISTANCE ) );
    }
    else if ( !strcmp( key, "s" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( forward, CAMERA_STEP_DISTANCE ) );
    }
    else if ( !strcmp( key, "a" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( right, CAMERA_STEP_DISTANCE ) );
    }
    else if ( !strcmp( key, "d" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( right, CAMERA_STEP_DISTANCE ) );
    }
    else if ( !strcmp( key, "W" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( forward, CAMERA_SNEAK_DISTANCE ) );
    }
    else if ( !strcmp( key, "S" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( forward, CAMERA_SNEAK_DISTANCE ) );
    }
    else if ( !strcmp( key, "A" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( right, CAMERA_SNEAK_DISTANCE ) );
    }
    else if ( !strcmp( key, "D" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( right, CAMERA_SNEAK_DISTANCE ) );
    }
    else if ( !strcmp( key, " " ) ) {
    	if ( camera->position.y == 0 )
	        camera->y_speed = CAMERA_JUMP_SPEED;
    }
}

