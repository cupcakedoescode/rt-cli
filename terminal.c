#include "terminal.h"

void get_window_size ( int* width, int* height ) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row;
}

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
