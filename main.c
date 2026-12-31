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

// Rendering
#define DEG_TO_RAD( d ) ( (float)( (int)( d ) % 360 ) / 180 * M_PI )
#define RAD_TO_DEG( r ) ( (int)( (float)( r ) / M_PI * 180 ) % 360 )
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away
#define MIN_FRAMETIME 16.6 // ~60fps

#define NUM_SPHERES 10
#define SPHERE_DISPERSION_X 2
#define SPHERE_DISPERSION_Z 2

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

// Camera
#define FOV_SMOOTHING 6
#define MOVEMENT_SMOOTHING 7
#define ROTATION_SMOOTHING 3

#define CAMERA_JUMP_SPEED 10
#define CAMERA_GRAVITY_SPEED 22

#define CAMERA_MOVE_GRID 1

#define CAMERA_X_ROTATION_INC M_PI / 6
#define CAMERA_Y_ROTATION_INC M_PI / 4
#define CAMERA_X_ROTATION_MAX 2 * M_PI / 6
#define CAMERA_X_ROTATION_MIN -2 * M_PI / 6

color hsv_to_rgb( const int h, const int s, const int v ) {
    color rgb;
    unsigned char region, remainder, p, q, t;

    if (s == 0)
    {
        rgb.r = v;
        rgb.g = v;
        rgb.b = v;
        return rgb;
    }
    
    region = h / 43;
    remainder = (h - (region * 43)) * 6; 
    
    p = (v * (255 - s)) >> 8;
    q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;
    
    switch (region)
    {
        case 0:
            rgb.r = v; rgb.g = t; rgb.b = p;
            break;
        case 1:
            rgb.r = q; rgb.g = v; rgb.b = p;
            break;
        case 2:
            rgb.r = p; rgb.g = v; rgb.b = t;
            break;
        case 3:
            rgb.r = p; rgb.g = q; rgb.b = v;
            break;
        case 4:
            rgb.r = t; rgb.g = p; rgb.b = v;
            break;
        default:
            rgb.r = v; rgb.g = p; rgb.b = q;
            break;
    }
    
    return rgb;
}

struct camera {
	float y_speed;
    vec3 position;
    vec3 rotation;
};

