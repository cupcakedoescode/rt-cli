#ifndef CMD_H
#define CMD_H

#include "console.h" // struct console

struct options {
    bool pause;
    bool show_debug;
    bool show_logs;
    bool is_running;
    int shading_level;
    int dither_mode;
    int max_chars;
    float fov;

    bool test_scene;
};

void read_command( const char* command, struct options* options, struct console* console );

char* suggest_command( char* console, int cursor );

#endif
