#include <math.h>      // sqrtf() / tanf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <string.h>    // memset() / strcmp()

#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "terminal.h"
#include "console.h"
#include "commands.h"

// Style
#define CHAR_RATIO 2.2
#define BG_CHAR ' '
//#define CHAR_GRADIENT " .:/?k38#"
//#define CHAR_GRADIENT " .-<l\%VUW#"
#define CHAR_GRADIENT " ;!l\%38#"
#define GRADIENT_LENGTH 8 // strlen( CHAR_GRADIENT )

// Rendering
#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away
#define MIN_FRAMETIME 16.6 // ~60fps

#define B2( i ) ( (i + 0.5) / 4 )
#define B4( i ) ( (i + 0.5) / 16 )
#define B8( i ) ( (i + 0.5) / 64 )

static const float bayer2[ 2 ][ 2 ] = {
    { B2( 0 ), B2( 2 ) },
    { B2( 3 ), B2( 1 ) }
};

static const float bayer4[ 4 ][ 4 ] = {
    { B4( 0 ),  B4( 8 ),  B4( 2 ),  B4( 10 ) },
    { B4( 12 ), B4( 4 ),  B4( 14 ), B4( 6 )  },
    { B4( 3 ),  B4( 11 ), B4( 1 ),  B4( 9 )  },
    { B4( 15 ), B4( 7 ),  B4( 13 ), B4( 5 )  }
};

static const float bayer8[8][8] = {
    { B8( 0 ),  B8( 32 ), B8( 8 ),  B8( 40 ), B8( 2 ),  B8( 34 ), B8(10 ),  B8( 42 ) },
    { B8( 48 ), B8( 16 ), B8( 56 ), B8( 24 ), B8( 50 ), B8( 18 ), B8( 58 ), B8( 26 ) },
    { B8( 12 ), B8( 44 ), B8( 4 ),  B8( 36 ), B8( 14 ), B8( 46 ), B8( 6 ),  B8( 38 ) },
    { B8( 60 ), B8( 28 ), B8( 52 ), B8( 20 ), B8( 62 ), B8( 30 ), B8( 54 ), B8( 22 ) },
    { B8( 3 ),  B8( 35 ), B8( 11 ), B8( 43 ), B8( 1 ),  B8( 33 ), B8( 9 ),  B8( 41 ) },
    { B8( 51 ), B8( 19 ), B8( 59 ), B8( 27 ), B8( 49 ), B8( 17 ), B8( 57 ), B8( 25 ) },
    { B8( 15 ), B8( 47 ), B8( 7 ),  B8( 39 ), B8( 13 ), B8( 45 ), B8( 5 ),  B8( 37 ) },
    { B8( 63 ), B8( 31 ), B8( 55 ), B8( 23 ), B8( 61 ), B8( 29 ), B8( 53 ), B8( 21 ) }
};

// Console display
#define CONSOLE_PADDING_RIGHT 3
#define CONSOLE_PADDING_LEFT 1
#define CONSOLE_PADDING_BOTTOM 1

#define CONSOLE_SUGGESTION_PADDING_BOTTOM 2

#define CONSOLE_CURSOR_PADDING 9

#define CONSOLE_VISIBLE_LOGS 10
#define CONSOLE_VISIBLE_LOGS_OPEN 20

#define CONSOLE_LOG_PADDING_RIGHT 24
#define CONSOLE_LOG_PADDING_RIGHT_OPEN 3

#define CONSOLE_LOG_PADDING_BOTTOM 1
#define CONSOLE_LOG_PADDING_BOTTOM_OPEN 2

typedef struct {
    int r, g, b, a;
} color;

