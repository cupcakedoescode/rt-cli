#include <math.h>  // for pow and sqrt
#include <stdio.h> // putchar / printf

// DATA TYPES

typedef struct {
    float x, y, z;
} vec3;

typedef struct {
    vec3 orig, dir;
} ray;

// DATATYPE HELPER FUNCTIONS

vec3 vec3_add ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x + b.x, a.y + b.y, a.z + b.z };
}

vec3 vec3_sub ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x - b.x, a.y - b.y, a.z - b.z };
}

vec3 vec3_mult ( const vec3 a, const float b ) {
    return (vec3) { a.x * b, a.y * b, a.z * b };
}

float vec3_sqsize (const vec3 a) { // squared size
    return pow(a.x, 2) + pow(a.y, 2) + pow(a.z, 2);
}

float vec3_dot ( const vec3 a, const vec3 b ) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

bool vec3_intersects_sphere ( ray ray, vec3 C, float radius ) {
    vec3 L = vec3_sub( C, ray.orig );     // ray to sphere center
    float T = vec3_dot( L, ray.dir );     // ray to line perpendicular to ray that passes through sphere center

    if ( T < 0 )
        return false;

    float D = sqrt( vec3_sqsize( L ) - T );

    if ( D < 0 || pow(D, 2) > pow(radius, 2) )
        return false;

    float dT = sqrt( pow(radius, 2) - pow(D, 2) );
    float t0 = T - dT;
    float t1 = T + dT;

    return true;
}

// PROGRAM GOES HERE IDK

void main () {
    for ( int y = -10; y < 10; y++ ) {
        for ( int x = -20; x < 20; x++ ) {
            vec3 orig = { 0, 0, 0 };
            vec3 dir = { 0, 0, 1 };

            vec3 C = { 0, 0, 5 };
            float r = 3;

            ray ray = { orig, dir };
            if ( vec3_intersects_sphere ( ray, C, r ) )
                putchar('X');
            else
                putchar('.');
        }
        putchar('\n');
    }
}
