#ifndef OPT_H
#define OPT_H

#include "console.h"

struct options {
    bool show_debug;
    bool enable_dither;
    bool is_running;
    float fov;
};

void options_command( char* command, struct options* options, struct console* console );

#endif
