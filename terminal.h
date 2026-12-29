#ifndef TERM_H
#define TERM_H

#include <unistd.h>    // STDIN/OUT_FILENO
#include <stdarg.h>    // for functions with infinite arguments!!
#include <stdio.h>     // vsprintf()
#include <sys/ioctl.h> // dynamic window sizes
#include <string.h>    // memset

#define KEY_MAX_SIZE 8

void get_window_size ( int* width, int* height );

void setup_input();

void getch( char* key, const int size );

// returns how many lines it drew
int draw_string ( const int width, const int height, char buffer[ height ][ width ], const int x, const int y, const int max_x, bool wrap_text, char* in, ... );

#endif
