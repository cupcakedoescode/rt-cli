#ifndef SPHERE_H
#define SPHERE_H

#include "vec3.h"
#include "ray.h"

typedef struct {
    vec3 center;
    double radius;
    color color;
} sphere;

bool ray_intersects ( ray* ray, const sphere object );

bool trace_ray( ray* ray, sphere* spheres, int num_spheres );

#endif
