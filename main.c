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

// Rendering
#define DEG_TO_RAD(d) ((float) d / 180 * M_PI)
#define RAY_PUSH_OUT 1e-7  // very small value that still works from over 10k units away
#define MIN_FRAMETIME 16.6 // ~60fps

#define B2( i ) ( (i + 0.5) / 4 )
#define B4( i ) ( (i + 0.5) / 16 )
#define B8( i ) ( (i + 0.5) / 64 )
#define B16( i ) ( (i + 0.5) / 256 )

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

static const float bayer16[16][16] = {
    { B16( 0 ),   B16( 128 ), B16( 32 ),  B16( 160 ), B16( 8 ),   B16( 136 ), B16( 40 ),  B16( 168 ), B16( 2 ),   B16( 130 ), B16( 34 ),  B16( 162 ), B16( 10 ),  B16( 138 ), B16( 42 ),  B16( 170 ) },
    { B16( 192 ), B16( 64 ),  B16( 224 ), B16( 96 ),  B16( 200 ), B16( 72 ),  B16( 232 ), B16( 104 ), B16( 194 ), B16( 66 ),  B16( 226 ), B16( 98 ),  B16( 202 ), B16( 74 ),  B16( 234 ), B16( 106 ) },
    { B16( 48 ),  B16( 176 ), B16( 16 ),  B16( 144 ), B16( 56 ),  B16( 184 ), B16( 24 ),  B16( 152 ), B16( 50 ),  B16( 178 ), B16( 18 ),  B16( 146 ), B16( 58 ),  B16( 186 ), B16( 26 ),  B16( 154 ) },
    { B16( 240 ), B16( 112 ), B16( 208 ), B16( 80 ),  B16( 248 ), B16( 120 ), B16( 216 ), B16( 88 ),  B16( 242 ), B16( 114 ), B16( 210 ), B16( 82 ),  B16( 250 ), B16( 122 ), B16( 218 ), B16( 90 ) },
    { B16( 12 ),  B16( 140 ), B16( 44 ),  B16( 172 ), B16( 4 ),   B16( 132 ), B16( 36 ),  B16( 164 ), B16( 14 ),  B16( 142 ), B16( 46 ),  B16( 174 ), B16( 6 ),   B16( 134 ), B16( 38 ),  B16( 166 ) },
    { B16( 204 ), B16( 76 ),  B16( 236 ), B16( 108 ), B16( 196 ), B16( 68 ),  B16( 228 ), B16( 100 ), B16( 206 ), B16( 78 ),  B16( 238 ), B16( 110 ), B16( 198 ), B16( 70 ),  B16( 230 ), B16( 102 ) },
    { B16( 60 ),  B16( 188 ), B16( 28 ),  B16( 156 ), B16( 52 ),  B16( 180 ), B16( 20 ),  B16( 148 ), B16( 62 ),  B16( 190 ), B16( 30 ),  B16( 158 ), B16( 54 ),  B16( 182 ), B16( 22 ),  B16( 150 ) },
    { B16( 252 ), B16( 124 ), B16( 220 ), B16( 92 ),  B16( 244 ), B16( 116 ), B16( 212 ), B16( 84 ),  B16( 254 ), B16( 126 ), B16( 222 ), B16( 94 ),  B16( 246 ), B16( 118 ), B16( 214 ), B16( 86 ) },
    { B16( 3 ),   B16( 131 ), B16( 35 ),  B16( 163 ), B16( 11 ),  B16( 139 ), B16( 43 ),  B16( 171 ), B16( 1 ),   B16( 129 ), B16( 33 ),  B16( 161 ), B16( 9 ),   B16( 137 ), B16( 41 ),  B16( 169 ) },
    { B16( 195 ), B16( 67 ),  B16( 227 ), B16( 99 ),  B16( 203 ), B16( 75 ),  B16( 235 ), B16( 107 ), B16( 193 ), B16( 65 ),  B16( 225 ), B16( 97 ),  B16( 201 ), B16( 73 ),  B16( 233 ), B16( 105 ) },
    { B16( 51 ),  B16( 179 ), B16( 19 ),  B16( 147 ), B16( 59 ),  B16( 187 ), B16( 27 ),  B16( 155 ), B16( 49 ),  B16( 177 ), B16( 17 ),  B16( 145 ), B16( 57 ),  B16( 185 ), B16( 25 ),  B16( 153 ) },
    { B16( 243 ), B16( 115 ), B16( 211 ), B16( 83 ),  B16( 251 ), B16( 123 ), B16( 219 ), B16( 91 ),  B16( 241 ), B16( 113 ), B16( 209 ), B16( 81 ),  B16( 249 ), B16( 121 ), B16( 217 ), B16( 89 ) },
    { B16( 15 ),  B16( 143 ), B16( 47 ),  B16( 175 ), B16( 7 ),   B16( 135 ), B16( 39 ),  B16( 167 ), B16( 13 ),  B16( 141 ), B16( 45 ),  B16( 173 ), B16( 5 ),   B16( 133 ), B16( 37 ),  B16( 165 ) },
    { B16( 207 ), B16( 79 ),  B16( 239 ), B16( 111 ), B16( 199 ), B16( 71 ),  B16( 231 ), B16( 103 ), B16( 205 ), B16( 77 ),  B16( 237 ), B16( 109 ), B16( 197 ), B16( 69 ),  B16( 229 ), B16( 101 ) },
    { B16( 63 ),  B16( 191 ), B16( 31 ),  B16( 159 ), B16( 55 ),  B16( 183 ), B16( 23 ),  B16( 151 ), B16( 61 ),  B16( 189 ), B16( 29 ),  B16( 157 ), B16( 53 ),  B16( 181 ), B16( 21 ),  B16( 149 ) },
    { B16( 255 ), B16( 127 ), B16( 223 ), B16( 95 ),  B16( 247 ), B16( 119 ), B16( 215 ), B16( 87 ),  B16( 253 ), B16( 125 ), B16( 221 ), B16( 93 ),  B16( 245 ), B16( 117 ), B16( 213 ), B16( 85 ) }
};

