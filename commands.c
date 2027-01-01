#include <string.h>   // strcmp() / strcat()
#include <stdio.h>    // sscanf()
#include <math.h>     // fmin() / fmax
#include <stdlib.h>   // abs()

#include "commands.h"
#include "console.h"  // console_log()
#include "style.h"    // GRADIENT_LENGTH

#define COMMAND_PREFIX '$'
#define HELP_FORMAT " > $%s - %s\n"
#define HELP_FORMAT_LAST " > $%s - %s"

#define TODO_FORMAT " > %s,\n"
#define TODO_FORMAT_LAST " > %s"
char* STUFF_TODO[] = {
	"help <command> support",
    "polygon-ray intersection",
	"better upscaling",
    "replace command responses with constant variables",
	"make command suggestions show available options for the command ($shade NONE, SELF, FULL)",
    "accept command suggestions",
    "commands with optional arguments",
    "set minimum terminal size",
    "save settings to settings.json",
    "add a python script to auto-select characters?",
    NULL
};

#define MIN_FOV 10.0
#define MAX_FOV 170.0
#define MAX_DITHER 3

struct command {
    char* command;
    char* suggestion;
    char* description;
};

enum {
    HELP,
    TOGGLE_PAUSE,
    TOGGLE_DEBUG,
    TOGGLE_LOGS,
    TOGGLE_TEST,
    SET_SHADING,
    SET_DITHER,
    SET_CHARS,
    SET_SCALE,
    SET_FOV,
    SET_AMBIENT_LIGHT,
    CLEAR_LOGS,
    TERMINATE,
    TODO,

    NUM_COMMANDS
};

static struct command commands[] = {
    [ HELP ] = { "help", "help", "provides (very helpful) descriptions for the commands" },
    [ TOGGLE_PAUSE ] = { "pause", "pause [on/true/0/no]", "stops updating gametime" },
    [ TOGGLE_DEBUG ] = { "debug", "debug [on/true/0/no]", "toggles [sets] the debug menu" },
    [ TOGGLE_LOGS ] = { "logs", "logs [on/true/0/no]", "toggles [sets] showing the console logs when it is not open" },
    [ TOGGLE_TEST ] = { "test", "test [on/true/0/no]", "toggles [sets] the test scene" },
    [ SET_SHADING ] = { "shade %d", "shade <int>", "sets the shading level (none/self/full)" },
    [ SET_DITHER ] = { "dither %d", "dither <int>", "set the bayer dithering matrix size (2^n, 0 <= n <= 3)" },
    [ SET_CHARS ] = { "chars %d", "chars <int>", "sets the available character (brightness) count for the image" },
    [ SET_SCALE ] = { "scale %d", "scale <int>", "sets the (square of the) amount of pixels per ray" },
    [ SET_FOV ] = { "fov %f", "fov <float>", "changes fov to the given value (between 10 and 170), in degrees" },
    [ SET_AMBIENT_LIGHT ] = { "light %f", "light <float>", "sets the ambient light level (between 0 and 1)" },
    [ CLEAR_LOGS ] = { "clear", "clear", "clears the logs from the console (but not the commands)" },
    [ TERMINATE ] = { "exit", "exit", "stops the execution of the program" },
    [ TODO ] = { "todo", "todo", "i have shit to do dont i?" }
};