int main ( ) {
    setup_input();

    // Game stuffs
    struct timespec frame_start, current_time;
    double uptime = 0.0, delta_time = 0.0;
    int width, height;
    struct options options = {
        .show_debug = true,
        .dither = 3,
        .is_running = true,
        .fov = 70,
    };

    // Player variables?
    vec3 cam_position = { 0, 0.5, -10 };
    vec3 cam_rotation = { 0, DEG_TO_RAD(0), 0 };

    // Debug
    char last_key[KEY_MAX_SIZE] = "";

    // Console
    struct console console = {
        .logs = {},
        .commands = {},
        .cursor = 0,
        .seek = 0,
        .cursor_time = 0,
        .open = false,
    };

    // clear screen
    write( 1, "\x1b[2J", 5 );

    // Main loop
    while ( options.is_running ) {
        // clear screen but different
        write( 1, "\x1b[H", 4 );

        get_window_size( &width, &height );

        color frame_buffer[ height ][ width ] = {};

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
            double time = delta_time;
            do {
                if ( console_update( &console, key, time ) )
                    read_command( console.commands[1], &options, &console );

                time = 0;
                getch( key, KEY_MAX_SIZE );
            } while ( *key != '\0' ); // instant pasting!!!!
        }
        else // console off
        {
            if ( !strcmp( key, "\t" ) ) { // tab
                console.open = true;
            }
        }

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                // Set angle
                float scale = tanf( DEG_TO_RAD( options.fov * 0.5 ) );

                float px = x / (float)width - 0.5;
                float py = y / (float)height - 0.5;

                float xAng = px * scale;
                float yAng = -py * scale * height / width * CHAR_RATIO;

                vec3 dir= { xAng, yAng, 1 };

                dir = rotate_x ( dir, cam_rotation.x );
                dir = rotate_y ( dir, cam_rotation.y );

                ray cam_ray = {
                    .orig = cam_position,
                    .dir = dir,
                    .hit = { } // return value
                };

                if ( ray_intersects( &cam_ray, object ) ) {
                    ray bounce;
                    bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                    vec3 light_dir = vec3_sub(light, bounce.orig);
                    double light_distance = vec3_size(light_dir);

                    bounce.dir = vec3_normalize( light_dir );

                    // Self shadow
                    if ( ray_intersects( &bounce, object ) && bounce.hit.distance < light_distance ) {
                        frame_buffer[ y ][ x ] = ( color ) { 0, 0, 0, 255 };
                    }
                    // Direct Light
                    else {
                        double dot = fabs( vec3_dot( bounce.dir, cam_ray.hit.normal ) );
                        dot = fminf( dot, 1 );

                        int p = dot * 255;

                        frame_buffer[ y ][ x ] = ( color ) { p, p, p, 255 };
                    }
                }

//                frame_buffer[ y ][ x ] = ( color ) { (float)x / width * 255, 0, 0, 255 };
            }
        }

        // Post processing
        char out_buffer[ height ][ width ];
        memset( out_buffer, BG_CHAR, width * height );

        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                color p = frame_buffer[ y ][ x ];

                if ( p.a != 0 ) {
                    int c; // char to print for this pixel

                    if ( !options.dither ) {
                            c = p.r * GRADIENT_LENGTH / 255;

                            if ( c == GRADIENT_LENGTH )
                                c--;
                    }
                    else {
                        float threshold;

                        switch( options.dither ) {
                            case 1:
                                threshold = bayer2[ y % 2 ][ x % 2 ];
                            break;
                            case 2:
                                threshold = bayer4[ y % 4 ][ x % 4 ];
                            break;
                            default:
                                threshold = bayer8[ y % 8 ][ x % 8 ];
                            break;
                        }

                        float step = (float)255 / ( GRADIENT_LENGTH - 1 );
                        float o = p.r + threshold * step;

                        c = o / 255 * ( GRADIENT_LENGTH - 1 );
                    }

                    out_buffer[ y ][ x ] = CHAR_GRADIENT[ c ];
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
        if ( options.show_debug ) {
            if ( *key != '\0' ) {
                memset( last_key, '\0', KEY_MAX_SIZE );
                strcpy( last_key, key );
            }

            int y = 0;
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", options.fov, width, height, (float)width/height/CHAR_RATIO );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ cam pos %.1f %.1f %.1f ] [ cam dir %.1f %.1f %.1f ]", cam_position.x, cam_position.y, cam_position.z, cam_rotation.x, cam_rotation.y, cam_rotation.z );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ dither = %d ]", options.dither );
            if ( console.open) y += draw_string( width, height, out_buffer, 0, y, width, false, "[ con.cursor = %d ] [ con.seek = %d ]", console.cursor, console.seek );
        }

        // Logs
        if ( options.show_debug || console.open ) {
            int y = height-1 - ( console.open ? CONSOLE_LOG_PADDING_BOTTOM_OPEN : CONSOLE_LOG_PADDING_BOTTOM );
            const int max_x = width - ( console.open ? CONSOLE_LOG_PADDING_RIGHT_OPEN : CONSOLE_LOG_PADDING_RIGHT );
            const int top = y - ( console.open ? CONSOLE_VISIBLE_LOGS_OPEN : CONSOLE_VISIBLE_LOGS );

            for ( int i = 0; i <= CONSOLE_LOGS_HISTORY; i++ ) {
                if ( *console.logs[i] == '\0' )
                    break;

                y -= draw_string( width, height, NULL, CONSOLE_PADDING_LEFT, y, max_x, true, console.logs[i] );

                if ( y < top || y < 0 )
                    break;

                draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT, y, max_x, true, console.logs[i] );
            }
        }

        // Console
        if ( console.open ) {
            char* text = console.commands[console.seek];
            int cursor = ( console.seek == 0 ? console.cursor : (int)strlen(text) ) + CONSOLE_PADDING_RIGHT;

            const int max = width - CONSOLE_PADDING_LEFT - CONSOLE_PADDING_RIGHT - CONSOLE_CURSOR_PADDING;
            if ( cursor > max ) {
                text = text + cursor - max;
                cursor = max;
            }

            draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT, height-1 - CONSOLE_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, "%s %s", console.seek == 0 ? ">" : "~" , text );
            if ( (int)( console.cursor_time * 2 ) % 2 == 0 )
                out_buffer[ height-1 - CONSOLE_PADDING_BOTTOM ][ cursor + CONSOLE_PADDING_LEFT - 1 ] = '_';

            if ( console.seek == 0 ) {
                char command[ CONSOLE_MAX_LINE ];
                strcpy( command, console.commands[ 0 ] );
                command[ console.cursor ] = '\0';

                const char* suggestion = suggest_command( command );
                if ( *suggestion != '\0' )
                    draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT + 2, height-1 - CONSOLE_SUGGESTION_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, "*%s", suggestion );
            }
        }

        write( 1, out_buffer, width * height );
    }
}
