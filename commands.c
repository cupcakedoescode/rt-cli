#include <string.h>   // strcmp()
#include <stdio.h>    // sscanf)()
#include <math.h>     // fmin() / fmax
#include <stdlib.h>   // abs()

#include "commands.h"
#include "console.h"

#define MIN_FOV 10.0
#define MAX_FOV 170.0

#define COMMAND_PREFIX '$'

enum {
    TOGGLE_DEBUG,
    TOGGLE_DITHER,
    CHANGE_FOV,
    CLEAR,
    TERMINATE,

    NUM_COMMANDS
};

const char* cmds[] = {
    [ TOGGLE_DEBUG ] = "debug",
    [ TOGGLE_DITHER ] = "dither",
    [ CHANGE_FOV ] = "fov %f",
    [ CLEAR ] = "clear",
    [ TERMINATE ] = "exit",
};

void read_command( const char* command, struct options* options, struct console* console ) {
    if ( *command != COMMAND_PREFIX )
        return;

    command++;

    if ( !strcmp( command, cmds[ TOGGLE_DEBUG ] ) ) {
        options->show_debug = !options->show_debug;

        if ( options->show_debug )
            console_log( console, "!enabled debug mode" );
        else
            console_log( console, "!disabled debug mode" );
    }
    else if ( !strcmp( command, cmds[ TOGGLE_DITHER ] ) ) {
        options->enable_dither = !options->enable_dither;

        if ( options->enable_dither )
            console_log( console, "!enabled dithering" );
        else
            console_log( console, "!disabled dithering" );
    }
    else if ( sscanf( command, cmds[ CHANGE_FOV ], &options->fov ) == 1 ) {
        options->fov = fminf( fmaxf( MIN_FOV, options->fov ), MAX_FOV );
        console_log(console, "!changed fov to %.1f", options->fov);
    }
    else if ( !strcmp( command, cmds[ CLEAR ] ) ) {
        memset( console->logs, 0, CONSOLE_LOGS_HISTORY * CONSOLE_MAX_LINE );
    }
    else if ( !strcmp( command, cmds[ TERMINATE ] ) ) {
        options->is_running = false;

        console_log( console, "!connection terminated" );
    }
    else {
        console_log(console, "!invalid or incomplete command");
    }
}

const char* suggest_command( const char* console ) {
    if ( *console != COMMAND_PREFIX || console[1] == '\0' )
        return "";

    for ( int i = 0; i < NUM_COMMANDS; i++ )
        if ( strstr( cmds[ i ], console + 1 ) )
            if ( strcmp( cmds[ i ], console + 1 ) )
                return cmds[ i ];
            else
                return "";

    return "";
}
