#ifndef CON_H
#define CON_H

#define CONSOLE_LOGS_HISTORY 100
#define CONSOLE_MAX_LINE 256

struct console {
    char logs[CONSOLE_LOGS_HISTORY + 1][CONSOLE_MAX_LINE];
    int cursor, seek;
    double cursor_time;
    bool open;
};

bool console_update( struct console* console, const char* key, const double delta_time );

#endif
