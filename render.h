#ifndef RENDER_H
#define RENDER_H

#include "vec3.h"     // vec3
#include "ray.h"      // color
#include "sphere.h"   // sphere
#include "commands.h" // struct options
#include "terminal.h" // CHAR_RATIO

void render( int width, int height, color frame_buffer[ height ][ width ], float fov, vec3 cam_position, vec3 cam_rotation, vec3 light, struct options options, int num_spheres, sphere* spheres );

#endif
