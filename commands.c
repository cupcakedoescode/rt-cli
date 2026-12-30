#include <string.h>   // strcmp() / strcat()
#include <stdio.h>    // sscanf()
#include <math.h>     // fmin() / fmax
#include <stdlib.h>   // abs()

#include "commands.h"
#include "console.h"

#define COMMAND_PREFIX '$'
#define HELP_FORMAT "  $%s - %s\n"
#define STUFF_TODO "scroll up/down on the console,\naccept command suggestionsn\ncommand to change number of characters in use\nsupport multiple-object ray intersection\npolygon-ray intersection\ncommands with optional arguments"

#define MIN_FOV 10.0
#define MAX_FOV 170.0

struct command {
    char* command;
    char* suggestion;
    char* description;
};

enum {
    HELP,
    TOGGLE_DEBUG,
    TOGGLE_DITHER,
    CHANGE_FOV,
    CLEAR,
    TERMINATE,
    TODO,

    NUM_COMMANDS
};

struct command commands[] = {
    [ HELP ] = { "help", "help", "provides (very helpful) descriptions for the commands" },
    [ TOGGLE_DEBUG ] = { "debug", "debug [on/true/0/no]", "toggles [sets] the debug menu" },
    [ TOGGLE_DITHER ] = { "dither", "dither [on/true/0/no]", "toggles [sets] bayer dithering on the rendered image" },
    [ CHANGE_FOV ] = { "fov %f", "fov <float>", "changes fov to the given value (between 10 and 170), in degrees" },
    [ CLEAR ] = { "clear", "clear", "clears the logs from the console (but not the commands)" },
    [ TERMINATE ] = { "exit", "exit", "stops the execution of the program" },
    [ TODO ] = { "todo", "todo...?", "i have shit to do dont i?" }
};

void read_command( const char* command, struct options* options, struct console* console ) {
    if ( *command != COMMAND_PREFIX )
        return;

    command++;
    if ( !strcmp( command, commands[ HELP ].command ) ) {
        for ( int i = 0; i < NUM_COMMANDS; i++ )
            console_log( console, HELP_FORMAT, commands[i].suggestion, commands[i].description );
    }
    else if ( !strcmp( command, commands[ TOGGLE_DEBUG ].command ) ) {
        options->show_debug = !options->show_debug;

        if ( options->show_debug )
            console_log( console, "!enabled debug mode" );
        else
            console_log( console, "!disabled debug mode" );
    }
    else if ( !strcmp( command, commands[ TOGGLE_DITHER ].command ) ) {
        options->dither = ( options->dither + 1 ) % 4;

        if ( options->dither )
            console_log( console, "!dithering mode %d", options->dither );
        else
            console_log( console, "!disabled dithering" );
    }
    else if ( sscanf( command, commands[ CHANGE_FOV ].command, &options->fov ) == 1 ) {
        options->fov = fminf( fmaxf( MIN_FOV, options->fov ), MAX_FOV );
        console_log(console, "!changed fov to %.1f", options->fov);
    }
    else if ( !strcmp( command, commands[ CLEAR ].command ) ) {
        memset( console->logs, 0, CONSOLE_LOGS_HISTORY * CONSOLE_MAX_LINE );
    }
    else if ( !strcmp( command, commands[ TERMINATE ].command ) ) {
        options->is_running = false;

        console_log( console, "!connection terminated" );
    }
    else if ( !strcmp( command, commands[ TODO ].command ) ) {
        console_log( console, STUFF_TODO );
    }
    else {
        console_log(console, "!invalid or incomplete command");
    }
}

char* suggest_command( char* console ) {
    if ( *console != COMMAND_PREFIX || console[1] == '\0' )
        return "";

    for ( int i = 0; i < NUM_COMMANDS; i++ )
        if ( sscanf( console + 1, commands[ i ].command ) != 0 ) {
            if ( strcmp( commands[ i ].command, console + 1 ) )
                return commands[ i ].suggestion;
            else
                return "";
        }

    return "";
}