void move_camera( struct camera* camera, char* key ) {
    vec3 forward = { 0, 0, 1 };
    forward = vec3_rotate_y( forward, camera->rotation.y );
    vec3 right = vec3_rotate_y( forward, M_PI / 2 );

    if ( !strcmp( key, "\e[A" ) ) { // up arrow
        camera->rotation.x = fmaxf( CAMERA_X_ROTATION_MIN, camera->rotation.x - CAMERA_X_ROTATION_INC );
    }
    else if ( !strcmp( key, "\e[B" ) ) { // down arrow
        camera->rotation.x = fminf( camera->rotation.x + CAMERA_X_ROTATION_INC, CAMERA_X_ROTATION_MAX );
    }
    else if ( !strcmp( key, "\e[C" ) ) { // right arrow
        camera->rotation.y += CAMERA_Y_ROTATION_INC;
    }
    else if ( !strcmp( key, "\e[D" ) ) { // left arrow
        camera->rotation.y -= CAMERA_Y_ROTATION_INC;
    }
    else if ( !strcmp( key, "w" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( forward, CAMERA_MOVE_GRID / cos( fmod( camera->rotation.y, M_PI/2 ) ) ) );
    }
    else if ( !strcmp( key, "s" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( forward, CAMERA_MOVE_GRID / cos( fmod( camera->rotation.y, M_PI/2 ) ) ) );
    }
    else if ( !strcmp( key, "a" ) ) {
        camera->position = vec3_sub( camera->position, vec3_mult( right, CAMERA_MOVE_GRID / cos( fmod( camera->rotation.y, M_PI/2 ) ) ) );
    }
    else if ( !strcmp( key, "d" ) ) {
        camera->position = vec3_add( camera->position, vec3_mult( right, CAMERA_MOVE_GRID / cos( fmod( camera->rotation.y, M_PI/2 ) ) ) );
    }
    else if ( !strcmp( key, " " ) ) {
    	if ( camera->position.y == 0 )
	        camera->y_speed = CAMERA_JUMP_SPEED;
    }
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
				-1.5,
				(float)rand() / RAND_MAX * 2 * SPHERE_DISPERSION_Z - SPHERE_DISPERSION_Z
	    	},
    		.radius = 0.2,
	    	.color = hsv_to_rgb( rand() % 255, 255, 255 )
    	};

    // Controllable
    struct options options = {
        .pause = false,
        .show_debug = false,
        .show_logs = true,
        .dither_mode = 2,
        .max_chars = 3,
        .is_running = true,
        .fov = 90,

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
        color frame_buffer[ height ][ width ] = { };

        // Time
        uptime += delta_time;
        gametime += game_delta_time;
        clock_gettime( CLOCK_MONOTONIC, &frame_start );

vec3 light = { SPHERE_DISPERSION_X * sin( gametime ), -0.5, SPHERE_DISPERSION_Z * cos( gametime ) };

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
        }

		// Apply movement
		camera.y_speed -= CAMERA_GRAVITY_SPEED * delta_time;
		camera.position.y = fmaxf( 0, camera.position.y + camera.y_speed * delta_time );
		cam_position.y = camera.position.y;

		fov = fov + ( ( options.fov - fov ) * delta_time * FOV_SMOOTHING );
		cam_position = vec3_add( cam_position, vec3_mult( vec3_sub( camera.position, cam_position ), delta_time * MOVEMENT_SMOOTHING ) );
		cam_rotation = vec3_add( cam_rotation, vec3_mult( vec3_sub( camera.rotation, cam_rotation ), delta_time * ROTATION_SMOOTHING ) );

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                if ( options.test_scene ) {
                    frame_buffer[ y ][ x ] = ( color ) { (float)x / width * 255, 0, 0 };
                    continue;
                }

                // Set angle
                float scale = tanf( DEG_TO_RAD( fov * 0.5 ) );

                float px = x / (float)width - 0.5;
                float py = y / (float)height - 0.5;

                float xAng = px * scale;
                float yAng = -py * scale * height / width * CHAR_RATIO;

                vec3 dir= { xAng, yAng, 1 };

                dir = vec3_rotate_x ( dir, cam_rotation.x );
                dir = vec3_rotate_y ( dir, cam_rotation.y );

                ray cam_ray = {
                    .orig = cam_position,
                    .dir = dir,
                    .hit = { } // return value
                };

                if ( trace_ray( &cam_ray, spheres, NUM_SPHERES ) ) {
                    ray bounce;
                    bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                    vec3 light_dir = vec3_sub(light, bounce.orig);
                    double light_distance = vec3_size(light_dir);

                    bounce.dir = vec3_normalize( light_dir );

                    // Self shadow
                    if ( trace_ray( &bounce, spheres, NUM_SPHERES ) && bounce.hit.distance < light_distance ) {
                        frame_buffer[ y ][ x ] = ( color ) { 10, 0, 0 };
                    }
                    // Direct Light
                    else {
                        double dot = fabs( vec3_dot( bounce.dir, cam_ray.hit.normal ) );
                        dot = fminf( dot, 1 );

//                        int p = dot * 255;

                        frame_buffer[ y ][ x ] = ( color ) { cam_ray.hit.color.r * dot, cam_ray.hit.color.g * dot, cam_ray.hit.color.b * dot };
                    }
                }
            }
        }

        // Post processing
        char(* out_buffer) [ width * MAX_COLOR_SIZE ] = calloc( height, width * MAX_COLOR_SIZE );
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                color p = frame_buffer[ y ][ x ];
                int brightness = ( p.r + p.g + p.b ) / 3;

                int c; // char to print for this pixel

                if ( !options.dither_mode ) {
                        c = brightness * options.max_chars / 255;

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

                    float step = (float)255 / ( options.max_chars - 1 );
                    float o = brightness + threshold * step;

                    c = o / 255 * ( options.max_chars - 1 );
                }

                if ( c < options.max_chars / 2 )
                    c = c * (float)( GRADIENT_LENGTH ) / options.max_chars;
                else
                    c = ( c + 1 ) * (float)( GRADIENT_LENGTH ) / options.max_chars - 1;

                draw_char( width, height, out_buffer, x, y, CHAR_GRADIENT[ c ], p.r, p.g, p.b );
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
            y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", fov, width, height, (float)width/height/CHAR_RATIO );
            y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
			vec3 rotation = { RAD_TO_DEG( cam_rotation.x ), RAD_TO_DEG( cam_rotation.y ), RAD_TO_DEG( cam_rotation.z ) };
            y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ cam pos %.1f %.1f %.1f ] [ cam dir %.0f %.0f %.0f ]", cam_position.x, cam_position.y, cam_position.z, rotation.x, rotation.y, rotation.z );
            y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ dither = %d ]", options.dither_mode );
            if ( console.open) y += draw_string( width, height, out_buffer, 0, y, width, false, 255, 255, 255, "[ con.cursor = %d ] [ con.seek = %d ] [ con.scroll = %d ]", console.cursor, console.seek, console.scroll );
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

	            y -= draw_string( width, height, NULL, CONSOLE_PADDING_LEFT, y, max_x, true, 255, 255, 255, console.logs[ i ] );

	            if ( y < top || y < 0 )
	                break;

	            draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT, y, max_x, true, 255, 255, 255, console.logs[ i ] );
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

            draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT, height-1 - CONSOLE_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, 255, 255, 255, "%s %s", console.seek == 0 ? ">" : "~" , text );
            if ( (int)( console.cursor_time * 2 ) % 2 == 0 )
                draw_char( width, height, out_buffer, cursor + CONSOLE_PADDING_LEFT - 1, height-1 - CONSOLE_PADDING_BOTTOM, '_', 255, 255, 255 );

            if ( console.seek == 0 ) {
                char command[ CONSOLE_MAX_LINE ];
                strcpy( command, console.commands[ 0 ] );
                command[ console.cursor ] = '\0';

                const char* suggestion = suggest_command( command );
                if ( *suggestion != '\0' )
                    draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT + 2, height-1 - CONSOLE_SUGGESTION_PADDING_BOTTOM, width - CONSOLE_PADDING_RIGHT, false, 255, 255, 255, "*%s", suggestion );
            }
        }

        write( STDOUT_FILENO, out_buffer, width * height * MAX_COLOR_SIZE );
        free( out_buffer );
    }
}
