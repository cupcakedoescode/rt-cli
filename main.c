#include <math.h>      // sqrtf() / tanf()
#include <stdio.h>     // sprintf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <string.h>    // memset()

#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "terminal.h"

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

#define MESSAGE_COUNT 10
#define MESSAGE_LENGTH 128

#define TOGGLE_DEBUG "$debug"
#define TOGGLE_DITHER "$dither"

// COPIED THIS FROM MY OTHER LIL PROJECT IDK

// PROGRAM GOES HERE IDK

int main ( int argc, char** argv ) {
    // Game stuffs
    struct timespec frame_start, current_time;
    double uptime = 0.0, delta_time = 0.0;
    int width, height;

    // Thingies I'm gonna put in the options menu
    float fov = 110;
    bool dither = false;
    bool is_running = true;
    bool show_console = false;
    bool show_debug = true;

    // Player variables?
    vec3 cam_position = { 0, 0, -5 };
    vec3 cam_rotation = { 0, DEG_TO_RAD(0), 0 };

    // Debug
    char last_key = -1;
    char text[MESSAGE_LENGTH];
    char text_save[MESSAGE_LENGTH];
    char message[MESSAGE_COUNT][MESSAGE_LENGTH] = {};
    int text_length = 0;
    int text_pointer = 0;
    int escape_sequence = 0;
    int history_num = -1;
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
        char key = getch(&escape_sequence);

        if ( key > 0 )
            last_key = key;

        if ( key == 9 ) { // tab
            show_console = !show_console;
        }

        if ( show_console ) {
            if ( key != 0 && key != -1 )
                cursor_time = 0;
            else
                cursor_time += delta_time;

            if ( key == 27 ) { // esc
                show_console = false;
                memset(text, 0, text_length);
                text_pointer = 0;
                text_length = 0;
                history_num = -1;
            }
            if ( key == 10 ) { // return
                if ( strcmp( text, "" ) != 0 ) {
                    if ( strcmp( text, TOGGLE_DEBUG ) == 0 )
                        show_debug = !show_debug;
                    else if ( strcmp( text, TOGGLE_DITHER ) == 0 )
                        dither = !dither;

                    for( int i = MESSAGE_COUNT - 1; i > 0; i-- )
                        strcpy(message[i], message[i-1]);

                    strcpy( message[0], text );
                    memset( text, 0, text_length );
                    text_pointer = 0;
                    text_length = 0;
                }
                show_console = false;
                history_num = -1;
            }
            else if ( key == -70 ) { // left arrow
                text_pointer--;
                history_num = -1;
            }
            else if ( key == -69 ) { // right arrow
                text_pointer++;
                history_num = -1;
            }
            else if ( key == -67 ) { // up arrow
                for ( int i = history_num + 1; i < MESSAGE_COUNT; i++ ) {
                    char buffer[MESSAGE_LENGTH];
                    strcpy( buffer, text );
                    memset( buffer + text_pointer, 0, text_length - text_pointer );

                    if ( strcmp( message[i], "" ) != 0 && strstr( message[i], buffer ) ) {
                        if ( history_num == -1 ) {
                            memset( text_save, 0, strlen( text_save ) );
                            strcpy( text_save, text );
                        }

                        memset( text, 0, text_length );
                        strcpy( text, message[i] );
                        text_length = strlen( message[i] );
                        history_num = i;
                        cursor_time = 0.5;
                        break;
                    }
                }
            }
            else if ( key == -68 ) { // down arrow
                if ( history_num == 0 ) {
                    history_num = -1;
                    memset( text, 0, text_length );
                    strcpy( text, text_save );
                    text_length = strlen( text_save );
                    cursor_time = 0.5;
                } else if ( history_num != -1 ) {
                    for ( int i = history_num - 1; i >= 0; i-- ) {

                        char buffer[MESSAGE_LENGTH];
                        strcpy( buffer, text );
                        memset( buffer + text_pointer, 0, text_length - text_pointer );

                        if ( strcmp( message[i], "" ) != 0 && strstr( message[i], buffer ) ) {
                            memset( text, 0, text_length );
                            strcpy( text, message[i] );
                            text_length = strlen( message[i] );
                            history_num = i;
                            cursor_time = 0.5;
                            break;
                        }
                    }
                }
            }
            else if ( key == 127 ) { // backspace
                if ( text_pointer != 0 ) {
                    for( int i = text_pointer; i < text_length; i++ )
                        text[i-1] = text[i];

                    text[ text_length-- - 1 ] = '\0';
                    text_pointer--;
                    history_num = -1;
                }
            }
            else if ( key == 126 ) { // del
                if ( text_pointer != text_length ) {
                    for( int i = text_pointer; i < text_length - 1; i++ )
                        text[i] = text[i+1];

                    text[ text_length-- - 1 ] = '\0';
                    history_num = -1;
                }
            }
            if ( key >= 32 && key <= 122  ) { // space ~ z
                text_length++;
                for( int i = text_length - 1; i >= text_pointer + 1; i-- )
                    text[i] = text[i-1];

                text[ text_pointer++ ] = key;
                history_num = -1;
            }
            if ( text_length < 0 )
                text_length = 0;
            if ( text_pointer < 0 )
                text_pointer = 0;
            if ( text_pointer > text_length )
                text_pointer = text_length;
        }
        else // console off
        {
            if ( key == 45 ) // -
                fov = fminf( fov + 5, 165 );
            else if ( key == 61 ) // =
                fov = fmaxf( 45, fov - 5 );
        }

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                // Set angle
                float xScale = tanf( DEG_TO_RAD( fov * 0.5 ) );
                float yScale = tanf( DEG_TO_RAD( fov * 0.5 * height / width * CHAR_RATIO ) );

                float px = x / (float)width - 0.5;
                float py = y / (float)height - 0.5;

                float xAng = px * xScale;
                float yAng = -py * yScale;

                vec3 dir= { xAng, yAng, 1 };

                dir = rotate_x ( dir, cam_rotation.x );
                dir = rotate_y ( dir, cam_rotation.y );

                ray cam_ray = {
                    cam_position,
                    dir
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
                        int max = GRADIENT_LENGTH - 1;
                        float m = dot * max;
                        int c = m;

                        bool d = dither && ( x ^ y ) & !( (int)( m * 2 ) & 1 );

                        draw_pixel( frame_buffer, width, height, x, y, CHAR_GRADIENT[ c - d + 1 ] );
                    }
                }
            }
        }

        // Analytics
        clock_gettime( CLOCK_MONOTONIC, &current_time );
        delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        double frame_time = delta_time;

        if ( delta_time < MIN_FRAMETIME ) {
            usleep( 1000 * ( MIN_FRAMETIME - delta_time * 1000 ) );

            clock_gettime( CLOCK_MONOTONIC, &current_time );
            delta_time = ( current_time.tv_sec - frame_start.tv_sec ) + (current_time.tv_nsec - frame_start.tv_nsec) / 1e9;
        }

            draw_string( frame_buffer, width, height, 0, 0, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
        if ( show_debug ) {
            draw_string( frame_buffer, width, height, 0, 1, "[ %.1f FOV ] [ w = %d, h = %d]", fov, width, height );
            draw_string( frame_buffer, width, height, 0, 2, "[ key = %d / %d ]", last_key, escape_sequence );
            draw_string( frame_buffer, width, height, 0, 3, "[ rot %f %f %f ]", cam_rotation.x, cam_rotation.y, cam_rotation.z );
            draw_string( frame_buffer, width, height, 0, 4, "[ dithering = %s ]", dither ? "on" : "off" );
        }

        if ( show_debug || show_console ) {
            for ( int i = 0; i < MESSAGE_COUNT; i++ )
                if ( strcmp( message[i], "" ) != 0 )
                    draw_string( frame_buffer, width, height, 0, height - 3 - i, " > %s", message[i] );
        }

        if ( show_console ) {
            char* txt = text;
            if (text_length > width - 6)
                txt = text + text_length - width + 6;
            draw_string( frame_buffer, width, height, 0, height - 1, " > %s", txt );

            if ( (int)( cursor_time * 2 ) % 2 == 0 )
                draw_pixel( frame_buffer, width, height, text_pointer + 3, height - 1, '_' );
        }

        write( 1, frame_buffer, width*height );
    }

    write(1, "Connection terminated.\n", 23);
}
