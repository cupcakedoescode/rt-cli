#include <math.h>      // sqrtf() / tanf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <string.h>    // memset() / strcmp()
#include <stdlib.h>     // rand()

#include "vec3.h"
#include "ray.h"
#include "sphere.h"
#include "terminal.h"
#include "console.h"
#include "commands.h"
#include "style.h"
#include "camera.h"
#include "render.h"

// Rendering
#define RAD_TO_DEG( r ) ( (int)( (float)( r ) / M_PI * 180 ) % 360 )
#define MIN_FRAMETIME 16.6 // ~60fps

#define NUM_SPHERES 100
#define SPHERE_DISPERSION_X 20
#define SPHERE_DISPERSION_Z 20
#define SPHERE_RADIUS 0.7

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
char* CONSOLE_WELCOME_MESSAGE[] = {
    "hi hi! welcome to my project :3c",
    "use [ WASD ] to move and [ arrow keys ] to look around!!",
    "also, use [ tab ] to open the console and *$help* to see the available commands!!",
    "( PgUp / PgDown to scroll)",
    NULL
};

#define CONSOLE_PADDING_RIGHT 3
#define CONSOLE_PADDING_LEFT 1
#define CONSOLE_PADDING_BOTTOM 1

#define CONSOLE_SUGGESTION_PADDING_BOTTOM 2

#define CONSOLE_CURSOR_PADDING 9

#define CONSOLE_VISIBLE_LOGS 10
#define CONSOLE_VISIBLE_LOGS_OPEN 20

#define CONSOLE_LOG_WIDTH 57
#define CONSOLE_LOG_WIDTH_OPEN 100

#define CONSOLE_LOG_PADDING_BOTTOM 1
#define CONSOLE_LOG_PADDING_BOTTOM_OPEN 2

float lerp( float current, float target, float smoothing, double delta_time ) {
	float s = smoothing * delta_time;
	if ( s > 1 )
		s = 1;

	float delta = ( target - current ) * s;
	return current + delta;
}

