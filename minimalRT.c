#include <math.h>      // sqrtf() / tanf()
#include <stdlib.h>    // exit()
#include <stdio.h>     // sprintf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <sys/ioctl.h> // dynamic window sizes
#include <string.h>    // memset()
#include <stdbool.h>   // booleans ig idk

#define CHAR_RATIO 2

#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)

#define RAY_PUSH_OUT 1e-5

/*
Monocraft font characters sorted by brightness (divided into 9 levels)
.·
',:`¨´;"¸
*-_¯^!¡¦<()|÷/>\~
¬{°i¹}³lìíï¿+Yr?x×v²tÝî=
«»JI[]fLTc%ºÌÍjk17oÎÏnu
FsCzç¢VXµmPÞª±p3a¤æòóöhqùúüw$ÇZ&69SeôKøyûU
4£þ2àáäbðõOQÙÚñEd¥85âèéëgÒÓÛÜGýÈÉHMNW§½åÔÕÖêßãDRÊËA
ÀÁÑ0#ÆÐBÂÃÄ¼@¶Å
Ø¾©®
*/

#define BG_CHAR ' '
#define CHAR_GRADIENT ".:/?k38#"
#define GRADIENT_LENGTH 8 // strlen( CHAR_GRADIENT )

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
    return a.x*a.x + a.y*a.y + a.z*a.z;
}

float vec3_size (const vec3 a) {
    return sqrtf( a.x*a.x + a.y*a.y + a.z*a.z );
}

float vec3_dot ( const vec3 a, const vec3 b ) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

vec3 vec3_normalize ( const vec3 a ) {
    return vec3_div( a, vec3_size( a ) );
}

bool quadratic_solve (const float a, const float b, const float c, float* x0, float* x1) {
    float discr = b*b - 4 * a*c;

    if ( discr < 0 )
        return false;

    if ( discr == 0 ) {
        *x0 = *x1 = -b / (2*a);
    }
    else {
        float q = ( b >= 0) ?
            (-b - sqrtf(discr)) / 2:
            (-b + sqrtf(discr)) / 2;

        *x0 = q / a; // TODO can divide by 0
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
    float c = vec3_dot( L, L ) - object.radius*object.radius;

    float x0, x1;
    if ( !quadratic_solve( a, b, c, &x0, &x1 ) )
        return false;

    if ( x0 <= 0 ) {
        x0 = x1;
        if ( x0 <= 0 )
            return false;
    }

    ray->hit.distance = x0; // actual distance = hit.distance * vec3_size(ray.dir); not calculated to avoid unnecessary sqrt
    ray->hit.point = vec3_add( ray->orig, vec3_mult( ray->dir, x0 ) );
    ray->hit.normal = vec3_normalize( vec3_sub( ray->hit.point, object.center ) );

    return true;
}

void get_window_size ( int* width, int* height ) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row;
}

void set_pixel ( const int width, const int height, const int x, const int y, const char c, char* frame_buffer ) {
    if ( x < 0 || x > width - 1 || y < 0 || y > height - 1 )
        return;

    frame_buffer[ width * y + x ] = c;
}

void draw_string ( const int width, const int height, const int x, const int y, const char* str, char* frame_buffer ) {
    if ( x < 0 || x > width - 1 || y < 0 || y > height - 1 )
        return;

    for ( int i = 0; str[i] != '\0' && x + i < width; i++)
        frame_buffer[ width * y + x + i ] = str[i];
}

// PROGRAM GOES HERE IDK

int main ( int argc, char** argv ) {
    // Game stuffs
    struct timespec frame_start, current_time;
    float game_time = 0.0, delta_time = 0.0;
    int width, height;

    // Thingies I'm gonna put in the options menu
    float fov = 70;
    bool dither = false;

    // Player variables?
    vec3 cam_position = { 0, 0, -7 };
    vec3 cam_rotation = { 0, 0, 0 };

    // Main loop
    write( 1, "\x1b[2J", 5 ); // clear screen
    while ( true ) {
        // Set up write stuffs
        write( 1, "\x1b[H", 4 ); // clear screen but different
        get_window_size( &width, &height );
        char frame_buffer[ width * height + 1 ];
        memset( frame_buffer, BG_CHAR, width * height );

        // Time
        game_time += delta_time;
        clock_gettime( CLOCK_MONOTONIC, &frame_start );

        // Objects
        sphere object = {
            { 2*cos( game_time / 500 ), 0, 2*sin( game_time / 500 ) },
            1
        };
        vec3 light = { -3, -3, -5 };

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                // Set angle
                float px = x - width / 2.;
                float py = y - height / 2.;
                float xAng = tanf( px / width * ( DEG_TO_RAD(fov) / CHAR_RATIO ) );
                float yAng = tanf( py / height * ( DEG_TO_RAD(fov) * height/width ) );

                ray cam_ray = {
                    cam_position,
                    (vec3) { xAng, yAng, 1 }
                };

                if ( ray_intersects_sphere( &cam_ray, object ) ) {
                    ray bounce;
                    bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                    vec3 light_dir = vec3_sub(light, bounce.orig);
                    float light_distance = vec3_size(light_dir);

                    bounce.dir = vec3_normalize( light_dir );

                    // Self shadow
                    if ( ray_intersects_sphere( &bounce, object ) && bounce.hit.distance < light_distance )
                        set_pixel( width, height, x, y, CHAR_GRADIENT[ 0 ], frame_buffer );

                    // Direct Light
                    else {
                        float dot = fmaxf( // TODO can be > GRADIENT_LENGTH
                            0,
                            vec3_dot( bounce.dir, cam_ray.hit.normal )
                        );
                        int max = GRADIENT_LENGTH - 1;
                        float m = dot * max;
                        int c = m;

                        bool d = dither && ( x ^ y ) & !( (int)( m * 2 ) & 1 );

                        set_pixel( width, height, x, y, CHAR_GRADIENT[ c - d + 1 ], frame_buffer );
                    }
                }
            }
        }

        // Analytics
        clock_gettime( CLOCK_MONOTONIC, &current_time );
        delta_time = ( current_time.tv_sec - frame_start.tv_sec ) * 1e3 + (current_time.tv_nsec - frame_start.tv_nsec) / 1e6;
        float frame_time = delta_time;

        if ( delta_time < MIN_FRAMETIME ) {
            usleep( 1000 * ( MIN_FRAMETIME - delta_time ) );

            clock_gettime( CLOCK_MONOTONIC, &current_time );
            delta_time = ( current_time.tv_sec - frame_start.tv_sec ) * 1e3 + (current_time.tv_nsec - frame_start.tv_nsec) / 1e6;
        }

        char analytics[64];
        sprintf( analytics, "[%dFPS / %.2fms / %.2fms] [%.1f FOV]", (int)(1000 / delta_time), delta_time, frame_time, fov );
        draw_string( width, height, 15, 15, analytics, frame_buffer );
        write( 1, frame_buffer, width*height );
    }
}
