#ifndef TERM_H
#define TERM_H

#include <unistd.h>    // STDIN/OUT_FILENO
#include <stdarg.h>    // for functions with infinite arguments!!
#include <stdio.h>     // vsprintf()
#include <sys/ioctl.h> // dynamic window sizes
#include <string.h>    // memset

#define KEY_MAX_SIZE 8
#define MAX_COLOR_SIZE 21
#define COLOR_FORMAT "\e[38;2;%d;%d;%dm%c"

void get_window_size( int* width, int* height );

void setup_input();

void getch( char* key, const int size );

void draw_char( const int width, const int height, char buffer[ height ][ width * MAX_COLOR_SIZE ], const int x, const int y, const char c, const int r, const int g, const int b );

// returns how many lines it drew
int draw_string( const int width, const int height, char buffer[ height ][ width * MAX_COLOR_SIZE ], const int x, const int y, const int max_x, const bool wrap_text, const int r, const int g, const int b, char* in, ... );

#endif
