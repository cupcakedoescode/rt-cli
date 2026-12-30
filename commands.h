#ifndef CMD_H
#define CMD_H

#include "console.h"

#define CHAR_RATIO 2.2
#define BG_CHAR ' '
//#define CHAR_GRADIENT " .:/?k38#"
//#define CHAR_GRADIENT " .-<l\%VUW#"
#define CHAR_GRADIENT ".;!l\%38#"
#define GRADIENT_LENGTH 8

struct options {
    bool show_debug;
    int dither;
    int chars;
    bool is_running;
    float fov;
};

void read_command( const char* command, struct options* options, struct console* console );

char* suggest_command( char* console );

#endif
