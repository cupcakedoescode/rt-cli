#ifndef CMD_H
#define CMD_H

#include "console.h"

#define CHAR_RATIO 2.2
#define BG_CHAR ' '
//#define CHAR_GRADIENT " .:/?k38#"
//#define CHAR_GRADIENT " .-<l\%VUW#"
//#define CHAR_GRADIENT ".;!l\%38#"
//#define CHAR_GRADIENT " . ; ! lt\%F3U8A#"
//#define CHAR_GRADIENT " .:,;\"*!/{l\%7hQA#"
//#define CHAR_GRADIENT " .';\"*!<ix=oX68#"
#define CHAR_GRADIENT " *xX#"
#define GRADIENT_LENGTH 5

struct options {
    bool pause;
    bool show_debug;
    bool show_logs;
    int dither_mode;
    int max_chars;
    bool is_running;
    float fov;

    bool test_scene;
};

void read_command( const char* command, struct options* options, struct console* console );

char* suggest_command( char* console );

#endif
