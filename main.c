#include <math.h>      // sqrtf() / tanf()
#include <stdlib.h>    // exit()
#include <stdio.h>     // sprintf()
#include <time.h>      // clock_gettime()
#include <unistd.h>    // usleep()
#include <sys/ioctl.h> // dynamic window sizes
#include <string.h>    // memset()
#include <termios.h>   // "real time" input
#include <stdarg.h>    // for functions with infinite arguments!!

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

// DATA TYPES

typedef struct {
    double x, y, z;
} vec3;

typedef struct {
    vec3 point, normal;
    double distance;
} hit;

typedef struct {
    vec3 orig, dir;
    hit hit;
} ray;

typedef struct {
    vec3 center;
    double radius;
} sphere;

// DATATYPE HELPER FUNCTIONS

vec3 vec3_add ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x + b.x, a.y + b.y, a.z + b.z };
}

vec3 vec3_sub ( const vec3 a, const vec3 b ) {
    return (vec3) { a.x - b.x, a.y - b.y, a.z - b.z };
}

vec3 vec3_mult ( const vec3 a, const double b ) {
    return (vec3) { a.x * b, a.y * b, a.z * b };
}

vec3 vec3_div ( const vec3 a, const double b ) {
    return (vec3) { a.x / b, a.y / b, a.z / b };
}

double vec3_sqsize (const vec3 a) { // squared size
    return a.x*a.x + a.y*a.y + a.z*a.z;
}

double vec3_size (const vec3 a) {
    return sqrtf( a.x*a.x + a.y*a.y + a.z*a.z );
}

double vec3_dot ( const vec3 a, const vec3 b ) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

vec3 vec3_normalize ( const vec3 a ) {
    return vec3_div( a, vec3_size( a ) );
}

vec3 rotate_x(vec3 point, double ang) {
    return (vec3) {
        point.x,
        point.y * cos(ang) - point.z * sin(ang),
        point.z * cos(ang) + point.y * sin(ang)
    };
}

vec3 rotate_y(vec3 point, double ang) {
    return (vec3) {
        point.x * cos(ang) + point.z * sin(ang),
        point.y,
        point.z * cos(ang) - point.x * sin(ang)
    };
}

vec3 rotate_z(vec3 point, double ang) {
    return (vec3) {
        point.x * cos(ang) - point.y * sin(ang),
        point.y * cos(ang) + point.x * sin(ang),
        point.z
    };
}

bool quadratic_solve (const double a, const double b, const double c, double* x0, double* x1) {
    double discr = b*b - 4 * a*c;

    if ( discr < 0 )
        return false;

    if ( discr == 0 ) {
        *x0 = *x1 = -b / (2*a);
    }
    else {
        double q = ( b >= 0) ?
            (-b - sqrtf(discr)) / 2:
            (-b + sqrtf(discr)) / 2;

        *x0 = q / a; // TODO can divide by 0
        *x1 = c / q; // what

        if ( *x0 > *x1 ) {
            double tmp = *x0;
            *x0 = *x1;
            *x1 = tmp;
        }
    }

    return true;
}

bool ray_intersects_sphere ( ray* ray, const sphere object ) {
    vec3 L = vec3_sub( ray->orig, object.center );

    double a = vec3_dot( ray->dir, ray->dir ); // always = 1 if vector is normalized
    double b = 2 * vec3_dot( ray->dir, L );
    double c = vec3_dot( L, L ) - object.radius*object.radius;

    double x0, x1;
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

void draw_pixel ( char* frame_buffer, const int width, const int height, const int x, const int y, const char c ) {
    if ( x < 0 || x > width - 1 || y < 0 || y > height - 1 )
        return;

    frame_buffer[ width * y + x ] = c;
}

void draw_string ( char* frame_buffer, const int width, const int height, const int x, const int y, char* in, ... ) {
    // extra arguments
    va_list args;
    va_start(args, in);

    char str[width]; // max possible size
    vsprintf( str, in, args );

    if ( x < 0 || x > width - 1 || y < 0 || y > height - 1 )
        return;

    int px = x, py = y;
    for ( int i = 0; str[i] != '\0' && px < width && py < height; i++) {
        if ( str[i] == '\n' ) {
            py++;
            px = x;
        }
        else if ( str[i] == '\t' ) {
            px = ( px / 8 + 1 ) * 8;
        }
        else {
            frame_buffer[ width * py + px ] = str[i];
            px++;
        }
    }

    va_end(args);
}

// COPIED THIS FROM MY OTHER LIL PROJECT IDK

char getch( int* escape_sequence ) {
    struct termios new_attr;
    char c;

    // Get current terminal attributes
    tcgetattr(STDIN_FILENO, &new_attr);

    // Disable canonical mode and echo
    new_attr.c_lflag &= ~(ICANON | ECHO);  // ICANON = line buffering; ECHO = echo input
    new_attr.c_cc[VMIN] = 0;               // Read at least 1 character
    new_attr.c_cc[VTIME] = 0;              // No timeout

    // Apply new settings
    tcsetattr(STDIN_FILENO, TCSANOW, &new_attr);

    // Read 1 character
    read(STDIN_FILENO, &c, 1);

    if ( c == 27 ) // esc
        *escape_sequence = 3;
    else if ( *escape_sequence > 0 )
        *escape_sequence = *escape_sequence - 1;

    if ( *escape_sequence == 0 )
        return c;

    if ( *escape_sequence == 1 ) {
        if ( c <= 0 )
            return 27; // esc

        // these are made up!
        if ( c == 'A' )
            return -67;
        if ( c == 'B' )
            return -68;
        if ( c == 'C' )
            return -69;
        if ( c == 'D' )
            return -70;
    }

    return 0;
}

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

                if ( ray_intersects_sphere( &cam_ray, object ) ) {
                    ray bounce;
                    bounce.orig = vec3_add( cam_ray.hit.point, vec3_mult( cam_ray.hit.normal, RAY_PUSH_OUT ) );

                    vec3 light_dir = vec3_sub(light, bounce.orig);
                    double light_distance = vec3_size(light_dir);

                    bounce.dir = vec3_normalize( light_dir );

                    // Self shadow
                    if ( ray_intersects_sphere( &bounce, object ) && bounce.hit.distance < light_distance ) {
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
            draw_string( frame_buffer, width, height, 0, 1, "[ %.1f FOV ]", fov );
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
