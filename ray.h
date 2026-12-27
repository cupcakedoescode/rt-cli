#ifndef RAY_H
#define RAY_H

typedef struct {
    vec3 point, normal;
    double distance;
} hit;

typedef struct {
    vec3 orig, dir;
    hit hit;
} ray;

#endif
