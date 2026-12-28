#include <string.h>
#include "console.h"

bool console_update( struct console* console, const char* key, const double delta_time ) {
    if ( *key == '\0' ) { // no key is being pressed!
        console->cursor_time += delta_time;
        return false;
    }

    console->cursor_time = 0;

    // not up or down arrow = save history
    if ( strcmp( key, "\x1b[A" ) && strcmp( key, "\x1b[B" ) && console->seek != 0 ) {
        memset( console->logs[ 0 ], '\0', strlen( console->logs[0] ) );
        strcpy( console->logs[ 0 ], console->logs[ console->seek ] );
        console->seek = 0;
        console->cursor = strlen( console->logs[0] );
    }

    const int l = strlen( console->logs[0] );

    if ( !strcmp( key, "\t" ) ) {
        console->open = false;
    }
    else if ( !strcmp( key, "\x1b" ) ) { // esc
        console->open = false;

        memset(console->logs[0], '\0', l );
        console->cursor = 0;
    }
    else if ( !strcmp( key, "\n" ) ) { // return
        console->open = false;

        if ( l != 0 ) { // strcmp( console->logs[0], "" )
            for( int i = CONSOLE_LOGS_HISTORY; i > 1; i-- )
                strcpy(console->logs[i], console->logs[i-1]);

            strcpy( console->logs[1], console->logs[0] );
            memset( console->logs[0], '\0', l );
            console->cursor = 0;

            return true;
        }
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
            while ( console->logs[0][ console->cursor ] == ' ' && console->cursor > 0 ) {
                console->cursor--;
            }

            // loop until you find a space
            while ( console->logs[0][ console->cursor ] != ' ' && console->cursor > 0 ) {
                console->cursor--;
            }

            // advance 1 character so its right at the start of a word
            if ( console->logs[0][ console->cursor ] == ' ' && console->logs[0][ console->cursor + 1 ] != ' ' && console->cursor != c-1  )
                console->cursor++;
        }
    }
    else if ( !strcmp( key, "\x1b[1;5C" ) ) { // ctrl + right
        if ( console->cursor != l ) {
            console->cursor++;

            // loop until you find a character
            while ( console->logs[0][ console->cursor ] == ' ' && console->cursor < l ) {
                console->cursor++;
            }

            // loop until you find a space
            while ( console->logs[0][ console->cursor ] != ' ' && console->cursor < l ) {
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
        while ( i < CONSOLE_LOGS_HISTORY + 1 && !found ) {
            if ( strstr( console->logs[i], console->logs[0] ) && *console->logs[i] != '\0' )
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
            if ( strstr( console->logs[i], console->logs[0] ) && *console->logs[i] != '\0' )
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
                console->logs[0][ i - 1 ] = console->logs[0][ i ];

            console->logs[0][ l - 1 ] = 0;
            console->cursor--;
        }
    }
    else if ( !strcmp( key, "\x1b[3~" ) ) { // del
        if ( console->cursor != l ) {
            for( int i = console->cursor; i < l - 1; i++ )
                console->logs[0][ i ] = console->logs[0][ i+1 ];

            console->logs[0][ l - 1 ] = 0;
        }
    }
    else if ( !strcmp( key, "\x8" ) ) { // ctrl + backspace
        if ( console->cursor > 0 ) {
            const int c = console->cursor;
            int r = 1;
            console->cursor--;

            // loop until you find a character
            while ( ( console->logs[0][ console->cursor ] == ' ' || console->logs[0][ console->cursor ] == 0 ) && console->cursor > 0 ) {
                console->cursor--;
                r++;
            }

            // loop until you find a space
            while ( console->logs[0][ console->cursor ] != ' ' && console->cursor > 0 ) {
                console->cursor--;
                r++;
            }

            if ( console->logs[0][ console->cursor ] == ' ' && console->logs[0][ console->cursor + 1 ] != ' ' && console->cursor != c-1  ) {
                console->cursor++;
                r--;
            }

            // pull everything in front of the cursor by r characters
            for( int i = console->cursor; i < l - r; i++ )
                console->logs[0][ i ] = console->logs[0][ i + r ];

            // remove the last r characters
            for( int i = l - 1; i >= l - r; i-- )
                console->logs[0][ i ] = 0;
        }
    }
    else if ( !strcmp( key, "\x1b[3;5~" ) ) { // ctrl + del
        int r = 0;

        // loop until you find a character
        while ( console->logs[0][ console->cursor + r ] == ' ' && console->cursor + r < l ) {
            r++;
        }

        // loop until you find a space
        while ( console->logs[0][ console->cursor + r ] != ' ' && console->cursor + r < l ) {
            r++;
        }

        // loop until you find a character
        while ( console->logs[0][ console->cursor + r ] == ' ' && console->cursor + r < l ) {
            r++;
        }

        // pull stuff ahead of cursor
        for( int i = console->cursor; i < l - r; i++ )
            console->logs[0][ i ] = console->logs[0][ i + r ];

        // remove last characters
        for( int i = l - r; i < l; i++ )
            console->logs[0][ i ] = 0;
    }
    else if ( *key >= 32 && *key <= 126  ) { // from ' ' to '}'
        if ( l < CONSOLE_MAX_LINE - 1 ) { // 1 for '\0'
            for( int i = l; i >= console->cursor + 1; i-- )
                console->logs[0][i] = console->logs[0][ i-1 ];

            console->logs[0][ console->cursor++ ] = key[0];
        }
    }

    return false;
}