void read_command( const char* command, struct options* options, struct console* console ) {
    if ( *command != COMMAND_PREFIX )
        return;

    command++;
    if ( !strcmp( command, commands[ HELP ].command ) ) {
        for ( int i = 0; i < NUM_COMMANDS - 1; i++ )
            console_log( console, HELP_FORMAT, commands[ i ].suggestion, commands[ i ].description );

        console_log( console, HELP_FORMAT_LAST, commands[ NUM_COMMANDS - 1 ].suggestion, commands[ NUM_COMMANDS - 1 ].description );
    }
    else if ( !strcmp( command, commands[ TOGGLE_PAUSE ].command ) ) {
        options->pause = !options->pause;

        if ( options->pause )
            console_log( console, "!paused gametime" );
        else
            console_log( console, "!continued gametime" );
    }
    else if ( !strcmp( command, commands[ TOGGLE_DEBUG ].command ) ) {
        options->show_debug = !options->show_debug;

        if ( options->show_debug )
            console_log( console, "!enabled debug mode" );
        else
            console_log( console, "!disabled debug mode" );
    }
    else if ( !strcmp( command, commands[ TOGGLE_LOGS ].command ) ) {
        options->show_logs = !options->show_logs;

        if ( options->show_logs )
            console_log( console, "!showing console logs" );
        else
            console_log( console, "!hid the console logs" );
    }
    else if ( !strcmp( command, commands[ TOGGLE_TEST ].command ) ) {
        options->test_scene = !options->test_scene;

        if ( options->test_scene )
            console_log( console, "!enabled test scene" );
        else
            console_log( console, "!disabled test scene" );
    }
    else if ( sscanf( command, commands[ SET_SHADING ].command, &options->shading_level ) == 1 ) {
        if ( options->shading_level < NO_SHADING )
            options->shading_level = NO_SHADING;
        else if ( options->shading_level > FULL_SHADING )
            options->shading_level = FULL_SHADING;

        if ( options->shading_level == 0 )
            console_log( console, "!shading disabled" );
        else if ( options->shading_level == 1 )
            console_log( console, "!using self shadows only" );
        else
            console_log( console, "!full shading enabled" );
    }
    else if ( sscanf( command, commands[ SET_DITHER ].command, &options->dither_mode ) == 1 ) {
        if ( options->dither_mode < 0 )
            options->dither_mode = 0;
        else if ( options->dither_mode > MAX_DITHER )
            options->dither_mode = MAX_DITHER;

        if ( options->dither_mode )
            console_log( console, "!using %dx%d bayer matrix", (int)pow( 2, options->dither_mode ), (int)pow( 2, options->dither_mode ) );
        else
            console_log( console, "!disabled dithering" );
    }
    else if ( sscanf( command, commands[ SET_CHARS ].command, &options->max_chars ) == 1 ) {
        if ( options->max_chars < 2 )
            options->max_chars = 2;
        else if ( options->max_chars > GRADIENT_LENGTH )
            options->max_chars = GRADIENT_LENGTH;

        console_log( console, "!using %d characters", options->max_chars );
    }
    else if ( sscanf( command, commands[ SET_SCALE ].command, &options->scale ) == 1 ) {
        if ( options->scale < 1 )
            options->scale = 1;

        console_log( console, "!using %d pixels per ray", options->scale*options->scale );
    }
    else if ( sscanf( command, commands[ SET_FOV ].command, &options->fov ) == 1 ) {
        options->fov = fminf( fmaxf( MIN_FOV, options->fov ), MAX_FOV );
        console_log(console, "!changed fov to %.1f", options->fov);
    }
    else if ( sscanf( command, commands[ SET_AMBIENT_LIGHT ].command, &options->ambient_light ) == 1 ) {
        options->ambient_light = fminf( fmaxf( 0.0, options->ambient_light ), 1.0 );
        console_log(console, "!ambient light set to %.1f", options->ambient_light);
    }
    else if ( !strcmp( command, commands[ CLEAR_LOGS ].command ) ) {
        memset( console->logs, 0, CONSOLE_LOGS_HISTORY * CONSOLE_MAX_LINE );
        console->log_count = 0;
    }
    else if ( !strcmp( command, commands[ TERMINATE ].command ) ) {
        options->is_running = false;

        console_log( console, "!connection terminated" );
    }
    else if ( !strcmp( command, commands[ TODO ].command ) ) {
        int i = 0;
        while ( STUFF_TODO[ i + 1 ] != NULL ) {
            console_log( console, TODO_FORMAT, STUFF_TODO[ i ] );
            i++;
        }

        console_log( console, TODO_FORMAT_LAST, STUFF_TODO[ i ] );
    }
    else {
        console_log(console, "!invalid or incomplete command");
    }
}

char* suggest_command( char* console, int cursor ) {
    if ( *console != COMMAND_PREFIX || console[1] == '\0' )
        return "";

    for ( int i = 0; i < NUM_COMMANDS; i++ ) {
        int l = strcspn( commands[ i ].command, " " );

        if ( cursor - 1 < l )
            l = cursor - 1;
        else if ( l != (int)strcspn( console + 1, " " ) )
            continue;

        if ( !strncmp( console + 1, commands[i].command, l ) )
            return commands[ i ].suggestion;
    }

    return "";
}
