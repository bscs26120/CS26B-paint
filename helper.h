// ROLLNO:BSCS26120
#ifndef DISPLAY_HELPER_H
#define DISPLAY_HELPER_H

#include "picture.h"

struct Position {
    int x;
    int y;
};

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

// Shows img in the window. The first call opens the window, and the window
// resizes itself when img.W / img.H change. Waits so the loop runs about fps
// times per second. Returns false once the window is closed (X button or
// close_display()). Use it as the condition of your main loop:
//     while (display(img, 60)) { ... }
bool display(Picture& img, int fps = 60);

// Closes the window. After this, display() returns false.
void close_display();

// ---------------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------------

Position get_mouse_pos();          // mouse position in picture coordinates
char get_char_pressed();           // next printable character typed this frame

bool is_mouse_left_down();         // true in every frame while the button is held
bool is_mouse_right_down();
bool is_mouse_left_pressed();      // true only in the one frame the button goes down
bool is_mouse_right_pressed();

// ---------------------------------------------------------------------------
// Keyboard  (key codes: see the table below, or use 'A'..'Z', '0'..'9')
// ---------------------------------------------------------------------------

bool is_key_down(int key_code);     // true in every frame while the key is held
bool is_key_pressed(int key_code);  // true only in the one frame the key goes down

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------

double get_time();                  // seconds since the window was opened


/*
Key code table for is_key_down / is_key_pressed.
For letters and digits you can also write the character: 'A' (always uppercase), '5'.
Note: Esc does NOT close the window; handle it yourself if you want.

 * Key              | Code | Key          | Code | Key          | Code | Key              | Code
 * -----------------+------+--------------+------+--------------+------+------------------+-----
 * Space            |   32 | J            |   74 | Right arrow  |  262 | Keypad 2         |  322
 * ' (apostrophe)   |   39 | K            |   75 | Left arrow   |  263 | Keypad 3         |  323
 * , (comma)        |   44 | L            |   76 | Down arrow   |  264 | Keypad 4         |  324
 * - (minus)        |   45 | M            |   77 | Up arrow     |  265 | Keypad 5         |  325
 * . (period)       |   46 | N            |   78 | Page Up      |  266 | Keypad 6         |  326
 * / (slash)        |   47 | O            |   79 | Page Down    |  267 | Keypad 7         |  327
 * 0                |   48 | P            |   80 | Home         |  268 | Keypad 8         |  328
 * 1                |   49 | Q            |   81 | End          |  269 | Keypad 9         |  329
 * 2                |   50 | R            |   82 | Caps Lock    |  280 | Keypad .         |  330
 * 3                |   51 | S            |   83 | Scroll Lock  |  281 | Keypad /         |  331
 * 4                |   52 | T            |   84 | Num Lock     |  282 | Keypad *         |  332
 * 5                |   53 | U            |   85 | Print Screen |  283 | Keypad -         |  333
 * 6                |   54 | V            |   86 | Pause        |  284 | Keypad +         |  334
 * 7                |   55 | W            |   87 | F1           |  290 | Keypad Enter     |  335
 * 8                |   56 | X            |   88 | F2           |  291 | Keypad =         |  336
 * 9                |   57 | Y            |   89 | F3           |  292 | Left Shift       |  340
 * ; (semicolon)    |   59 | Z            |   90 | F4           |  293 | Left Ctrl        |  341
 * = (equal)        |   61 | [            |   91 | F5           |  294 | Left Alt         |  342
 * A                |   65 | \            |   92 | F6           |  295 | Left Win / Cmd   |  343
 * B                |   66 | ]            |   93 | F7           |  296 | Right Shift      |  344
 * C                |   67 | `            |   96 | F8           |  297 | Right Ctrl       |  345
 * D                |   68 | Esc          |  256 | F9           |  298 | Right Alt        |  346
 * E                |   69 | Enter        |  257 | F10          |  299 | Right Win / Cmd  |  347
 * F                |   70 | Tab          |  258 | F11          |  300 | Menu             |  348
 * G                |   71 | Backspace    |  259 | F12          |  301 |                  |
 * H                |   72 | Insert       |  260 | Keypad 0     |  320 |                  |
 * I                |   73 | Delete       |  261 | Keypad 1     |  321 |                  |
 */


#endif // DISPLAY_HELPER_H