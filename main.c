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
#define CHAR_GRADIENT " .-<l\%VUW#"
#define GRADIENT_LENGTH 10 // strlen( CHAR_GRADIENT )

// Rendering
#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away
#define MIN_FRAMETIME 16.6 // ~60fps

#define BAYER_THRESHOLD 0.5
const float bayer_matrix[2][2] = {
    { 0.125f, 0.625f },
    { 0.875f, 0.375f },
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
        .enable_dither = true,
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
                    if ( options.enable_dither ) {
                        const float threshold = bayer_matrix[ y % 2 ][ x % 2 ];
                        const float step = 255.0f / ( GRADIENT_LENGTH - 1 );      // about 36.4

                        const float c = p.r + threshold * step;
                        const int o = c / 255.0f * ( GRADIENT_LENGTH - 1 );

                        out_buffer[ y ][ x ] = CHAR_GRADIENT[ o ];
                    }
                    else {
                        const int max = GRADIENT_LENGTH - 1;
                        const int c = p.r * max / 255;

                        out_buffer[ y ][ x ] = CHAR_GRADIENT[ c ];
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
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ dithering = %s ]", options.enable_dither ? "on" : "off" );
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
