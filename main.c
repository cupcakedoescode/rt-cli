#include <math.h>      // sqrtf() / tanf()
#include <stdio.h>     // sprintf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <string.h>    // memset() / strcmp()

#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "terminal.h"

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

#define CHAR_RATIO 2
#define BG_CHAR ' '
#define CHAR_GRADIENT ".:/?k38#"
#define GRADIENT_LENGTH 8 // strlen( CHAR_GRADIENT )

#define DEG_TO_RAD(d) ((float) d / 180 * 3.14159265358979)

#define RAY_PUSH_OUT 1e-5

#define MIN_FRAMETIME 16.6 // ~60fps

#define CONSOLE_VISIBLE_LOGS 10
#define CONSOLE_LOGS_HISTORY 100
#define CONSOLE_MAX_LINE 128
#define KEY_MAX_SIZE 16

#define TOGGLE_DEBUG "$debug"
#define TOGGLE_DITHER "$dither"

struct console {
    char logs[CONSOLE_LOGS_HISTORY + 1][CONSOLE_MAX_LINE];
    int cursor, seek;
    double cursor_time;
    bool open;
};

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
    vec3 cam_position = { 0, 0, -5 };
    vec3 cam_rotation = { 0, DEG_TO_RAD(0), 0 };

    // Debug
    char last_key[KEY_MAX_SIZE] = "";
    bool show_console = false;
    bool show_debug = true;

    // Console
    // log 0 is used to save current text when scrolling up through history
    struct console console;
    char console_logs[ CONSOLE_LOGS_HISTORY + 1 ][ CONSOLE_MAX_LINE ] = {};
    int console_cursor = 0;
    int console_seek = 0;

    double cursor_time = 0.0;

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

        if ( strcmp( key, "" ) ) {
            memset( last_key, '\0', KEY_MAX_SIZE );
            strcpy( last_key, key );
        }

        if ( *key==9 ) { // tab
            show_console = !show_console;
        }

        if ( show_console ) {

            if ( !strcmp( key, "" ) ) { // no key is being pressed!
                cursor_time += delta_time;
            }
            else {
                const int l = strlen( console_logs[0] );
                cursor_time = 0;
                // up or down arrow = hide cursor
                if ( !strcmp( key, "\x1b[A" ) || !strcmp( key, "\x1b[B" ) ) {
                    cursor_time = 0.5;
                }
                // not up or down arrow = save history (and show cursor)
                else {
                    if ( console_seek != 0 ) {
                        memset( console_logs[ 0 ], '\0', l );
                        strcpy( console_logs[ 0 ], console_logs[ console_seek ] );
                        console_seek = 0;
                    }

                }


                if ( !strcmp( key, "\x1b" ) ) { // esc
                    show_console = false;
                    memset(console_logs[0], '\0', l );
                    console_cursor = 0;
                }
                else if ( !strcmp( key, "\n" ) ) { // return
                    if ( l != 0 ) { // strcmp( console_logs[0], "" )
                        if ( !strcmp( console_logs[0], TOGGLE_DEBUG ) )
                            show_debug = !show_debug;
                        else if ( !strcmp( console_logs[0], TOGGLE_DITHER ) )
                            dither = !dither;

                        for( int i = CONSOLE_LOGS_HISTORY; i > 1; i-- )
                            strcpy(console_logs[i], console_logs[i-1]);

                        strcpy( console_logs[1], console_logs[0] );
                        memset( console_logs[0], '\0', l );
                        console_cursor = 0;
                    }
                    show_console = false;
                }
                else if ( !strcmp( key, "\x1b[D" ) ) { // left arrow
                    if ( console_cursor > 0 )
                        console_cursor--;
                }
                else if ( !strcmp( key, "\x1b[C" ) ) { // right arrow
                    if ( console_cursor < l )
                        console_cursor++;
                }
                else if ( !strcmp( key, "\x1b[1;5D" ) ) { // ctrl + left
                    if ( console_cursor != 0 ) {
                        const int c = console_cursor;
                        console_cursor--;

                        // loop until you find a character
                        while ( console_logs[0][ console_cursor ] == ' ' && console_cursor > 0 ) {
                            console_cursor--;
                        }

                        // loop until you find a space
                        while ( console_logs[0][ console_cursor ] != ' ' && console_cursor > 0 ) {
                            console_cursor--;
                        }

                        // advance 1 character so its right at the start of a word
                        if ( console_logs[0][ console_cursor ] == ' ' && console_logs[0][ console_cursor + 1 ] != ' ' && console_cursor != c-1  )
                            console_cursor++;
                    }
                }
                else if ( !strcmp( key, "\x1b[1;5C" ) ) { // ctrl + right
                    if ( console_cursor != l ) {
                        console_cursor++;

                        // loop until you find a character
                        while ( console_logs[0][ console_cursor ] == ' ' && console_cursor < l ) {
                            console_cursor++;
                        }

                        // loop until you find a space
                        while ( console_logs[0][ console_cursor ] != ' ' && console_cursor < l ) {
                            console_cursor++;
                        }
                    }
                }
                else if ( !strcmp( key, "\x01" ) ) {
                    console_cursor = 0;
                }
                else if ( !strcmp( key, "\x05" ) ) {
                    console_cursor = l;
                }
                else if ( !strcmp( key, "\x1b[A" ) ) { // up arrow
                    bool found = false;

                    int i = console_seek + 1;
                    while ( i < CONSOLE_LOGS_HISTORY + 1 && !found ) {
                        char buffer[CONSOLE_MAX_LINE];
                        strcpy( buffer, console_logs[0] );
                        memset( buffer + console_cursor, '\0', l - console_cursor );

                        if ( strcmp( console_logs[i], "" ) && strstr( console_logs[i], buffer ) ) {
                            console_seek = i;
                            found = true;
                        }

                        i++;
                    }
                }
                else if ( !strcmp( key, "\x1b[B" ) ) { // down arrow
                    bool found = false;

                    int i = console_seek - 1;
                    while ( i >= 0 && !found ) {
                        char buffer[CONSOLE_MAX_LINE];
                        strcpy( buffer, console_logs[0] );
                        memset( buffer + console_cursor, '\0', l - console_cursor );

                        if ( strcmp( console_logs[i], "" ) && strstr( console_logs[i], buffer ) ) {
                            console_seek = i;
                            found = true;
                        }

                        i--;
                    }

                    if ( !found )
                        console_seek = 0;
                }
                else if ( !strcmp( key, "\x7f" ) ) { // backspace
                    if ( console_cursor != 0 ) {
                        for( int i = console_cursor; i < l; i++ )
                            console_logs[0][ i - 1 ] = console_logs[0][ i ];

                        console_logs[0][ l - 1 ] = 0;
                        console_cursor--;
                    }
                }
                else if ( !strcmp( key, "\x1b[3~" ) ) { // del
                    if ( console_cursor != l ) {
                        for( int i = console_cursor; i < l - 1; i++ )
                            console_logs[0][ i ] = console_logs[0][ i+1 ];

                        console_logs[0][ l - 1 ] = 0;
                    }
                }
                else if ( !strcmp( key, "\x8" ) ) { // ctrl + backspace
                    if ( console_cursor > 0 ) {
                        const int c = console_cursor;
                        int r = 1;
                        console_cursor--;

                        // loop until you find a character
                        while ( ( console_logs[0][ console_cursor ] == ' ' || console_logs[0][ console_cursor ] == 0 ) && console_cursor > 0 ) {
                            console_cursor--;
                            r++;
                        }

                        // loop until you find a space
                        while ( console_logs[0][ console_cursor ] != ' ' && console_cursor > 0 ) {
                            console_cursor--;
                            r++;
                        }

                        if ( console_logs[0][ console_cursor ] == ' ' && console_logs[0][ console_cursor + 1 ] != ' ' && console_cursor != c-1  ) {
                            console_cursor++;
                            r--;
                        }

                        // pull everything in front of the cursor by r characters
                        for( int i = console_cursor; i < l - r; i++ )
                            console_logs[0][ i ] = console_logs[0][ i + r ];

                        // remove the last r characters
                        for( int i = l - 1; i >= l - r; i-- )
                            console_logs[0][ i ] = 0;
                    }
                }
                else if ( !strcmp( key, "\x1b[3;5~" ) ) { // ctrl + del
                    int r = 0;

                    // loop until you find a character
                    while ( console_logs[0][ console_cursor + r ] == ' ' && console_cursor + r < l ) {
                        r++;
                    }

                    // loop until you find a space
                    while ( console_logs[0][ console_cursor + r ] != ' ' && console_cursor + r < l ) {
                        r++;
                    }

                    // loop until you find a character
                    while ( console_logs[0][ console_cursor + r ] == ' ' && console_cursor + r < l ) {
                        r++;
                    }

                    // pull stuff ahead of cursor
                    for( int i = console_cursor; i < l - r; i++ )
                        console_logs[0][ i ] = console_logs[0][ i + r ];

                    // remove last characters
                    for( int i = l - r; i < l; i++ )
                        console_logs[0][ i ] = 0;
                }
                else if ( *key >= 32 && *key <= 126  ) { // from ' ' to '}'
                    if ( l < CONSOLE_MAX_LINE - 1 ) { // 1 for '\0'
                        for( int i = l; i >= console_cursor + 1; i-- )
                            console_logs[0][i] = console_logs[0][ i-1 ];

                        console_logs[0][ console_cursor++ ] = key[0];
                    }
                }
            }
        }
        else // console off
        {
            if ( !strcmp( key, "-" ) )
                fov = fminf( fov + 5, 165 );


            else if ( !strcmp( key, "=" ) )
                fov = fmaxf( 45, fov - 5 );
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
                    // Direct Light
                    } else {
                        // TODO can be > GRADIENT_LENGTH
                        double dot = fabs( vec3_dot( bounce.dir, cam_ray.hit.normal ) );
                        dot = fminf( dot, 1 );

                        char o;
                        if ( dither ) {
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

        // Analytics
        clock_gettime( CLOCK_MONOTONIC, &current_time );
        delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        double frame_time = delta_time;

        if ( delta_time * 1000 < MIN_FRAMETIME ) {
            usleep( 1000 * ( MIN_FRAMETIME - delta_time * 1000 ) );

            clock_gettime( CLOCK_MONOTONIC, &current_time );
            delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        }

        if ( show_debug ) {
            draw_string( frame_buffer, width, height, 0, 0, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            draw_string( frame_buffer, width, height, 0, 1, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", fov, width, height, (float)width/height/CHAR_RATIO );
            draw_string( frame_buffer, width, height, 0, 2, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
            draw_string( frame_buffer, width, height, 0, 3, "[ rot %f %f %f ]", cam_rotation.x, cam_rotation.y, cam_rotation.z );
            draw_string( frame_buffer, width, height, 0, 4, "[ dithering = %s ]", dither ? "on" : "off" );
        }

        if ( show_debug || show_console ) {
            for ( int i = 1; i < CONSOLE_VISIBLE_LOGS + 1; i++ )
                if ( strcmp( console_logs[i], "" ) )
                    draw_string( frame_buffer, width, height, 0, height - 2 - i, " $%d %s", i, console_logs[i] );
        }

        if ( show_console ) {
            const int l = strlen( console_logs[0] );
            char* t = console_logs[console_seek];
            int c = console_cursor + 3;
            if ( l > width - 6) { // TODO
                t = console_logs[0] + strlen( console_logs[0] ) - width + 6 - (strlen( console_logs[0] )-console_cursor);
                c = width - 3;
            }

            draw_string( frame_buffer, width, height, 0, height - 1, " > %s", t );

            if ( (int)( cursor_time * 2 ) % 2 == 0 )
                draw_pixel( frame_buffer, width, height, c, height - 1, '_' );
        }

        write( 1, frame_buffer, width*height );
    }

    write(1, "Connection terminated.\n", 23);
}