// Console display
char* CONSOLE_WELCOME_MESSAGE[] = {
    "hi hi! welcome to my project :3c",
    "use WASD to move and the arrow keys to look around!!",
    "also tab to open the console and $help to see the available commands!!",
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

#define CONSOLE_LOG_WIDTH 55
#define CONSOLE_LOG_WIDTH_OPEN 100

#define CONSOLE_LOG_PADDING_BOTTOM 1
#define CONSOLE_LOG_PADDING_BOTTOM_OPEN 2

typedef struct {
    int r, g, b, a;
} color;

struct camera {
    vec3 position;
    vec3 rotation;
};

void move_camera( struct camera* camera, char* key ) {
    vec3 forward = { 0, 0, 1 };
    forward = vec3_rotate_y( forward, camera->rotation.y );
    vec3 right = vec3_rotate_y( forward, M_PI / 2 );
    forward = vec3_rotate_x( forward, camera->rotation.x );

    if ( !strcmp( key, "\x1b[A" ) ) { // up arrow
        camera->rotation.x -= M_PI / 8;
    }
    else if ( !strcmp( key, "\x1b[B" ) ) { // down arrow
        camera->rotation.x += M_PI / 8;
    }
    else if ( !strcmp( key, "\x1b[C" ) ) { // right arrow
        camera->rotation.y += M_PI / 8;
    }
    else if ( !strcmp( key, "\x1b[D" ) ) { // left arrow
        camera->rotation.y -= M_PI / 8;
    }
    else if ( !strcmp( key, "w" ) ) {
        camera->position = vec3_add( camera->position, forward );
    }
    else if ( !strcmp( key, "s" ) ) {
        camera->position = vec3_sub( camera->position, forward );
    }
    else if ( !strcmp( key, "a" ) ) {
        camera->position = vec3_sub( camera->position, right );
    }
    else if ( !strcmp( key, "d" ) ) {
        camera->position = vec3_add( camera->position, right );
    }
}

int main ( ) {
    setup_input();

    // Game stuffs
    struct timespec frame_start, current_time;
    double uptime = 0.0, delta_time = 0.0;
    double gametime = 0.0, game_delta_time = 0.0;
    int width, height;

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
        .position = { 0, 0.5, -10 },
        .rotation = { 0, DEG_TO_RAD(0), 0 }
    };

    // Debug
    char last_key[KEY_MAX_SIZE] = "";

    // Console
    struct console console = {
        .logs = {},
        .commands = {},
        .cursor = 0,
        .seek = 0,
        .scroll = 0,
        .cursor_time = 0.0,
        .open = false
    };

	for ( int i = 0; CONSOLE_WELCOME_MESSAGE[ i ] != NULL; i++ )
	    console_log( &console, CONSOLE_WELCOME_MESSAGE[ i ] );

    write( STDOUT_FILENO, "\x1b[2J", 5 ); // clear screen

    // Main loop
    while ( options.is_running ) {
        // clear screen but different
        write( STDOUT_FILENO, "\x1b[H", 4 );

        get_window_size( &width, &height );
        color frame_buffer[ height ][ width ] = {};

        // Time
        uptime += delta_time;
        gametime += game_delta_time;
        clock_gettime( CLOCK_MONOTONIC, &frame_start );

        // Objects
        sphere object = {
            { 2*cos( gametime * 2 ), fabs( sin( gametime * 5 ) ), 2*sin( gametime *2 ) },
            1
        };
        vec3 light = { -3, 3, -3 };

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

        // Per "pixel" (character) loop
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                if ( options.test_scene ) {
                    frame_buffer[ y ][ x ] = ( color ) { (float)x / width * 255, 0, 0, 255 };
                    continue;
                }

                // Set angle
                float scale = tanf( DEG_TO_RAD( options.fov * 0.5 ) );

                float px = x / (float)width - 0.5;
                float py = y / (float)height - 0.5;

                float xAng = px * scale;
                float yAng = -py * scale * height / width * CHAR_RATIO;

                vec3 dir= { xAng, yAng, 1 };

                dir = vec3_rotate_x ( dir, camera.rotation.x );
                dir = vec3_rotate_y ( dir, camera.rotation.y );

                ray cam_ray = {
                    .orig = camera.position,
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

                    if ( !options.dither_mode ) {
                            c = p.r * options.max_chars / 255;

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
                            case 3:
                                threshold = bayer8[ y % 8 ][ x % 8 ];
                            break;
                            default:
                                threshold = bayer16[ y % 16 ][ x % 16 ];
                            break;
                        }

                        float step = (float)255 / ( options.max_chars - 1 );
                        float o = p.r + threshold * step;

                        c = o / 255 * ( options.max_chars - 1 );
                    }

                    if ( c < options.max_chars / 2 )
                        c = c * (float)( GRADIENT_LENGTH ) / options.max_chars;
                    else
                        c = ( c + 1 ) * (float)( GRADIENT_LENGTH ) / options.max_chars - 1;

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
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ %dFPS / %.2fms / %.2fms ] [ uptime = %.2fs ]", (int)(1 / delta_time), delta_time * 1000, frame_time * 1000, uptime );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ %.1f FOV ] [ w = %d, h = %d] [ ratio = %.2f ]", options.fov, width, height, (float)width/height/CHAR_RATIO );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ key = \"%.2x%.2x%.2x%.2x%.2x%.2x\" ]", last_key[0], last_key[1], last_key[2], last_key[3], last_key[4], last_key[5] );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ cam pos %.1f %.1f %.1f ] [ cam dir %.1f %.1f %.1f ]", camera.position.x, camera.position.y, camera.position.z, camera.rotation.x, camera.rotation.y, camera.rotation.z );
            y += draw_string( width, height, out_buffer, 0, y, width, false, "[ dither = %d ]", options.dither_mode );
            if ( console.open) y += draw_string( width, height, out_buffer, 0, y, width, false, "[ con.cursor = %d ] [ con.seek = %d ] [ con.scroll = %d ]", console.cursor, console.seek, console.scroll );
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

	            y -= draw_string( width, height, NULL, CONSOLE_PADDING_LEFT, y, max_x, true, console.logs[ i ] );

	            if ( y < top || y < 0 )
	                break;

	            draw_string( width, height, out_buffer, CONSOLE_PADDING_LEFT, y, max_x, true, console.logs[ i ] );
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

        write( STDOUT_FILENO, out_buffer, width * height );
    }
}