int main ( ) {
    setup_input();

    // Game stuffs
    struct timespec frame_start, current_time;
    double uptime = 0.0, delta_time = 0.0;
    double gametime = 0.0, game_delta_time = 0.0;
    int width, height;

	// Objects
	sphere spheres[ NUM_SPHERES ];
	for ( int i = 0; i < NUM_SPHERES; i++ )
		spheres[ i ] = (sphere) {
		    .center = {
				(float)rand() / RAND_MAX * 2 * SPHERE_DISPERSION_X - SPHERE_DISPERSION_X,
				-0.5,
				(float)rand() / RAND_MAX * 2 * SPHERE_DISPERSION_Z - SPHERE_DISPERSION_Z
	    	},
    		.radius = SPHERE_RADIUS,
	    	.color = { rand() % MAX_COLOR + 1, 1 }
    	};

    // Controllable
    struct options options = {
        .pause = false,
        .show_debug = false,
        .show_logs = true,
        .dither_mode = 2,
        .shading_level = FULL_SHADING,
        .max_chars = 4,
        .scale = 1,
        .is_running = true,
        .fov = 90,
        .ambient_light = 0.1,

        .test_scene = false
    };

    struct camera camera = {
    	.y_speed = 0.0,
        .position = { 0.0, 0.0, -5.0 },
        .rotation = { 0.0, 0.0, 0.0 }
    };

	// Smoothed
	float fov = 0.0;
	vec3 cam_position = { 0.0, 0.0, 0.0 };
	vec3 cam_rotation = { 0.0, 0.0, 0.0 };

    // Debug
    char last_key[KEY_MAX_SIZE] = "";

    // Console
    struct console console = {
        .logs = { },
        .commands = { },
        .cursor = 0,
        .seek = 0,
        .scroll = 0,
        .cursor_time = 0.0,
        .open = false
    };

	for ( int i = 0; CONSOLE_WELCOME_MESSAGE[ i ] != NULL; i++ )
	    console_log( &console, CONSOLE_WELCOME_MESSAGE[ i ] );

    write( STDOUT_FILENO, "\e[2J", 5 ); // clear screen

    // Main loop
    while ( options.is_running ) {
        // clear screen but different
        write( STDOUT_FILENO, "\e[H", 4 );

        get_window_size( &width, &height );
        color(* frame_buffer) [ width ] = calloc( height, width * sizeof( color ) );

        // Time
        uptime += delta_time;
        gametime += game_delta_time;
        clock_gettime( CLOCK_MONOTONIC, &frame_start );

        vec3 light = { SPHERE_DISPERSION_X * sin( gametime ), 5.0, SPHERE_DISPERSION_Z * cos( gametime ) };

        // Input
        char key[ KEY_MAX_SIZE ];
        getch( key, KEY_MAX_SIZE );

        if ( !strcmp( key, "\t" ) ) { // tab
            console.open = !console.open;
        }

        if ( console.open ) {
            double time = game_delta_time;
            do {
                if ( console_update( &console, key, time ) )
                    read_command( console.commands[1], &options, &console );

                time = 0;
                getch( key, KEY_MAX_SIZE );
            } while ( *key != '\0' ); // instant pasting!!!!
        }
        else {
            move_camera( &camera, key );

            // ignore more than 1 input per frame
            while ( *key != '\0' ) {
                getch( key, KEY_MAX_SIZE );
            }
        }

		// Apply movement
		camera.y_speed -= CAMERA_GRAVITY_SPEED * delta_time;
		camera.position.y = fmaxf( 0, camera.position.y + camera.y_speed * delta_time );
		cam_position.y = camera.position.y;

		fov = lerp( fov, options.fov, FOV_SMOOTHING, delta_time );
		cam_position = vec3_lerp( cam_position, camera.position, MOVEMENT_SMOOTHING, delta_time );
		cam_rotation = vec3_lerp( cam_rotation, camera.rotation, ROTATION_SMOOTHING, delta_time );

        // Render
        if ( options.test_scene ) {
	    	for ( int y = 0; y < height / options.scale; y++ )
    	    	for ( int x = 0; x < width / options.scale; x++ )
            		frame_buffer[ y ][ x ] = ( color ) { (float)y * options.scale / height * MAX_COLOR, (float)x * options.scale / width };
        }
        else {
			render( width, height, frame_buffer, fov, cam_position, cam_rotation, light, options, NUM_SPHERES, spheres );
		}

        // Post processing
        cell(* cells) [ width ] = calloc( height, width * sizeof( cells ) );
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                color p = frame_buffer[ y / options.scale ][ x / options.scale ];

                if ( p.brightness < MIN_LIGHT ) {
                    draw_char( width, height, cells, x, y, p.value, CHAR_GRADIENT[ 0 ] );
                    continue;
                }

                int c; // char to print for this pixel

                if ( !options.dither_mode ) {
                        c = p.brightness * options.max_chars;

                        if ( c == options.max_chars )
                            c--;
                }
                else {
                    float threshold;

                    switch( options.dither_mode ) {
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

                    float step = 1.0f / ( options.max_chars - 1 );
                    float o = p.brightness + threshold * step;

                    c = o * ( options.max_chars - 1 );
                }

                if ( c < options.max_chars / 2 )
                    c = c * (float)( GRADIENT_LENGTH ) / options.max_chars;
                else
                    c = ( c + 1 ) * (float)( GRADIENT_LENGTH ) / options.max_chars - 1;

                draw_char( width, height, cells, x, y, p.value, CHAR_GRADIENT[ c ] );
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

        if ( options.pause )
            game_delta_time = 0.0;
        else
            game_delta_time = delta_time;

        // Debug
        if ( options.show_debug ) {
            if ( *key != '\0' ) {
                memset( last_key, '\0', KEY_MAX_SIZE );
                strcpy( last_key, key );
            }

            int y = 0;
            y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", fov, width, height, (float)width/height/CHAR_RATIO );
            y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
			vec3 rotation = { RAD_TO_DEG( cam_rotation.x ), RAD_TO_DEG( cam_rotation.y ), RAD_TO_DEG( cam_rotation.z ) };
            y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ cam pos %.1f %.1f %.1f ] [ cam dir %.0f %.0f %.0f ]", cam_position.x, cam_position.y, cam_position.z, rotation.x, rotation.y, rotation.z );
            y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ dither = %d ]", options.dither_mode );
            if ( console.open) y += draw_string( width, height, cells, 0, y, width, false, TEXT_COLOR, "[ con.cursor = %d ] [ con.seek = %d ] [ con.scroll = %d ]", console.cursor, console.seek, console.scroll );
        }

        // Logs
        if ( options.show_logs || console.open ) {
	        int y = height-1 - ( console.open ? CONSOLE_LOG_PADDING_BOTTOM_OPEN : CONSOLE_LOG_PADDING_BOTTOM );
	        int max_x = console.open ? CONSOLE_LOG_WIDTH_OPEN : CONSOLE_LOG_WIDTH;
	        if ( max_x > width - CONSOLE_PADDING_LEFT - CONSOLE_PADDING_RIGHT ) max_x = width - CONSOLE_PADDING_LEFT - CONSOLE_PADDING_RIGHT;
	        int top = y - ( console.open ? CONSOLE_VISIBLE_LOGS_OPEN : CONSOLE_VISIBLE_LOGS );

	        for ( int i = console.scroll; i <= CONSOLE_LOGS_HISTORY + console.scroll; i++ ) {
	            if ( *console.logs[ i ] == '\0' )
	                break;

	            y -= draw_string( width, height, NULL, CONSOLE_PADDING_LEFT, y, max_x, true, TEXT_COLOR, console.logs[ i ] );

	            if ( y < top || y < 0 )
	                break;

	            draw_string( width, height, cells, CONSOLE_PADDING_LEFT, y, max_x, true, TEXT_COLOR, console.logs[ i ] );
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

            draw_string( width, height, cells, CONSOLE_PADDING_LEFT, height-1 - CONSOLE_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, TEXT_COLOR, "%s %s", console.seek == 0 ? ">" : "~" , text );
            if ( (int)( console.cursor_time * 2 ) % 2 == 0 )
                draw_char( width, height, cells, cursor + CONSOLE_PADDING_LEFT - 1, height-1 - CONSOLE_PADDING_BOTTOM, TEXT_COLOR, '_' );

            if ( console.seek == 0 ) {
                const char* suggestion = suggest_command( console.commands[ 0 ], console.cursor );
                if ( *suggestion != '\0' )
                    draw_string( width, height, cells, CONSOLE_PADDING_LEFT + 2, height-1 - CONSOLE_SUGGESTION_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, TEXT_COLOR, "*%s", suggestion );
            }
        }

        char* out = malloc( height * width * 50 );

        int last_color = -1;
        size_t n = 0;
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                cell cell = cells[y][x];

                if ( cell.c != ' ' && cell.color != last_color ) {
                    n += sprintf( out + n, "\x1b[38;5;%dm", cell.color );
                    last_color = cell.color;
                }

                out[ n++ ] = cell.c;
            }
        }

        write( STDOUT_FILENO, out, n );

        free( frame_buffer );
        free( cells );
        free( out );
    }
}
