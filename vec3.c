#include <math.h>
#include "vec3.h"

vec3 vec3_add ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x + b.x, a.y + b.y, a.z + b.z };
}

vec3 vec3_sub ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x - b.x, a.y - b.y, a.z - b.z };
}

vec3 vec3_mult ( const vec3 a, const double b ) {
    return (vec3) { a.x * b, a.y * b, a.z * b };
}

vec3 vec3_div ( const vec3 a, const double b ) {
    return (vec3) { a.x / b, a.y / b, a.z / b };
}

double vec3_sqsize (const vec3 a) {
    return a.x*a.x + a.y*a.y + a.z*a.z;
}

double vec3_size (const vec3 a) {
    return sqrtf( a.x*a.x + a.y*a.y + a.z*a.z );
}

double vec3_dot ( const vec3 a, const vec3 b ) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

vec3 vec3_normalize ( const vec3 a ) {
    return vec3_div( a, vec3_size( a ) );
}

vec3 vec3_rotate_x(vec3 point, double ang) {
    return (vec3) {
        point.x,
        point.y * cos(ang) - point.z * sin(ang),
        point.z * cos(ang) + point.y * sin(ang)
    };
}

vec3 vec3_rotate_y(vec3 point, double ang) {
    return (vec3) {
        point.x * cos(ang) + point.z * sin(ang),
        point.y,
        point.z * cos(ang) - point.x * sin(ang)
    };
}

vec3 vec3_rotate_z(vec3 point, double ang) {
    return (vec3) {
        point.x * cos(ang) - point.y * sin(ang),
        point.y * cos(ang) + point.x * sin(ang),
        point.z
    };
}

vec3 vec3_lerp( vec3 current, vec3 target, float smoothing, double delta_time ) {
	float s = smoothing * delta_time;
	if ( s > 1 )
		s = 1;

	vec3 delta = vec3_mult( vec3_sub( target, current ), s );
	return vec3_add( current, delta );
}
