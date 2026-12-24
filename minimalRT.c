#include <math.h>      // pow() / sqrt()
#include <stdlib.h>    // exit()
#include <stdio.h>     // putchar() / printf()
#include <time.h>      // clock_gettime()
#include <string.h>    // strlen()
#include <unistd.h>    // usleep()
#include <sys/ioctl.h> // dynamic window sizes

#define CHAR_RATIO 2

#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)

#define RAY_PUSH_OUT 1e-5

//.·',:`¨´;"¸­*-_¯^!¡¦<()|÷/>\~¬{°i¹}³lìíï¿+Yr?x×v²tÝî=«»JI[]fLTc%ºÌÍjk17oÎÏnuFsCzç¢VXµmPÞª±p3a¤æòóöhqùúüw$ÇZ&69SeôKøyûU4£þ2àáäbðõOQÙÚñEd¥85âèéëgÒÓÛÜGýÈÉHMNW§½åÔÕÖêßãDRÊËAÀÁÑ0#ÆÐBÂÃÄ¼@¶ÅØ¾©®
#define CHAR_GRADIENT ".:/?k38#"

#define MIN_FRAMETIME 16.6 // ~60fps

// DATA TYPES

typedef struct {
    float x, y, z;
} vec3;

typedef struct {
    vec3 point, normal;
    float distance;
} hit;

typedef struct {
    vec3 orig, dir;
    hit hit;
} ray;

typedef struct {
    vec3 center;
    float radius;
} sphere;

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

vec3 vec3_div ( const vec3 a, const float b ) {
    return (vec3) { a.x / b, a.y / b, a.z / b };
}

float vec3_sqsize (const vec3 a) { // squared size
    return pow(a.x, 2) + pow(a.y, 2) + pow(a.z, 2);
}

float vec3_size (const vec3 a) { // squared size
    return sqrt( pow(a.x, 2) + pow(a.y, 2) + pow(a.z, 2) );
}

float vec3_dot ( const vec3 a, const vec3 b ) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

vec3 vec3_normalize ( const vec3 a ) {
    return vec3_div( a, vec3_size( a ) );
}

bool quadratic_solve (const float a, const float b, const float c,
                        float* x0, float* x1) {
    float discr = pow(b, 2) - 4 * a*c;

    if ( discr < 0 )
        return false;

    if ( discr == 0 ) {
        *x0 = *x1 = -b / (2*a);
    }
    else {
        float q = ( b > 0) ?
            (-b - sqrt(discr)) / 2:
            (-b + sqrt(discr)) / 2;

        *x0 = q / a;
        *x1 = c / q; // what

        if ( *x0 > *x1 ) {
            float tmp = *x0;
            *x0 = *x1;
            *x1 = tmp;
        }
    }

    return true;
}

bool ray_intersects_sphere ( ray* ray, const sphere object ) {
    vec3 L = vec3_sub( ray->orig, object.center );

    float a = vec3_dot( ray->dir, ray->dir ); // always = 1 if vector is normalized
    float b = 2 * vec3_dot( ray->dir, L );
    float c = vec3_dot( L, L ) - pow( object.radius, 2 );

    float x0, x1;
    if ( !quadratic_solve( a, b, c, &x0, &x1 ) )
        return false;

    if ( x0 <= 0 ) {
        x0 = x1;
        if ( x0 <= 0 )
            return false;
    }

    ray->hit.distance = x0; // incorrect if vector not normalized
    ray->hit.point = vec3_add( ray->orig, vec3_mult( ray->dir, x0 ) );
    ray->hit.normal = vec3_normalize( vec3_sub( ray->hit.point, object.center ) );

    return true;
}

void get_window_size (int* width, int* height) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row - 1; // TODO? -1 because printing stats at the bottom
}

// PROGRAM GOES HERE IDK

int main ( int argc, char** argv ) {
    struct timespec frame_start, current_time;
    float game_time = 0.0, delta_time = 0.0;

    int width, height;
    float fov = 90;
    float camX, camY;

    printf("\x1b[2J"); // clear screen
    while ( true ) {
        printf("\x1b[H"); // clear screen but different
        game_time += delta_time;

        clock_gettime( CLOCK_REALTIME, &frame_start );

        get_window_size( &width, &height );

        for ( float y = -height / 2; y < height / 2; y++ ) {
            for ( float x = -width / 2; x < width / 2; x++ ) {

                float xAng = tan( x / width * (DEG_TO_RAD(fov) / CHAR_RATIO));
                float yAng = tan( y / height * (DEG_TO_RAD(fov) * height/width) );

                ray cam_ray = {
                    { 0, 0, -7 },
                    (vec3) { xAng, yAng, 1 }
                };

                sphere object = {
                    { 2*cos( game_time / 500 ), 0, 2*sin( game_time / 500 ) },
                    1
                };

                vec3 light = { -3, -3, -2 };

                if ( ray_intersects_sphere( &cam_ray, object ) ) {
                    ray bounce = {
                        vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) )
                    };
                    bounce.dir = vec3_normalize( vec3_sub( light, bounce.orig ) );

                    if ( ray_intersects_sphere( &bounce, object ) )
                        putchar( CHAR_GRADIENT[0] );
                    else {
                        float dot = vec3_dot( bounce.dir, cam_ray.hit.normal );
                        int max = strlen( CHAR_GRADIENT ) - 1;
                        int c = fabs( dot ) * max + 1;
                        putchar( CHAR_GRADIENT[c] );
                    }
                } else
                    putchar(' ');
            }
            putchar('\n');
        }

        // Analytics

        clock_gettime( CLOCK_REALTIME, &current_time );
        delta_time = ( current_time.tv_sec - frame_start.tv_sec ) * 1e3 + (current_time.tv_nsec - frame_start.tv_nsec) / 1e6;
        float frame_time = delta_time;

        if ( delta_time < MIN_FRAMETIME ) {
            usleep( 1000 * ( MIN_FRAMETIME - delta_time ) );

            clock_gettime( CLOCK_REALTIME, &current_time );
            delta_time = ( current_time.tv_sec - frame_start.tv_sec ) * 1e3 + (current_time.tv_nsec - frame_start.tv_nsec) / 1e6;
        }

        printf("[%dFPS / %.2fms / %.2fms] [%.1f FOV]", (int)(1000 / delta_time), delta_time, frame_time, fov);
    }
}
