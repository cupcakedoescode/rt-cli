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
    int scale;
    float fov;
    float ambient_light;

    bool test_scene;
};

enum {
	NO_SHADING,
	SELF_SHADOW,
	FULL_SHADING
};

void read_command( const char* command, struct options* options, struct console* console );

char* suggest_command( char* console, int cursor );

#endif
