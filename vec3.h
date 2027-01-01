#ifndef VEC3_H
#define VEC3_H

typedef struct {
    double x, y, z;
} vec3;

vec3 vec3_add ( const vec3 a, const vec3 b );

vec3 vec3_sub ( const vec3 a, const vec3 b );

vec3 vec3_mult ( const vec3 a, const double b );

vec3 vec3_div ( const vec3 a, const double b );

double vec3_sqsize (const vec3 a); // squared size

double vec3_size (const vec3 a);

double vec3_dot ( const vec3 a, const vec3 b );

vec3 vec3_normalize ( const vec3 a );

vec3 vec3_rotate_x(vec3 point, double ang);

vec3 vec3_rotate_y(vec3 point, double ang);

vec3 vec3_rotate_z(vec3 point, double ang);

vec3 vec3_lerp( vec3 current, vec3 target, float smoothing, double delta_time );

#endif
