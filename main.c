#include <math.h>      // sqrtf() / tanf()
#include <stdio.h>     // sprintf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <string.h>    // memset() / strcmp()

#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "terminal.h"
#include "console.h"

// Style
#define CHAR_RATIO 2
#define BG_CHAR ' '
#define CHAR_GRADIENT ".:/?k38#"
#define GRADIENT_LENGTH 8 // strlen( CHAR_GRADIENT )

// Rendering
#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away
#define MIN_FRAMETIME 16.6 // ~60fps

// Console display
#define CONSOLE_VISIBLE_LOGS 10
#define CONSOLE_LOG_PADDING 24
#define CONSOLE_PADDING 3
#define CONSOLE_CURSOR_PADDING 9

// Console commands
#define TOGGLE_DEBUG "$debug"
#define TOGGLE_DITHER "$dither"
#define TERMINATE "$exit"

int main ( ) {
    setup_input(); // make getch() not freeze game

    // Game stuffs
    struct timespec frame_start, current_time;
    double uptime = 0.0, delta_time = 0.0;
    int width, height;

    // Thingies I'm gonna put in the options menu
    float fov = 110;
    bool dither = false;
    bool is_running = true;

    // Player variables?
    vec3 cam_position = { 0, 0, -10 };
    vec3 cam_rotation = { 0, DEG_TO_RAD(0), 0 };

    // Debug
    char last_key[KEY_MAX_SIZE] = "";
    bool show_debug = false;

    // Console
    // log 0 is used to save current text when scrolling up through history
    struct console console = {
        { },  // console.logs[][]
        0, 0, // console.cursor / console.seek
        0.0,   // console.cursor_time
        false // console.open
    };

    // Main loop
    write( 1, "\x1b[2J", 5 ); // clear screen
    while ( is_running ) {
        // Set up write stuffs
        write( 1, "\x1b[H", 4 ); // clear screen but different
        get_window_size( &width, &height );
        char frame_buffer[ width * height + 1 ];
        memset( frame_buffer, BG_CHAR, width * height );

        // Time
        uptime += delta_time;
        clock_gettime( CLOCK_MONOTONIC, &frame_start );

        // Objects
        sphere object = {
            { 2*cos( uptime * 2 ), fabs(sin(uptime*5)), 2*sin( uptime *2 ) },
            1
        };
        vec3 light = { -3, 3, -3 };

        // Input
        char key[ KEY_MAX_SIZE ];
        getch( key, KEY_MAX_SIZE );

        if ( console.open ) {
//            do {
                if ( console_update( &console, key, delta_time ) ) {
                    if ( !strcmp( console.logs[1], TOGGLE_DEBUG ) ) {
                        show_debug = !show_debug;
                    }
                    else if ( !strcmp( console.logs[1], TOGGLE_DITHER ) ) {
                        dither = !dither;
                    }
                    else if ( !strcmp( console.logs[1], TERMINATE ) ) {
                        is_running = false;
                    }
                }

//                getch( key, KEY_MAX_SIZE );
//            } while ( key != '\0' );
        }
        else // console off
        {
            if ( !strcmp( key, "\t" ) ) { // tab
                console.open = true;
            }
            if ( !strcmp( key, "-" ) )
                fov = fminf( fov + 5, 165 );


            else if ( !strcmp( key, "=" ) )
                fov = fmaxf( 20, fov - 5 );
        }

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                // Set angle
                float scale = tanf( DEG_TO_RAD( fov * 0.5 ) );

                float px = x / (float)width - 0.5;
                float py = y / (float)height - 0.5;

                float xAng = px * scale;
                float yAng = -py * scale * height / width * CHAR_RATIO;

                vec3 dir= { xAng, yAng, 1 };

                dir = rotate_x ( dir, cam_rotation.x );
                dir = rotate_y ( dir, cam_rotation.y );

                ray cam_ray = {
                    cam_position,
                    dir,
                    {} // hit is the return value
                };

                if ( ray_intersects( &cam_ray, object ) ) {
                    ray bounce;
                    bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                    vec3 light_dir = vec3_sub(light, bounce.orig);
                    double light_distance = vec3_size(light_dir);

                    bounce.dir = vec3_normalize( light_dir );

                    // Self shadow
                    if ( ray_intersects( &bounce, object ) && bounce.hit.distance < light_distance ) {
                        draw_pixel( frame_buffer, width, height, x, y, CHAR_GRADIENT[ 0 ] );
                    }
                    // Direct Light
                    else {
                        // TODO can be > GRADIENT_LENGTH
                        double dot = fabs( vec3_dot( bounce.dir, cam_ray.hit.normal ) );
                        dot = fminf( dot, 1 );

                        char o;
                        if ( dither ) { // TODO implement proper dithering
                            int max = GRADIENT_LENGTH - 1;
                            float m = dot * max;
                            int c = m;

                            bool d = ( x ^ y ) & !( (int)( m * 2 ) & 1 );

                            o = CHAR_GRADIENT[ c - d + 1 ];
                        } else {
                            int max = GRADIENT_LENGTH - 1;
                            int c = dot * max;

                            o = CHAR_GRADIENT[ c + 1 ];
                        }

                        draw_pixel( frame_buffer, width, height, x, y, o );
                    }
                }
            }
        }

        // Time
        clock_gettime( CLOCK_MONOTONIC, &current_time );
        delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        double frame_time = delta_time;

        if ( delta_time * 1000 < MIN_FRAMETIME ) {
            usleep( 1000 * ( MIN_FRAMETIME - delta_time * 1000 ) );

            clock_gettime( CLOCK_MONOTONIC, &current_time );
            delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        }

        // Debug
        if ( show_debug ) {
            if ( *key != '\0' ) {
                memset( last_key, '\0', KEY_MAX_SIZE );
                strcpy( last_key, key );
            }

            int y = 0;
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", fov, width, height, (float)width/height/CHAR_RATIO );
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ rot %f %f %f ]", cam_rotation.x, cam_rotation.y, cam_rotation.z );
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ dithering = %s ]", dither ? "on" : "off" );
            y += draw_string( frame_buffer, width, height, 0, y, width, false, "[ con.cursor = %d ] [ con.seek = %d ]", console.cursor, console.seek );
        }

        if ( show_debug || console.open ) {
            const int max_x = width - CONSOLE_LOG_PADDING - 3;
            int y = height - 2;
            const int top = y - CONSOLE_VISIBLE_LOGS;

            for ( int i = 1; i <= CONSOLE_LOGS_HISTORY; i++ ) {
                if ( *console.logs[i] == '\0' )
                    break;

                y -= draw_string( NULL, width, height, 1, y, max_x, true, "%s %s", console.seek == i ? " >" : "~", console.logs[i] );

                if ( y < top || y < 0 )
                    break;

                draw_string( frame_buffer, width, height, 1, y, max_x, true, "%s %s", console.seek == i ? " >" : "~", console.logs[i] );
            }
        }

        if ( console.open ) {
            char* text = console.logs[console.seek];
            int cursor = ( console.seek == 0 ? console.cursor : (int)strlen(text) ) + CONSOLE_PADDING;

            const int max = width - CONSOLE_PADDING - CONSOLE_CURSOR_PADDING;
            if ( cursor > max ) {
                text = text + cursor - max;
                cursor = max;
            }

            draw_string( frame_buffer, width, height, 1, height - 1, width - CONSOLE_PADDING, false, "%s %s", console.seek == 0 ? ">" : "~" , text );

            if ( (int)( console.cursor_time * 2 ) % 2 == 0 )
                draw_pixel( frame_buffer, width, height, cursor, height - 1, '_' );
        }

        write( 1, frame_buffer, width*height );
    }

    write(1, "Connection terminated.\n", 23);
}
