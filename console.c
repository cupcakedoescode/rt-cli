#include <string.h>
#include <stdio.h>
#include "console.h"

#define WRITABLE_MIN 32  // ' '
#define WRITABLE_MAX 126 // '}'

static void trim_string( char* str ) {
    int start = 0;
    while ( str[ start ] == ' ' )
        start++;

    int end = strlen( str );
    while ( end > start && str[ end - 1 ] == ' ' )
        end--;

    memmove( str, str + start, end - start );
    str[end - start] = '\0';
}

void console_command( struct console* console, const char* in ) {
    for( int i = CONSOLE_COMMANDS_HISTORY; i > 1; i-- )
        strcpy( console->commands[i], console->commands[i-1] );

    strcpy( console->commands[1], in );
}

void console_log( struct console* console, const char* in, ... ) {
    // extra arguments
    va_list args;
    va_start( args, in );

    char str[ CONSOLE_MAX_LINE ]; // max possible size
    vsnprintf( str, CONSOLE_MAX_LINE, in, args );

    for( int i = CONSOLE_LOGS_HISTORY - 1; i > 0; i-- )
        strcpy( console->logs[i], console->logs[i-1] );

    strcpy( console->logs[0], str );
    console->log_count++;

    va_end( args );
}

bool console_update( struct console* console, const char* key, const double delta_time ) {
    if ( *key == '\0' ) { // no key is being pressed!
        console->cursor_time += delta_time;
        return false;
    }

    console->cursor_time = 0;

    // not up or down arrow = save history
    if ( strcmp( key, "\x1b[A" ) && strcmp( key, "\x1b[B" ) && console->seek != 0 ) {
        memset( console->commands[ 0 ], '\0', strlen( console->commands[0] ) );
        strcpy( console->commands[ 0 ], console->commands[ console->seek ] );
        console->seek = 0;
        console->cursor = strlen( console->commands[0] );
    }

    const int l = strlen( console->commands[0] );

    if ( !strcmp( key, "\x1b" ) ) { // esc
        console->open = false;

        memset(console->commands[0], '\0', l );
        console->cursor = 0;
    }
    else if ( !strcmp( key, "\n" ) ) { // return
        console->open = false;

        if ( *console->commands[0] != '\0' ) {
            trim_string( console->commands[0] );

            console_log( console, "~ %s", console->commands[0] );
            console_command( console, console->commands[0] );

            memset( console->commands[0], '\0', l );
            console->cursor = 0;

            return true;
        }
    }
    else if ( !strcmp( key, "\x1b[5~" ) ) { // pg up
        if ( console->scroll < console->log_count - 1 )
            console->scroll++;
    }
    else if ( !strcmp( key, "\x1b[6~" ) ) { // pg down
        if ( console->scroll > 0 )
            console->scroll--;
    }
    else if ( !strcmp( key, "\x1b[D" ) ) { // left arrow
        if ( console->cursor > 0 )
            console->cursor--;
    }
    else if ( !strcmp( key, "\x1b[C" ) ) { // right arrow
        if ( console->cursor < l )
            console->cursor++;
    }
    else if ( !strcmp( key, "\x1b[1;5D" ) ) { // ctrl + left
        if ( console->cursor != 0 ) {
            const int c = console->cursor;
            console->cursor--;

            // loop until you find a character
            while ( console->commands[0][ console->cursor ] == ' ' && console->cursor > 0 ) {
                console->cursor--;
            }

            // loop until you find a space
            while ( console->commands[0][ console->cursor ] != ' ' && console->cursor > 0 ) {
                console->cursor--;
            }

            // advance 1 character so its right at the start of a word
            if ( console->commands[0][ console->cursor ] == ' ' && console->commands[0][ console->cursor + 1 ] != ' ' && console->cursor != c-1  )
                console->cursor++;
        }
    }
    else if ( !strcmp( key, "\x1b[1;5C" ) ) { // ctrl + right
        if ( console->cursor != l ) {
            console->cursor++;

            // loop until you find a character
            while ( console->commands[0][ console->cursor ] == ' ' && console->cursor < l ) {
                console->cursor++;
            }

            // loop until you find a space
            while ( console->commands[0][ console->cursor ] != ' ' && console->cursor < l ) {
                console->cursor++;
            }
        }
    }
    else if ( !strcmp( key, "\x01" ) ) { // ctrl + a
        console->cursor = 0;
    }
    else if ( !strcmp( key, "\x05" ) ) { // ctrl + e
        console->cursor = l;
    }
    else if ( !strcmp( key, "\x1b[A" ) ) { // up arrow
        bool found = false;

        int i = console->seek + 1;
        while ( i < CONSOLE_COMMANDS_HISTORY + 1 && !found ) {
            if ( strstr( console->commands[i], console->commands[0] ) && strcmp( console->commands[i], console->commands[console->seek] ) && *console->commands[i] != '\0' )
                found = true;
            else
                i++;
        }

        if ( found )
            console->seek = i;
    }
    else if ( !strcmp( key, "\x1b[B" ) ) { // down arrow
        bool found = false;

        int i = console->seek - 1;
        while ( i >= 0 && !found ) {
            if ( strstr( console->commands[i], console->commands[0] ) && strcmp( console->commands[i], console->commands[console->seek] ) && *console->commands[i] != '\0' )
                found = true;
            else
                i--;
        }

        if ( found )
            console->seek = i;
        else {
            console->seek = 0;
        }
    }
    else if ( !strcmp( key, "\x7f" ) ) { // backspace
        if ( console->cursor != 0 ) {
            for( int i = console->cursor; i < l; i++ )
                console->commands[0][ i - 1 ] = console->commands[0][ i ];

            console->commands[0][ l - 1 ] = 0;
            console->cursor--;
        }
    }
    else if ( !strcmp( key, "\x1b[3~" ) ) { // del
        if ( console->cursor != l ) {
            for( int i = console->cursor; i < l - 1; i++ )
                console->commands[0][ i ] = console->commands[0][ i+1 ];

            console->commands[0][ l - 1 ] = 0;
        }
    }
    else if ( !strcmp( key, "\x8" ) ) { // ctrl + backspace
        if ( console->cursor > 0 ) {
            const int c = console->cursor;
            int r = 1;
            console->cursor--;

            // loop until you find a character
            while ( ( console->commands[0][ console->cursor ] == ' ' || console->commands[0][ console->cursor ] == 0 ) && console->cursor > 0 ) {
                console->cursor--;
                r++;
            }

            // loop until you find a space
            while ( console->commands[0][ console->cursor ] != ' ' && console->cursor > 0 ) {
                console->cursor--;
                r++;
            }

            if ( console->commands[0][ console->cursor ] == ' ' && console->commands[0][ console->cursor + 1 ] != ' ' && console->cursor != c-1  ) {
                console->cursor++;
                r--;
            }

            // pull everything in front of the cursor by r characters
            for( int i = console->cursor; i < l - r; i++ )
                console->commands[0][ i ] = console->commands[0][ i + r ];

            // remove the last r characters
            for( int i = l - 1; i >= l - r; i-- )
                console->commands[0][ i ] = 0;
        }
    }
    else if ( !strcmp( key, "\x1b[3;5~" ) ) { // ctrl + del
        int r = 0;

        // loop until you find a character
        while ( console->commands[0][ console->cursor + r ] == ' ' && console->cursor + r < l ) {
            r++;
        }

        // loop until you find a space
        while ( console->commands[0][ console->cursor + r ] != ' ' && console->cursor + r < l ) {
            r++;
        }

        // loop until you find a character
        while ( console->commands[0][ console->cursor + r ] == ' ' && console->cursor + r < l ) {
            r++;
        }

        // pull stuff ahead of cursor
        for( int i = console->cursor; i < l - r; i++ )
            console->commands[0][ i ] = console->commands[0][ i + r ];

        // remove last characters
        for( int i = l - r; i < l; i++ )
            console->commands[0][ i ] = 0;
    }
    else if ( *key >= WRITABLE_MIN && *key <= WRITABLE_MAX  ) {
        if ( l < CONSOLE_MAX_LINE - 1 ) { // 1 for '\0'
            for( int i = l; i >= console->cursor + 1; i-- )
                console->commands[0][i] = console->commands[0][ i-1 ];

            console->commands[0][ console->cursor++ ] = key[0];
        }
    }

    return false;
}
