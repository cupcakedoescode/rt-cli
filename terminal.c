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
}

void getch( char* key, const int size ) {
    memset( key, 0, size );
    read( STDIN_FILENO, key, 1 );

    if ( key[0] == 27 ) // reading an escape sequence
        read( STDIN_FILENO, key + 1, size - 1 );
}

void draw_char( const int width, const int height, char buffer[ height ][ width * MAX_COLOR_SIZE ], const int x, const int y, const char c, const int r, const int g, const int b ) {
    char str[ MAX_COLOR_SIZE ];
    snprintf( str, MAX_COLOR_SIZE, COLOR_FORMAT, r, g, b, c );

	if ( x >= 0 && x < width && y >= 0 && y < height )
		for ( int i = 0; i < MAX_COLOR_SIZE && str[ i ] != '\0'; i++ )
		    buffer[ y ][ x * MAX_COLOR_SIZE + i ] = str[ i ];
}

// if buffer == NULL, simply returns how many lines it wouldve printed
int draw_string ( const int width, const int height, char buffer[ height ][ width * MAX_COLOR_SIZE ], const int x, const int y, const int max_x, const bool wrap_text, const int r, const int g, const int b, char* in, ... ) {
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
				draw_char( width, height, buffer, px, py, str[ i ], r, g, b );

            px++;
        }
    }

    va_end( args );
    return py - y + 1;
}
