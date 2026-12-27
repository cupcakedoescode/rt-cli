#ifndef TERM_H
#define TERM_H

#include <unistd.h>     // STDIN/OUT_FILENO
#include <stdarg.h>    // for functions with infinite arguments!!
#include <stdio.h>     // vsprintf()
#include <sys/ioctl.h> // dynamic window sizes
#include <termios.h>   // "real time" input

void get_window_size ( int* width, int* height );

char getch( int* escape_sequence );

void draw_pixel ( char* frame_buffer, const int width, const int height, const int x, const int y, const char c );

void draw_string ( char* frame_buffer, const int width, const int height, const int x, const int y, char* in, ... );

#endif
