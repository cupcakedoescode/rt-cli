#include <signal.h>    // ignore signals
#include <termios.h>   // "real time" input

#include "terminal.h"

#define MAX_STRING_DRAW_SIZE 512

void get_window_size ( int* width, int* height ) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row;
}

void setup_input() {
    // Ignore signals
/*    sigset_t mask;
    sigfillset(&mask);
    sigprocmask(SIG_SETMASK, &mask, NULL);*/

    // Disable waiting until return & echo character input
    struct termios attr;
    tcgetattr( STDIN_FILENO, &attr );

    attr.c_lflag &= ~( ICANON | ECHO );  // ICANON = line buffering, ECHO = echo input
    attr.c_cc[ VMIN ] = 0; // min characters = 0

    tcsetattr( STDIN_FILENO, TCSANOW, &attr );

    write(1, "\e[?25l", 6); //hide cursor
}

void getch( char* key, const int size ) {
    memset( key, 0, size );
    read( STDIN_FILENO, key, 1 );

    if ( key[0] == 27 ) // reading an escape sequence
        read( STDIN_FILENO, key + 1, size - 1 );
}

void draw_char( const int width, const int height, cell buffer[ height ][ width ], const int x, const int y, const unsigned char color, const char c ) {
	if ( x >= 0 && x < width && y >= 0 && y < height )
        buffer[ y ][ x ] = (cell) { c, color };
}

// if buffer == NULL, simply returns how many lines it wouldve printed
int draw_string ( const int width, const int height, cell buffer[ height ][ width ], const int x, const int y, const int max_x, const bool wrap_text, const unsigned char color, char* in, ... ) {
    // extra arguments
    va_list args;
    va_start( args, in );

    char str[ MAX_STRING_DRAW_SIZE ];
    vsnprintf( str, MAX_STRING_DRAW_SIZE, in, args );

    int px = x, py = y;
    for ( int i = 0; str[ i ] != '\0'; i++) {
        if ( str[ i ] == '\n' || ( wrap_text && px >= max_x ) ) {
            py++;
	        px = x;

	        // skip leading spaces upon starting a new line without using \n
	        while ( str[ i ] == ' ' )
		        i++;

            if ( str[ i ] == '\n' )
                continue;
        }

        if ( str[ i ] == '\t' ) {
            px = ( px / 8 + 1 ) * 8;
        }
        else {
            if ( px < max_x && buffer != NULL )
				draw_char( width, height, buffer, px, py, color, str[ i ] );

            px++;
        }
    }

    va_end( args );
    return py - y + 1;
}
