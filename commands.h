#ifndef CMD_H
#define CMD_H

#include "console.h"

struct options {
    bool show_debug;
    bool enable_dither;
    bool is_running;
    float fov;
};

void command( char* command, struct options* options, struct console* console );

#endif
