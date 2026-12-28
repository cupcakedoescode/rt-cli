#include "terminal.h"

void get_window_size ( int* width, int* height ) {
    struct winsize w;
    ioctl( STDOUT_FILENO, TIOCGWINSZ, &w );
    *width = w.ws_col;
    *height = w.ws_row;
}

void setup_input() {
    struct termios attr;
    tcgetattr(STDIN_FILENO, &attr);

    attr.c_lflag &= ~(ICANON | ECHO);  // ICANON = line buffering, ECHO = echo input
    attr.c_cc[VMIN] = 0; // min characters = 0

    tcsetattr(STDIN_FILENO, TCSANOW, &attr);
}

void getch( char* key, int size ) {
    memset( key, 0, size );
    read( STDIN_FILENO, key, size );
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

    char str[width*height]; // max possible size
    vsnprintf( str, width*height, in, args );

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
