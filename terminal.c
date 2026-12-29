#include <signal.h>    // ignore signals
#include <termios.h>   // "real time" input

#include "terminal.h"

void get_window_size ( int* width, int* height ) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row;
}

void setup_input() {
    // Ignore signals
    sigset_t mask;
    sigfillset(&mask);
    sigprocmask(SIG_SETMASK, &mask, NULL);

    // Disable waiting until return & echo character input
    struct termios attr;
    tcgetattr( STDIN_FILENO, &attr );

    attr.c_lflag &= ~( ICANON | ECHO );  // ICANON = line buffering, ECHO = echo input
    attr.c_cc[ VMIN ] = 0; // min characters = 0

    tcsetattr( STDIN_FILENO, TCSANOW, &attr );
}

void getch( char* key, const int size ) {
    memset( key, 0, size );
    read( STDIN_FILENO, key, 1 );

    if ( key[0] == 27 ) // reading an escape sequence
        read( STDIN_FILENO, key + 1, size - 1 );
}

void draw_char ( char* buffer, const int width, const int height, const int x, const int y, const char c ) {
    if ( x < 0 || x > width - 1 || y < 0 || y > height - 1 )
        return;

    buffer[ width * y + x ] = c;
}

// if buffer == NULL, simply returns how many lines it wouldve printed
int draw_string ( char* buffer, const int width, const int height, const int x, const int y, const int max_x, bool wrap_text, char* in, ... ) {
    // extra arguments
    va_list args;
    va_start( args, in );

    char str[ width*height ]; // max possible size
    vsnprintf( str, width*height, in, args );

    int px = x, py = y;
    for ( int i = 0; str[i] != '\0'; i++) {
        if ( str[i] == '\n' || ( wrap_text && px >= max_x ) ) {
            py++;
            px = x;
        }

        if ( str[i] == '\t' ) {
            px = ( px / 8 + 1 ) * 8;
        }
        else {
            if ( px < max_x && buffer != NULL )
                draw_char( buffer, width, height, px, py, str[i] );

            px++;
        }
    }

    va_end( args );
    return py - y + 1;
}

void stamp_buffer ( char* dest_buffer, const int width, const int height, const int x, const int y, const int chars, const char* in_buffer ) {
    for ( int i = 0; i < chars; i++)
        if ( in_buffer[i] != '\0' )
            draw_char( dest_buffer, width, height, x + i, y, in_buffer[i] );
}
