#ifndef TERM_H
#define TERM_H

#include <unistd.h>    // STDIN/OUT_FILENO
#include <stdarg.h>    // for functions with infinite arguments!!
#include <stdio.h>     // vsprintf()
#include <sys/ioctl.h> // dynamic window sizes
#include <termios.h>   // "real time" input
#include <string.h>    // memset

#define KEY_MAX_SIZE 8

void get_window_size ( int* width, int* height );

void setup_input();

void getch( char* key, int size );

void draw_pixel ( char* frame_buffer, const int width, const int height, const int x, const int y, const char c );

// returns how many lines it drew
int draw_string ( char* frame_buffer, const int width, const int height, const int x, const int y, const int max_x, bool wrap_text, char* in, ... );

void stamp_buffer ( char* dest_buffer, const int width, const int height, const int x, const int y, const int chars, const char* in_buffer );

#endif
