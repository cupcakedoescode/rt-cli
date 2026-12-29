#include <string.h>   // strcmp()
#include <stdio.h>    // sscanf)()
#include <math.h>     // fmin() / fmax

#include "options.h"
#include "console.h"

#define COMMAND_PREFIX '$'
#define TOGGLE_DEBUG "debug"
#define TOGGLE_DITHER "dither"
#define TERMINATE "exit"
#define CHANGE_FOV "fov %f"

void options_command( char* command, struct options* options, struct console* console ) {
    if ( *command != COMMAND_PREFIX )
        return;

    command++;

    if ( !strcmp( command, TOGGLE_DEBUG ) ) {
        options->show_debug = !options->show_debug;

        if ( options->show_debug )
            console_log( console, "!enabled debug mode" );
        else
            console_log( console, "!disabled debug mode" );
    }
    else if ( !strcmp( command, TOGGLE_DITHER ) ) {
        options->enable_dither = !options->enable_dither;

        if ( options->enable_dither )
            console_log( console, "!enabled dithering" );
        else
            console_log( console, "!disabled dithering" );
    }
    else if ( !strcmp( command, TERMINATE ) ) {
        options->is_running = false;

        console_log( console, "!connection terminated" );
    }
    else if ( sscanf( command, CHANGE_FOV, &options->fov ) == 1 ) {
        options->fov = fminf( fmaxf( 20, options->fov - 5 ), 165 );
        console_log(console, "!changed fov to %.1f", options->fov);
    }
    else {
        console_log(console, "!invalid command");
    }
}
