#ifndef CON_H
#define CON_H

#include <stdarg.h>    // for functions with infinite arguments!!

#define CONSOLE_COMMANDS_HISTORY 500
#define CONSOLE_LOGS_HISTORY 100
#define CONSOLE_MAX_LINE 256

struct console {
    char logs[CONSOLE_LOGS_HISTORY][CONSOLE_MAX_LINE];
    char commands[CONSOLE_COMMANDS_HISTORY + 1][CONSOLE_MAX_LINE];
    int cursor, seek, scroll;
    double cursor_time;
    bool open;
    int log_count;
};

void console_command( struct console*, const char* in );

void console_log( struct console*, const char* in, ... );

bool console_update( struct console* console, const char* key, const double delta_time );

#endif
