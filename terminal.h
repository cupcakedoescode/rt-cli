#ifndef TERM_H
#define TERM_H

#include <unistd.h>    // STDIN/OUT_FILENO
#include <stdarg.h>    // for functions with infinite arguments!!
#include <stdio.h>     // vsprintf()
#include <sys/ioctl.h> // dynamic window sizes
#include <string.h>    // memset

#define CHAR_RATIO 2.2
#define KEY_MAX_SIZE 8
#define COLOR_FORMAT "\e[38;5;%dm%c"
#define MAX_COLOR_SIZE 25

typedef struct {
    char c;
    unsigned char color;
} cell;

void get_window_size( int* width, int* height );

void setup_input();

void getch( char* key, const int size );

void draw_char( const int width, const int height, cell buffer[ height ][ width ], const int x, const int y, const unsigned char color, const char c );

// returns how many lines it drew
int draw_string( const int width, const int height, cell buffer[ height ][ width ], const int x, const int y, const int max_x, const bool wrap_text, const unsigned char color, char* in, ... );

#endif
