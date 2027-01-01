#ifndef RAY_H
#define RAY_H

typedef struct {
    int color;
    float brightness;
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
