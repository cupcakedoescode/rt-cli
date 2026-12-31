#ifndef RAY_H
#define RAY_H

typedef struct {
    int r, g, b;
} color;

typedef struct {
    vec3 point, normal;
    color color;
    double distance;
} hit;

typedef struct {
    vec3 orig, dir;
    hit hit;
} ray;

#endif
