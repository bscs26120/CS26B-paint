
#include "picture.h"
#include "helper.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>

using namespace std;

Picture img;

Picture* undoStack[5] = {};
Picture* redoStack[5] = {};
int undoCount = 0;
int redoCount = 0;
int brushSize = 8;

char mouseMode = '0';
bool dragging = false;
int firstX = -1;
int firstY = -1;
int currentX = -1;
int currentY = -1;
bool textPlacementMode = false;
bool textPlacementDragging = false;
bool textEntryMode = false;
bool textEntryFocused = false;
char pendingText[100] = "";
int pendingTextLength = 0;
int pendingTextSize = 0;
int textEntrySize = 1;
unsigned char textRed = 255;
unsigned char textGreen = 255;
unsigned char textBlue = 255;
unsigned char drawingRed = 255;
unsigned char drawingGreen = 255;
unsigned char drawingBlue = 255;
char pendingDrawingTool = '0';
bool choosingDrawingColor = false;
bool tintMode = false;
int tintValues[3] = {0, 0, 0};
int tintEditing = -1;
char tintInput[5] = "";
int tintInputLength = 0;
bool stretchMode = false;
int stretchWidth = 800;
int stretchHeight = 600;
char stretchEditing = '0';
bool scaleMode = false;
bool scaleUp = false;
double scaleFactor = 0.5;
char scaleInput[16] = "";
int scaleInputLength = 0;
bool scaleEditing = false;

const int TOOLBAR_HEIGHT = 196;
const int TOOLBAR_BUTTON_WIDTH = 80;
const int TOOLBAR_BUTTON_HEIGHT = 36;
Picture displayFrame;

bool choose_drawing_color(const char toolName[]);
bool read_console_integer(const char prompt[], int& value);
void load_canvas_picture();
void insert_picture();
void undo_action();
void redo_action();
void save_undo();
void handle_drawing_color_click(int x, int y);
void handle_stretch_click(int x, int y);
void handle_scale_click(int x, int y);
void handle_tint_click(int x, int y);
void start_tint_entry();
void apply_tint();
void apply_scale();
void start_text_entry();
void handle_text_entry_click(int x, int y);
void apply_text_entry();

bool same_text(const char first[], const char second[]) {
    int i = 0;
    while (first[i] != '\0' && second[i] != '\0') {
        if (first[i] != second[i]) return false;
        i++;
    }
    return first[i] == second[i];
}

bool contains_character(const char text[], char character) {
    int i = 0;
    while (text[i] != '\0') {
        if (text[i] == character) return true;
        i++;
    }
    return false;
}

double parse_decimal(const char text[]) {
    double value = 0.0;
    double fraction = 0.1;
    bool afterDecimal = false;
    int i = 0;
    while (text[i] != '\0') {
        if (text[i] == '.') {
            afterDecimal = true;
        } else if (text[i] >= '0' && text[i] <= '9') {
            if (afterDecimal) {
                value += (text[i] - '0') * fraction;
                fraction *= 0.1;
            } else {
                value = value * 10.0 + (text[i] - '0');
            }
        }
        i++;
    }
    return value;
}

int parse_signed_integer(const char text[]) {
    int sign = 1;
    int i = 0;
    if (text[0] == '-') {
        sign = -1;
        i++;
    }
    int value = 0;
    while (text[i] >= '0' && text[i] <= '9') {
        value = value * 10 + text[i] - '0';
        i++;
    }
    return sign * value;
}

void append_integer(char destination[], int& length, int value) {
    char digits[16];
    int count = 0;
    if (value == 0) digits[count++] = '0';
    while (value > 0 && count < 16) {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    }
    while (count > 0) destination[length++] = digits[--count];
    destination[length] = '\0';
}

void format_integer_label(char destination[], const char prefix[],
                          int value, char suffix) {
    int i = 0;
    while (prefix[i] != '\0') {
        destination[i] = prefix[i];
        i++;
    }
    if (value < 0) {
        destination[i++] = '-';
        value = -value;
    }
    append_integer(destination, i, value);
    if (suffix != '\0') {
        destination[i++] = suffix;
        destination[i] = '\0';
    }
}

void format_scale_label(char destination[], double value) {
    int hundredths = (int)(value * 100.0 + 0.5);
    int i = 0;
    destination[i++] = 'F';
    destination[i++] = ':';
    append_integer(destination, i, hundredths / 100);
    destination[i++] = '.';
    int remainder = hundredths % 100;
    destination[i++] = (char)('0' + remainder / 10);
    destination[i++] = (char)('0' + remainder % 10);
    destination[i] = '\0';
}

void fill_area(Picture& picture, int x, int y, int width, int height,
               unsigned char r, unsigned char g, unsigned char b) {
    int yy = y;
    while (yy < y + height) {
        int xx = x;
        while (xx < x + width) {
            if (xx >= 0 && xx < picture.W && yy >= 0 && yy < picture.H) {
                picture.pic[yy][xx][0] = r;
                picture.pic[yy][xx][1] = g;
                picture.pic[yy][xx][2] = b;
            }
            xx++;
        }
        yy++;
    }
}

void toolbar_button(Picture& picture, int x, int y, const char label[], bool selected) {
    if (selected) fill_area(picture, x, y, TOOLBAR_BUTTON_WIDTH - 2,
                            TOOLBAR_BUTTON_HEIGHT - 2, 90, 150, 220);
    else fill_area(picture, x, y, TOOLBAR_BUTTON_WIDTH - 2,
                   TOOLBAR_BUTTON_HEIGHT - 2, 215, 220, 228);
    rectangle(picture, x, y, TOOLBAR_BUTTON_WIDTH - 2, TOOLBAR_BUTTON_HEIGHT - 2,
              55, 65, 80);
    text(picture, label, x + 7, y + 13, 1, 20, 25, 35);
}

void draw_bucket_icon(Picture& picture, int x, int y) {
    line(picture, x + 49, y + 10, x + 69, y + 10, 20, 25, 35);
    line(picture, x + 51, y + 12, x + 55, y + 27, 20, 25, 35);
    line(picture, x + 67, y + 12, x + 63, y + 27, 20, 25, 35);
    line(picture, x + 55, y + 27, x + 63, y + 27, 20, 25, 35);
    line(picture, x + 52, y + 7, x + 66, y + 7, 20, 25, 35);
    line(picture, x + 52, y + 7, x + 49, y + 10, 20, 25, 35);
    line(picture, x + 66, y + 7, x + 69, y + 10, 20, 25, 35);
}

void compose_display_frame() {
    displayFrame.W = img.W < 800 ? 800 : img.W;
    if (displayFrame.W > 1000) displayFrame.W = 1000;
    displayFrame.H = img.H + TOOLBAR_HEIGHT;
    if (displayFrame.H > 1000) displayFrame.H = 1000;

    fill_area(displayFrame, 0, 0, displayFrame.W, displayFrame.H, 190, 198, 208);
    const char* firstRow[10] = {"LOAD", "ADD", "SAVE", "UNDO", "REDO",
                                "BRUSH", "ERASE", "LINE", "RECT", "CIRCLE"};
    const char* secondRow[10] = {"DIAM", "TRI", "TEXT", "CROP", "ARC",
                                 "MIRROR", "BORDER", "FRAME", "GREY", "RED"};
    const char* thirdRow[10] = {"TINT", "SMALL", "LARGE", "SIZE-", "SIZE+",
                                "STRETCH", "WHITE", "FILL", "NEW", "EXIT"};
    int i = 0;
    while (i < 10) {
        int x = i * TOOLBAR_BUTTON_WIDTH;
        toolbar_button(displayFrame, x, 3, firstRow[i], false);
        toolbar_button(displayFrame, x, 41, secondRow[i], false);
        toolbar_button(displayFrame, x, 79, thirdRow[i], false);
        i++;
    }

    const char* colorRow[4] = {"BLUE", "RED", "WHITE", "RANDOM"};
    i = 0;
    while (i < 4) {
        bool selected = false;
        if (i == 0 && drawingRed == 0 && drawingGreen == 0 && drawingBlue == 255)
            selected = true;
        else if (i == 1 && drawingRed == 255 && drawingGreen == 0 && drawingBlue == 0)
            selected = true;
        else if (i == 2 && drawingRed == 255 && drawingGreen == 255 && drawingBlue == 255)
            selected = true;
        toolbar_button(displayFrame, i * TOOLBAR_BUTTON_WIDTH, 121,
                       colorRow[i], selected);
        i++;
    }

    if (stretchMode) {
        char widthLabel[24];
        char heightLabel[24];
        char widthMinus[24] = "W-";
        char widthPlus[24] = "W+";
        char heightMinus[24] = "H-";
        char heightPlus[24] = "H+";
        format_integer_label(widthLabel, "W:", stretchWidth,
                             stretchEditing == 'W' ? '*' : '\0');
        format_integer_label(heightLabel, "H:", stretchHeight,
                             stretchEditing == 'H' ? '*' : '\0');

        toolbar_button(displayFrame, 0, 159, widthMinus, false);
        toolbar_button(displayFrame, 80, 159, widthLabel, true);
        toolbar_button(displayFrame, 160, 159, widthPlus, false);
        toolbar_button(displayFrame, 240, 159, heightMinus, false);
        toolbar_button(displayFrame, 320, 159, heightLabel, true);
        toolbar_button(displayFrame, 400, 159, heightPlus, false);
        toolbar_button(displayFrame, 480, 159, "APPLY", false);
        toolbar_button(displayFrame, 560, 159, "CANCEL", false);
    } else if (scaleMode) {
        char factorLabel[24];
        if (scaleEditing) {
            int i = 0;
            factorLabel[i++] = 'F';
            factorLabel[i++] = ':';
            int textIndex = 0;
            while (scaleInput[textIndex] != '\0')
                factorLabel[i++] = scaleInput[textIndex++];
            factorLabel[i++] = '_';
            factorLabel[i] = '\0';
        } else {
            format_scale_label(factorLabel, scaleFactor);
        }
        toolbar_button(displayFrame, 0, 159, "F-", false);
        toolbar_button(displayFrame, 80, 159, factorLabel, true);
        toolbar_button(displayFrame, 160, 159, "F+", false);
        toolbar_button(displayFrame, 240, 159, "APPLY", false);
        toolbar_button(displayFrame, 320, 159, "CANCEL", false);
    } else if (tintMode) {
        char redLabel[24];
        char greenLabel[24];
        char blueLabel[24];
        format_integer_label(redLabel, "R:", tintValues[0],
                             tintEditing == 0 ? '*' : '\0');
        format_integer_label(greenLabel, "G:", tintValues[1],
                             tintEditing == 1 ? '*' : '\0');
        format_integer_label(blueLabel, "B:", tintValues[2],
                             tintEditing == 2 ? '*' : '\0');
        if (tintEditing >= 0) {
            char* selectedLabel = tintEditing == 0 ? redLabel :
                                  (tintEditing == 1 ? greenLabel : blueLabel);
            selectedLabel[1] = ':';
            int i = 2;
            int inputIndex = 0;
            while (inputIndex < tintInputLength)
                selectedLabel[i++] = tintInput[inputIndex++];
            selectedLabel[i++] = '_';
            selectedLabel[i] = '\0';
        }
        toolbar_button(displayFrame, 0, 159, redLabel, tintEditing == 0);
        toolbar_button(displayFrame, 80, 159, greenLabel, tintEditing == 1);
        toolbar_button(displayFrame, 160, 159, blueLabel, tintEditing == 2);
        toolbar_button(displayFrame, 240, 159, "APPLY", false);
        toolbar_button(displayFrame, 320, 159, "CANCEL", false);
    } else if (textEntryMode) {
        char visibleText[60];
        int firstVisible = pendingTextLength > 59 ? pendingTextLength - 59 : 0;
        int visibleLength = pendingTextLength - firstVisible;
        int i = 0;
        while (i < visibleLength) {
            visibleText[i] = pendingText[firstVisible + i];
            i++;
        }
        visibleText[visibleLength] = '\0';

        fill_area(displayFrame, 0, 159, 398, 36, 225, 231, 238);
        rectangle(displayFrame, 0, 159, 398, 36, 55, 65, 80);
        text(displayFrame, "TEXT", 7, 173, 1, 20, 25, 35);
        text(displayFrame, visibleText, 38, 173, 1, 20, 25, 35);

        char sizeLabel[24];
        format_integer_label(sizeLabel, "SIZE:", textEntrySize, '\0');
        toolbar_button(displayFrame, 400, 159, "SIZE-", false);
        toolbar_button(displayFrame, 480, 159, sizeLabel, true);
        toolbar_button(displayFrame, 560, 159, "SIZE+", false);
        toolbar_button(displayFrame, 640, 159, "APPLY", false);
        toolbar_button(displayFrame, 720, 159, "CANCEL", false);
    }
    int selectedIndex = -1;
    if (mouseMode == 'B') selectedIndex = 5;
    else if (mouseMode == 'E') selectedIndex = 6;
    else if (mouseMode == 'L') selectedIndex = 7;
    else if (mouseMode == 'R') selectedIndex = 8;
    else if (mouseMode == '1') selectedIndex = 9;
    else if (mouseMode == 'S') selectedIndex = 10;
    else if (mouseMode == '3') selectedIndex = 11;
    else if (mouseMode == 'C') selectedIndex = 13;
    else if (mouseMode == 'A') selectedIndex = 14;
    else if (mouseMode == 'K') selectedIndex = 27;
    if (selectedIndex >= 0) {
        int row = selectedIndex / 10;
        int col = selectedIndex % 10;
        const char* selectedLabel = row == 0 ? firstRow[col] :
                                    (row == 1 ? secondRow[col] : thirdRow[col]);
        toolbar_button(displayFrame, col * TOOLBAR_BUTTON_WIDTH,
                       3 + row * 38, selectedLabel, true);
    }
    draw_bucket_icon(displayFrame, 7 * TOOLBAR_BUTTON_WIDTH, 79);

    int y = 0;
    while (y < img.H && y + TOOLBAR_HEIGHT < displayFrame.H) {
        int x = 0;
        while (x < img.W && x < displayFrame.W) {
            int c = 0;
            while (c < 3) {
                displayFrame.pic[y + TOOLBAR_HEIGHT][x][c] = img.pic[y][x][c];
                c++;
            }
            x++;
        }
        y++;
    }
}

Position get_canvas_mouse_pos() {
    Position point = get_mouse_pos();
    point.y -= TOOLBAR_HEIGHT;
    return point;
}

void select_toolbar_tool(char tool) {
    mouseMode = tool;
    dragging = false;
    if (tool == 'B' && !choose_drawing_color("brush")) mouseMode = '0';
    else if (tool == 'R' && !choose_drawing_color("rectangle")) mouseMode = '0';
    else if (tool == '1' && !choose_drawing_color("circle")) mouseMode = '0';
    else if (tool == 'S' && !choose_drawing_color("diamond")) mouseMode = '0';
    else if (tool == '3' && !choose_drawing_color("triangle")) mouseMode = '0';
    else if (tool == 'L' && !choose_drawing_color("line")) mouseMode = '0';
    else if (tool == 'A' && !choose_drawing_color("arc")) mouseMode = '0';
    else if (tool == 'E') {
        drawingRed = drawingGreen = drawingBlue = 255;
        cout << "Eraser selected.\n";
    } else if (tool == 'C') cout << "Drag on the canvas to crop.\n";
}

void start_text_entry() {
    scaleMode = false;
    stretchMode = false;
    choosingDrawingColor = false;
    pendingDrawingTool = '0';
    mouseMode = '0';
    dragging = false;
    textPlacementMode = false;
    textPlacementDragging = false;
    pendingText[0] = '\0';
    pendingTextLength = 0;
    pendingTextSize = 0;
    textEntrySize = 1;
    textRed = drawingRed;
    textGreen = drawingGreen;
    textBlue = drawingBlue;
    textEntryFocused = true;
    textEntryMode = true;
    cout << "Type text in the on-window field, then click APPLY.\n";
}

void apply_text_entry() {
    if (!textEntryMode) return;
    if (pendingTextLength == 0) {
        cout << "Enter some text before applying.\n";
        return;
    }

    pendingTextSize = textEntrySize;
    textPlacementMode = true;
    textPlacementDragging = false;
    textEntryMode = false;
    textEntryFocused = false;
    cout << "Click and release on the canvas to place text.\n";
}

void handle_text_entry_click(int x, int y) {
    if (!textEntryMode || y < 159 || y >= 195 || x < 0 || x >= 800) return;
    if (x < 400) {
        textEntryFocused = true;
        return;
    }

    textEntryFocused = false;
    int button = (x - 400) / TOOLBAR_BUTTON_WIDTH;
    if (button == 0) {
        if (textEntrySize > 1) textEntrySize--;
    } else if (button == 1) {
        textEntryFocused = true;
    } else if (button == 2) {
        if (textEntrySize < 99) textEntrySize++;
    } else if (button == 3) {
        apply_text_entry();
    } else if (button == 4) {
        textEntryMode = false;
        textEntryFocused = false;
        pendingText[0] = '\0';
        pendingTextLength = 0;
        cout << "Text entry cancelled.\n";
    }
}

void handle_tint_click(int x, int y) {
    if (!tintMode || y < 159 || y >= 195 || x < 0 || x >= 400) return;
    int button = x / TOOLBAR_BUTTON_WIDTH;
    if (button >= 0 && button <= 2) {
        tintEditing = button;
        tintValues[button] = 0;
        tintInput[0] = '\0';
        tintInputLength = 0;
    } else if (button == 3) {
        apply_tint();
    } else if (button == 4) {
        tintMode = false;
        tintEditing = -1;
        tintInput[0] = '\0';
        cout << "Tint cancelled.\n";
    }
}

void apply_tint() {
    if (!tintMode) return;
    save_undo();
    tint(img, tintValues[0], tintValues[1], tintValues[2]);
    tintMode = false;
    tintEditing = -1;
    tintInput[0] = '\0';
    cout << "Tint applied.\n";
}

void start_tint_entry() {
    tintMode = true;
    tintValues[0] = tintValues[1] = tintValues[2] = 0;
    tintEditing = -1;
    tintInput[0] = '\0';
    tintInputLength = 0;
    stretchMode = false;
    scaleMode = false;
    textEntryMode = false;
    mouseMode = '0';
    dragging = false;
    cout << "Select R, G, and B fields in the toolbar, enter values, then APPLY.\n";
}

void handle_toolbar_click(int x, int y) {
    if (x < 0 || x >= 800 || y < 0 || y >= 120) return;
    int col = x / TOOLBAR_BUTTON_WIDTH;
    int row = y / 40;
    if (col < 0 || col >= 10) return;
    if (row == 0) {
        if (col == 0) load_canvas_picture();
        else if (col == 1) insert_picture();
        else if (col == 2) {
            char saveName[260] = "output.bmp";
            if (save_bmp(img, saveName)) cout << "Image saved as output.bmp.\n";
            else cout << "Could not save image.\n";
        } else if (col == 3) undo_action();
        else if (col == 4) redo_action();
        else if (col == 5) select_toolbar_tool('B');
        else if (col == 6) select_toolbar_tool('E');
        else if (col == 7) select_toolbar_tool('L');
        else if (col == 8) select_toolbar_tool('R');
        else if (col == 9) select_toolbar_tool('1');
    } else if (row == 1) {
        if (col == 0) select_toolbar_tool('S');
        else if (col == 1) select_toolbar_tool('3');
        else if (col == 2) start_text_entry();
        else if (col == 3) select_toolbar_tool('C');
        else if (col == 4) select_toolbar_tool('A');
        else if (col == 5) { save_undo(); mirror(img); }
        else if (col == 6) { save_undo(); border(img, 10, 255, 255, 255); }
        else if (col == 7) { save_undo(); frame(img, 8, 255, 0, 0); }
        else if (col == 8) { save_undo(); grey(img); }
        else if (col == 9) { save_undo(); red(img); }
    } else if (row == 2) {
        if (col == 0) {
            start_tint_entry();
        } else if (col == 1 || col == 2) {
            stretchMode = false;
            scaleMode = true;
            scaleUp = col == 2;
            scaleFactor = scaleUp ? 2.0 : 0.5;
            scaleInput[0] = '\0';
            scaleInputLength = 0;
            scaleEditing = false;
            mouseMode = '0';
            dragging = false;
            cout << "Use the on-window scale controls, then click APPLY.\n";
        } else if (col == 3 || col == 4) {
            if (col == 3 && brushSize > 2) brushSize -= 2;
            if (col == 4 && brushSize < 50) brushSize += 2;
            cout << "Brush size: " << brushSize << "\n";
        } else if (col == 5) {
            scaleMode = false;
            stretchMode = true;
            stretchWidth = img.W;
            stretchHeight = img.H;
            stretchEditing = '0';
            cout << "Use the on-window W/H buttons, then click APPLY.\n";
        } else if (col == 6) {
            drawingRed = drawingGreen = drawingBlue = 255;
            cout << "White selected.\n";
        } else if (col == 7) {
            choosingDrawingColor = false;
            pendingDrawingTool = '0';
            mouseMode = 'K';
            dragging = false;
            cout << "Bucket fill selected. Click an area to fill it.\n";
        } else if (col == 8) {
            save_undo();
            img.W = 800; img.H = 600;
            fill_area(img, 0, 0, img.W, img.H, 255, 255, 255);
            mouseMode = '0';
            cout << "New blank canvas created.\n";
        } else if (col == 9) close_display();
    }
}

bool read_console_integer(const char prompt[], int& value) {
    while (true) {
        cout << prompt;
        if (cin >> value) return true;
        if (cin.eof()) return false;
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Please enter a whole number.\n";
    }
}

bool choose_drawing_color(const char toolName[]) {
    if (same_text(toolName, "brush")) pendingDrawingTool = 'B';
    else if (same_text(toolName, "rectangle")) pendingDrawingTool = 'R';
    else if (same_text(toolName, "circle")) pendingDrawingTool = '1';
    else if (same_text(toolName, "diamond")) pendingDrawingTool = 'S';
    else if (same_text(toolName, "triangle")) pendingDrawingTool = '3';
    else if (same_text(toolName, "line")) pendingDrawingTool = 'L';
    else if (same_text(toolName, "arc")) pendingDrawingTool = 'A';
    else pendingDrawingTool = '0';

    choosingDrawingColor = true;
    mouseMode = '0';
    dragging = false;
    cout << "Choose a color button for " << toolName << ".\n";
    return true;
}

void handle_drawing_color_click(int x, int y) {
    if (y < 121 || y >= 157 || x < 0 || x >= 320) return;
    int choice = x / TOOLBAR_BUTTON_WIDTH;

    if (choice == 0) {
        drawingRed = 0;
        drawingGreen = 0;
        drawingBlue = 255;
    } else if (choice == 1) {
        drawingRed = 255;
        drawingGreen = 0;
        drawingBlue = 0;
    } else if (choice == 2) {
        drawingRed = 255;
        drawingGreen = 255;
        drawingBlue = 255;
    } else if (choice == 3) {
        drawingRed = (unsigned char)(rand() % 256);
        drawingGreen = (unsigned char)(rand() % 256);
        drawingBlue = (unsigned char)(rand() % 256);
    }

    if (textEntryMode) {
        textRed = drawingRed;
        textGreen = drawingGreen;
        textBlue = drawingBlue;
    }

    if (choosingDrawingColor && pendingDrawingTool != '0') {
        mouseMode = pendingDrawingTool;
        cout << "Color selected. Drag on the canvas to draw.\n";
    } else {
        cout << "Color selected for drawing tools.\n";
    }
    choosingDrawingColor = false;
    pendingDrawingTool = '0';
}

void handle_stretch_click(int x, int y) {
    if (!stretchMode || y < 159 || y >= 195 || x < 0 || x >= 640) return;
    int button = x / TOOLBAR_BUTTON_WIDTH;

    if (button == 0) {
        if (stretchWidth > 1) stretchWidth -= 10;
    } else if (button == 1) {
        stretchEditing = 'W';
        stretchWidth = 0;
    } else if (button == 2) {
        if (stretchWidth < 1000) stretchWidth += 10;
    } else if (button == 3) {
        if (stretchHeight > 1) stretchHeight -= 10;
    } else if (button == 4) {
        stretchEditing = 'H';
        stretchHeight = 0;
    } else if (button == 5) {
        if (stretchHeight < 880) stretchHeight += 10;
    } else if (button == 6) {
        if (stretchWidth > 0 && stretchWidth <= 1000 &&
            stretchHeight > 0 && stretchHeight <= 880) {
            save_undo();
            if (stretch(img, stretchWidth, stretchHeight))
                cout << "Image stretched to " << stretchWidth << " x "
                     << stretchHeight << ".\n";
            else
                cout << "Stretch failed.\n";
        } else {
            cout << "Dimensions must be within 1-1000 width and 1-880 height.\n";
        }
        stretchMode = false;
        stretchEditing = '0';
    } else if (button == 7) {
        stretchMode = false;
        stretchEditing = '0';
        cout << "Stretch cancelled.\n";
    }
}

void apply_scale() {
    if (!scaleMode) return;
    bool correctDirection = scaleUp ? scaleFactor > 1.0 :
                                      scaleFactor > 0.0 && scaleFactor < 1.0;
    if (!correctDirection || img.W * scaleFactor > 1000 ||
        img.H * scaleFactor > 880) {
        cout << "Invalid scale factor or resulting image dimensions.\n";
        return;
    }

    save_undo();
    if (scale(img, scaleFactor))
        cout << "Image scaled by " << scaleFactor << ".\n";
    else
        cout << "Scaling failed.\n";
    scaleMode = false;
    scaleEditing = false;
}

void handle_scale_click(int x, int y) {
    if (!scaleMode || y < 159 || y >= 195 || x < 0 || x >= 400) return;
    int button = x / TOOLBAR_BUTTON_WIDTH;
    if (button == 0) {
        scaleFactor -= 0.1;
        if (scaleFactor < 0.1) scaleFactor = 0.1;
    } else if (button == 1) {
        scaleEditing = true;
        scaleInput[0] = '\0';
        scaleInputLength = 0;
    } else if (button == 2) {
        scaleFactor += 0.1;
    } else if (button == 3) {
        apply_scale();
    } else if (button == 4) {
        scaleMode = false;
        scaleEditing = false;
        cout << "Scaling cancelled.\n";
    }
}

int read_number(const char message[]) {
    int number;
    cout << message;
    cin >> number;
    return number;
}

bool load_bmp(Picture& img, char filename[]) {
    ifstream file(filename, ios::binary);
    if (!file) return false;

    unsigned char header[54];
    file.read((char*)header, 54);
    if (!file || header[0] != 'B' || header[1] != 'M') {
        file.close();
        return false;
    }

    unsigned long pixelOffset =
        (unsigned long)header[10] |
        ((unsigned long)header[11] << 8) |
        ((unsigned long)header[12] << 16) |
        ((unsigned long)header[13] << 24);

    unsigned long dibSize =
        (unsigned long)header[14] |
        ((unsigned long)header[15] << 8) |
        ((unsigned long)header[16] << 16) |
        ((unsigned long)header[17] << 24);

    unsigned long rawWidth =
        (unsigned long)header[18] |
        ((unsigned long)header[19] << 8) |
        ((unsigned long)header[20] << 16) |
        ((unsigned long)header[21] << 24);

    unsigned long rawHeight =
        (unsigned long)header[22] |
        ((unsigned long)header[23] << 8) |
        ((unsigned long)header[24] << 16) |
        ((unsigned long)header[25] << 24);

    int width = (int)rawWidth;
    long long signedHeight = (long long)rawHeight;
    if (rawHeight >= 0x80000000UL) signedHeight -= 0x100000000LL;

    int height = (int)signedHeight;
    bool topDown = false;
    if (height < 0) {
        topDown = true;
        height = -height;
    }

    int bitsPerPixel = header[28] + header[29] * 256;
    unsigned long compression =
        (unsigned long)header[30] |
        ((unsigned long)header[31] << 8) |
        ((unsigned long)header[32] << 16) |
        ((unsigned long)header[33] << 24);

    int planes = header[26] + header[27] * 256;

    if (dibSize < 40 || width <= 0 || width > 1000 ||
        height <= 0 || height > 1000 || planes != 1 ||
        compression != 0 ||
        (bitsPerPixel != 1 && bitsPerPixel != 4 && bitsPerPixel != 8 &&
         bitsPerPixel != 16 && bitsPerPixel != 24)) {
        file.close();
        return false;
    }

    unsigned char palette[256][4] = {};
    int paletteCount = 0;

    if (bitsPerPixel == 1 || bitsPerPixel == 4 || bitsPerPixel == 8) {
        unsigned long colorsUsed =
            (unsigned long)header[46] |
            ((unsigned long)header[47] << 8) |
            ((unsigned long)header[48] << 16) |
            ((unsigned long)header[49] << 24);

        int maximumColors = 1 << bitsPerPixel;
        paletteCount = (colorsUsed == 0) ? maximumColors : (int)colorsUsed;
        if (paletteCount < 1 || paletteCount > maximumColors) {
            file.close();
            return false;
        }

        file.seekg(14 + dibSize, ios::beg);
        file.read((char*)palette, paletteCount * 4);
        if (!file) {
            file.close();
            return false;
        }
    }

    file.seekg(pixelOffset, ios::beg);
    if (!file) {
        file.close();
        return false;
    }

    int rowBytes = ((width * bitsPerPixel + 31) / 32) * 4;
    unsigned char row[4004];

    int rowNumber = 0;
    while (rowNumber < height) {
        file.read((char*)row, rowBytes);
        if (!file) {
            file.close();
            return false;
        }

        int y = rowNumber;
        if (!topDown) y = height - 1 - rowNumber;

        int x = 0;
        while (x < width) {
            if (bitsPerPixel == 24) {
                img.pic[y][x][0] = row[x * 3 + 2];
                img.pic[y][x][1] = row[x * 3 + 1];
                img.pic[y][x][2] = row[x * 3];
            } else if (bitsPerPixel == 16) {
                int pixel = row[x * 2] | (row[x * 2 + 1] << 8);
                int blue5 = pixel & 31;
                int green5 = (pixel >> 5) & 31;
                int red5 = (pixel >> 10) & 31;
                img.pic[y][x][0] = (unsigned char)(red5 * 255 / 31);
                img.pic[y][x][1] = (unsigned char)(green5 * 255 / 31);
                img.pic[y][x][2] = (unsigned char)(blue5 * 255 / 31);
            } else {
                int paletteIndex = 0;
                if (bitsPerPixel == 8) paletteIndex = row[x];
                else if (bitsPerPixel == 4) {
                    if (x % 2 == 0) paletteIndex = (row[x / 2] >> 4) & 15;
                    else paletteIndex = row[x / 2] & 15;
                } else {
                    paletteIndex = (row[x / 8] >> (7 - (x % 8))) & 1;
                }
                if (paletteIndex >= paletteCount) {
                    file.close();
                    return false;
                }
                img.pic[y][x][0] = palette[paletteIndex][2];
                img.pic[y][x][1] = palette[paletteIndex][1];
                img.pic[y][x][2] = palette[paletteIndex][0];
            }
            x++;
        }
        rowNumber++;
    }

    img.W = width;
    img.H = height;
    file.close();
    return true;
}

bool save_bmp(Picture& img, char filename[]) {
    if (img.W <= 0 || img.W > 1000 || img.H <= 0 || img.H > 1000) return false;

    ofstream file(filename, ios::binary);
    if (!file) return false;

    int padding = (4 - (img.W * 3) % 4) % 4;
    int dataSize = (img.W * 3 + padding) * img.H;
    int fileSize = 54 + dataSize;
    unsigned char header[54] = {0};

    header[0] = 'B';
    header[1] = 'M';
    header[2] = fileSize % 256;
    header[3] = (fileSize / 256) % 256;
    header[4] = (fileSize / 65536) % 256;
    header[5] = (fileSize / 16777216) % 256;
    header[10] = 54;
    header[14] = 40;
    header[18] = img.W % 256;
    header[19] = (img.W / 256) % 256;
    header[22] = img.H % 256;
    header[23] = (img.H / 256) % 256;
    header[26] = 1;
    header[28] = 24;
    header[34] = dataSize % 256;
    header[35] = (dataSize / 256) % 256;
    header[36] = (dataSize / 65536) % 256;
    header[37] = (dataSize / 16777216) % 256;

    file.write((char*)header, 54);
    unsigned char pad[3] = {0, 0, 0};
    int y = img.H - 1;

    while (y >= 0) {
        int x = 0;
        while (x < img.W) {
            unsigned char bgr[3];
            bgr[0] = img.pic[y][x][2];
            bgr[1] = img.pic[y][x][1];
            bgr[2] = img.pic[y][x][0];
            file.write((char*)bgr, 3);
            x++;
        }
        file.write((char*)pad, padding);
        y--;
    }

    file.close();
    return true;
}

bool stretch(Picture& img, int newWidth, int newHeight) {
    if (newWidth <= 0 || newWidth > 1000 || newHeight <= 0 || newHeight > 1000 ||
        img.W <= 0 || img.H <= 0) return false;

    Picture* newPicture = new Picture;
    int y = 0;
    while (y < newHeight) {
        int sourceY = y * img.H / newHeight;
        int x = 0;
        while (x < newWidth) {
            int sourceX = x * img.W / newWidth;
            int c = 0;
            while (c < 3) {
                newPicture->pic[y][x][c] = img.pic[sourceY][sourceX][c];
                c++;
            }
            x++;
        }
        y++;
    }
    newPicture->W = newWidth;
    newPicture->H = newHeight;
    img = *newPicture;
    delete newPicture;
    return true;
}

bool scale(Picture& img, double factor) {
    if (factor <= 0.0 || img.W <= 0 || img.H <= 0) return false;
    int newWidth = (int)(img.W * factor);
    int newHeight = (int)(img.H * factor);
    if (newWidth < 1) newWidth = 1;
    if (newHeight < 1) newHeight = 1;
    return stretch(img, newWidth, newHeight);
}

bool crop(Picture& img, int startX, int startY, int newWidth, int newHeight) {
    if (startX < 0 || startY < 0 || newWidth <= 0 || newHeight <= 0 ||
        newWidth > 1000 || newHeight > 1000 ||
        startX + newWidth > img.W || startY + newHeight > img.H) return false;

    Picture* newPicture = new Picture;
    int y = 0;
    while (y < newHeight) {
        int x = 0;
        while (x < newWidth) {
            int c = 0;
            while (c < 3) {
                newPicture->pic[y][x][c] = img.pic[startY + y][startX + x][c];
                c++;
            }
            x++;
        }
        y++;
    }
    newPicture->W = newWidth;
    newPicture->H = newHeight;
    img = *newPicture;
    delete newPicture;
    return true;
}

void border(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue) {
    if (thickness <= 0) return;
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            if (x < thickness || x >= img.W - thickness || y < thickness || y >= img.H - thickness) {
                img.pic[y][x][0] = red;
                img.pic[y][x][1] = green;
                img.pic[y][x][2] = blue;
            }
            x++;
        }
        y++;
    }
}

void frame(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue) {
    if (thickness <= 0) return;
    border(img, thickness, red, green, blue);
    int start = thickness * 2;
    int endX = img.W - thickness * 2;
    int endY = img.H - thickness * 2;
    int y = start;
    while (y < endY) {
        int x = start;
        while (x < endX) {
            if (x == start || x == endX - 1 || y == start || y == endY - 1) {
                img.pic[y][x][0] = red;
                img.pic[y][x][1] = green;
                img.pic[y][x][2] = blue;
            }
            x++;
        }
        y++;
    }
}

void mirror(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W / 2) {
            int rightX = img.W - 1 - x;
            int c = 0;
            while (c < 3) {
                unsigned char temp = img.pic[y][x][c];
                img.pic[y][x][c] = img.pic[y][rightX][c];
                img.pic[y][rightX][c] = temp;
                c++;
            }
            x++;
        }
        y++;
    }
}

void rectangle(Picture& img, int startX, int startY, int width, int height,
               unsigned char red, unsigned char green, unsigned char blue) {
    if (width <= 0 || height <= 0) return;
    int y = startY;
    while (y < startY + height) {
        int x = startX;
        while (x < startX + width) {
            if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
                if (x == startX || x == startX + width - 1 || y == startY || y == startY + height - 1) {
                    img.pic[y][x][0] = red;
                    img.pic[y][x][1] = green;
                    img.pic[y][x][2] = blue;
                }
            }
            x++;
        }
        y++;
    }
}

void circle(Picture& img, int centerX, int centerY, int radius,
            unsigned char red, unsigned char green, unsigned char blue) {
    if (radius <= 0) return;
    int dy = -radius;
    while (dy <= radius) {
        int dx = -radius;
        while (dx <= radius) {
            int distanceSquared = dx * dx + dy * dy;
            int radiusSquared = radius * radius;
            if (distanceSquared >= radiusSquared - radius && distanceSquared <= radiusSquared + radius) {
                int x = centerX + dx;
                int y = centerY + dy;
                if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
                    img.pic[y][x][0] = red;
                    img.pic[y][x][1] = green;
                    img.pic[y][x][2] = blue;
                }
            }
            dx++;
        }
        dy++;
    }
}

void shape(Picture& img, int shapeType, int centerX, int centerY, int size,
           unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) return;
    if (shapeType == 1) {
        rectangle(img, centerX - size, centerY - size, size * 2, size * 2, red, green, blue);
    } else if (shapeType == 2) {
        circle(img, centerX, centerY, size, red, green, blue);
    } else if (shapeType == 3) {
        int dy = -size;
        while (dy <= size) {
            int dx = -size;
            while (dx <= size) {
                int absX = dx;
                int absY = dy;
                if (absX < 0) absX = -absX;
                if (absY < 0) absY = -absY;
                if (absX + absY == size) {
                    int x = centerX + dx;
                    int y = centerY + dy;
                    if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
                        img.pic[y][x][0] = red;
                        img.pic[y][x][1] = green;
                        img.pic[y][x][2] = blue;
                    }
                }
                dx++;
            }
            dy++;
        }
    }
}

void draw_char(Picture& img, char ch, int startX, int startY, int size,
               unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) return;
    if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
    int index;
    if (ch >= 'A' && ch <= 'Z') index = ch - 'A';
    else if (ch >= '0' && ch <= '9') index = 26 + ch - '0';
    else return;

    static const int font[36][7] = {
        {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
        {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
        {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
        {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17},
        {14,4,4,4,4,4,14}, {7,2,2,2,2,18,12},
        {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
        {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
        {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
        {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
        {14,17,1,6,8,16,31}, {30,1,1,14,1,1,30},
        {2,6,10,18,31,2,2}, {31,16,30,1,1,17,14},
        {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
        {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
    };

    int row = 0;
    while (row < 7) {
        int col = 0;
        while (col < 5) {
            int bitMask = 1 << (4 - col);
            if ((font[index][row] & bitMask) != 0) {
                int yOffset = 0;
                while (yOffset < size) {
                    int xOffset = 0;
                    while (xOffset < size) {
                        int x = startX + col * size + xOffset;
                        int y = startY + row * size + yOffset;
                        if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
                            img.pic[y][x][0] = red;
                            img.pic[y][x][1] = green;
                            img.pic[y][x][2] = blue;
                        }
                        xOffset++;
                    }
                    yOffset++;
                }
            }
            col++;
        }
        row++;
    }
}

void text(Picture& img, const char str[], int startX, int startY, int size,
          unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) return;
    int cursorX = startX;
    int i = 0;
    while (str[i] != '\0') {
        draw_char(img, str[i], cursorX, startY, size, red, green, blue);
        cursorX += 6 * size;
        i++;
    }
}

void line(Picture& img, int x1, int y1, int x2, int y2,
          unsigned char red, unsigned char green, unsigned char blue) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int sx = 1;
    int sy = 1;
    if (x1 >= x2) sx = -1;
    if (y1 >= y2) sy = -1;
    int error = dx - dy;

    while (true) {
        if (x1 >= 0 && x1 < img.W && y1 >= 0 && y1 < img.H) {
            img.pic[y1][x1][0] = red;
            img.pic[y1][x1][1] = green;
            img.pic[y1][x1][2] = blue;
        }
        if (x1 == x2 && y1 == y2) break;
        int e2 = error * 2;
        if (e2 > -dy) {
            error -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            error += dx;
            y1 += sy;
        }
    }
}

void arc(Picture& img, int centerX, int centerY, int radius,
         unsigned char red, unsigned char green, unsigned char blue) {
    if (radius <= 0) return;
    int dy = -radius;
    while (dy <= radius) {
        int dx = -radius;
        while (dx <= radius) {
            int distance = dx * dx + dy * dy;
            int radiusSquared = radius * radius;
            if (distance >= radiusSquared - radius && distance <= radiusSquared + radius && dy <= 0) {
                int x = centerX + dx;
                int y = centerY + dy;
                if (x >= 0 && x < img.W && y >= 0 && y < img.H) {
                    img.pic[y][x][0] = red;
                    img.pic[y][x][1] = green;
                    img.pic[y][x][2] = blue;
                }
            }
            dx++;
        }
        dy++;
    }
}

void triangle(Picture& img, int topX, int topY, int size,
              unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) return;
    int leftX = topX - size;
    int rightX = topX + size;
    int bottomY = topY + size;
    line(img, topX, topY, leftX, bottomY, red, green, blue);
    line(img, topX, topY, rightX, bottomY, red, green, blue);
    line(img, leftX, bottomY, rightX, bottomY, red, green, blue);
}

void tint(Picture& img, int redAmount, int greenAmount, int blueAmount) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int r = (int)img.pic[y][x][0] + redAmount;
            int g = (int)img.pic[y][x][1] + greenAmount;
            int b = (int)img.pic[y][x][2] + blueAmount;
            if (r < 0) r = 0;
            if (r > 255) r = 255;
            if (g < 0) g = 0;
            if (g > 255) g = 255;
            if (b < 0) b = 0;
            if (b > 255) b = 255;
            img.pic[y][x][0] = (unsigned char)r;
            img.pic[y][x][1] = (unsigned char)g;
            img.pic[y][x][2] = (unsigned char)b;
            x++;
        }
        y++;
    }
}

void grey(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int average = ((int)img.pic[y][x][0] + (int)img.pic[y][x][1] + (int)img.pic[y][x][2]) / 3;
            img.pic[y][x][0] = (unsigned char)average;
            img.pic[y][x][1] = (unsigned char)average;
            img.pic[y][x][2] = (unsigned char)average;
            x++;
        }
        y++;
    }
}

void red(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            img.pic[y][x][1] = 0;
            img.pic[y][x][2] = 0;
            x++;
        }
        y++;
    }
}

void push_history(Picture* stack[], int& count, Picture& source) {
    if (count == 5) {
        delete stack[0];
        int i = 0;
        while (i < 4) {
            stack[i] = stack[i + 1];
            i++;
        }
        count = 4;
    }

    stack[count] = new Picture;
    *stack[count] = source;
    count++;
}

void clear_history(Picture* stack[], int& count) {
    while (count > 0) {
        count--;
        delete stack[count];
        stack[count] = NULL;
    }
}

void save_undo() {
    push_history(undoStack, undoCount, img);
    clear_history(redoStack, redoCount);
}

void bucket_fill(int x, int y) {
    if (x < 0 || x >= img.W || y < 0 || y >= img.H) return;

    unsigned char targetRed = img.pic[y][x][0];
    unsigned char targetGreen = img.pic[y][x][1];
    unsigned char targetBlue = img.pic[y][x][2];
    if (targetRed == drawingRed && targetGreen == drawingGreen &&
        targetBlue == drawingBlue) {
        cout << "Area already has the selected color.\n";
        return;
    }

    int capacity = img.W * img.H;
    int* pendingPixels = (int*)malloc(capacity * sizeof(int));
    if (pendingPixels == 0) {
        cout << "Bucket fill failed: not enough memory.\n";
        return;
    }

    save_undo();
    int top = 0;
    pendingPixels[top++] = y * img.W + x;
    img.pic[y][x][0] = drawingRed;
    img.pic[y][x][1] = drawingGreen;
    img.pic[y][x][2] = drawingBlue;

    int offsetX[4] = {1, -1, 0, 0};
    int offsetY[4] = {0, 0, 1, -1};
    while (top > 0) {
        int pixelIndex = pendingPixels[--top];
        int currentX = pixelIndex % img.W;
        int currentY = pixelIndex / img.W;
        int direction = 0;
        while (direction < 4) {
            int neighborX = currentX + offsetX[direction];
            int neighborY = currentY + offsetY[direction];
            if (neighborX >= 0 && neighborX < img.W &&
                neighborY >= 0 && neighborY < img.H &&
                img.pic[neighborY][neighborX][0] == targetRed &&
                img.pic[neighborY][neighborX][1] == targetGreen &&
                img.pic[neighborY][neighborX][2] == targetBlue) {
                img.pic[neighborY][neighborX][0] = drawingRed;
                img.pic[neighborY][neighborX][1] = drawingGreen;
                img.pic[neighborY][neighborX][2] = drawingBlue;
                pendingPixels[top++] = neighborY * img.W + neighborX;
            }
            direction++;
        }
    }

    free(pendingPixels);
    cout << "Connected area filled.\n";
}

void undo_action() {
    if (undoCount <= 0) {
        cout << "Nothing to undo.\n";
        return;
    }
    push_history(redoStack, redoCount, img);
    undoCount--;
    img = *undoStack[undoCount];
    delete undoStack[undoCount];
    undoStack[undoCount] = NULL;
    cout << "Undo completed.\n";
}

void redo_action() {
    if (redoCount <= 0) {
        cout << "Nothing to redo.\n";
        return;
    }
    push_history(undoStack, undoCount, img);
    redoCount--;
    img = *redoStack[redoCount];
    delete redoStack[redoCount];
    redoStack[redoCount] = NULL;
    cout << "Redo completed.\n";
}

void brush_dot(Picture& picture, int centerX, int centerY, int size,
               unsigned char redValue, unsigned char greenValue, unsigned char blueValue) {
    int radius = size / 2;
    if (radius < 1) radius = 1;
    int y = -radius;
    while (y <= radius) {
        int x = -radius;
        while (x <= radius) {
            if (x * x + y * y <= radius * radius) {
                int px = centerX + x;
                int py = centerY + y;
                if (px >= 0 && px < picture.W && py >= 0 && py < picture.H) {
                    picture.pic[py][px][0] = redValue;
                    picture.pic[py][px][1] = greenValue;
                    picture.pic[py][px][2] = blueValue;
                }
            }
            x++;
        }
        y++;
    }
}

void brush_line(Picture& picture, int x1, int y1, int x2, int y2, int size,
                unsigned char redValue, unsigned char greenValue, unsigned char blueValue) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int steps = dx;
    if (dy > steps) steps = dy;
    if (steps == 0) {
        brush_dot(picture, x1, y1, size, redValue, greenValue, blueValue);
        return;
    }

    int step = 0;
    while (step <= steps) {
        int x = x1 + (x2 - x1) * step / steps;
        int y = y1 + (y2 - y1) * step / steps;
        brush_dot(picture, x, y, size, redValue, greenValue, blueValue);
        step++;
    }
}

bool ask_bmp_filename(char filename[], int maxLength) {
    filename[0] = '\0';
    cout << "Enter BMP file name (example: picture.bmp): ";
    cin >> ws;
    cin.getline(filename, maxLength);
    if (filename[0] == '\0') return false;
    return true;
}

void load_canvas_picture() {
    char filename[260];
    if (!ask_bmp_filename(filename, 260)) return;

    Picture* newPicture = new Picture;
    if (load_bmp(*newPicture, filename)) {
        if (newPicture->H > 880) {
            double factor = 880.0 / newPicture->H;
            scale(*newPicture, factor);
        }
        save_undo();
        img = *newPicture;
        cout << "BMP loaded as the canvas.\n";
    } else {
        cout << "BMP could not be loaded. Check the file name and BMP format.\n";
    }
    delete newPicture;
}

void insert_picture() {
    char filename[260];
    if (!ask_bmp_filename(filename, 260)) return;

    Picture* newPicture = new Picture;
    if (load_bmp(*newPicture, filename)) {
        if (newPicture->W > img.W || newPicture->H > img.H) {
            double widthFactor = (double)img.W / newPicture->W;
            double heightFactor = (double)img.H / newPicture->H;
            double factor = widthFactor < heightFactor ? widthFactor : heightFactor;
            scale(*newPicture, factor);
        }
        save_undo();

        int copyWidth = newPicture->W;
        int copyHeight = newPicture->H;
        if (copyWidth > img.W) copyWidth = img.W;
        if (copyHeight > img.H) copyHeight = img.H;

        int sourceStartX = (newPicture->W - copyWidth) / 2;
        int sourceStartY = (newPicture->H - copyHeight) / 2;
        int destinationStartX = (img.W - copyWidth) / 2;
        int destinationStartY = (img.H - copyHeight) / 2;

        int y = 0;
        while (y < copyHeight) {
            int x = 0;
            while (x < copyWidth) {
                int c = 0;
                while (c < 3) {
                    img.pic[destinationStartY + y][destinationStartX + x][c] =
                        newPicture->pic[sourceStartY + y][sourceStartX + x][c];
                    c++;
                }
                x++;
            }
            y++;
        }
        cout << "BMP picture added to the current canvas.\n";
    } else {
        cout << "BMP could not be added. Check the file name and BMP format.\n";
    }
    delete newPicture;
}

int main() {
    srand((unsigned int)time(NULL));

    char outputFile[] = "output.bmp";

    img.W = 800;
    img.H = 600;
    int blankY = 0;
    while (blankY < img.H) {
        int blankX = 0;
        while (blankX < img.W) {
            img.pic[blankY][blankX][0] = 255;
            img.pic[blankY][blankX][1] = 255;
            img.pic[blankY][blankX][2] = 255;
            blankX++;
        }
        blankY++;
    }

    cout << "Paint is ready. Use the toolbar buttons at the top of the window.\n";
    cout << "Toolbar: LOAD ADD SAVE UNDO REDO BRUSH ERASE LINE RECT CIRCLE DIAM TRI TEXT CROP ARC MIRROR BORDER FRAME GREY RED FILL.\n";
    cout << "For Load / Add Picture, type the BMP file name when asked.\n";

    while (true) {
        compose_display_frame();
        if (!display(displayFrame, 60)) break;

        if (is_mouse_left_pressed()) {
            Position toolbarMouse = get_mouse_pos();
            if (toolbarMouse.y >= 0 && toolbarMouse.y < 120) {
                handle_toolbar_click(toolbarMouse.x, toolbarMouse.y);
                continue;
            }
            if (toolbarMouse.y >= 121 && toolbarMouse.y < 157) {
                handle_drawing_color_click(toolbarMouse.x, toolbarMouse.y);
                continue;
            }
            if ((stretchMode || scaleMode || tintMode || textEntryMode) &&
                toolbarMouse.y >= 159 && toolbarMouse.y < 195) {
                handle_stretch_click(toolbarMouse.x, toolbarMouse.y);
                if (scaleMode) handle_scale_click(toolbarMouse.x, toolbarMouse.y);
                if (tintMode) handle_tint_click(toolbarMouse.x, toolbarMouse.y);
                if (textEntryMode) handle_text_entry_click(toolbarMouse.x, toolbarMouse.y);
                continue;
            }
        }

        if (stretchMode) {
            char typed = get_char_pressed();
            if (typed >= '0' && typed <= '9') {
                int digit = typed - '0';
                if (stretchEditing == 'W') {
                    if (stretchWidth <= 100) stretchWidth = stretchWidth * 10 + digit;
                    if (stretchWidth > 1000) stretchWidth = 1000;
                } else if (stretchEditing == 'H') {
                    if (stretchHeight <= 88) stretchHeight = stretchHeight * 10 + digit;
                    if (stretchHeight > 880) stretchHeight = 880;
                }
            }
            if (is_key_pressed(259)) {
                if (stretchEditing == 'W') stretchWidth /= 10;
                else if (stretchEditing == 'H') stretchHeight /= 10;
            }
        } else if (scaleMode) {
            if (scaleEditing) {
                char typed = get_char_pressed();
                if (((typed >= '0' && typed <= '9') ||
                     (typed == '.' && !contains_character(scaleInput, '.'))) &&
                    scaleInputLength < 8) {
                    scaleInput[scaleInputLength++] = typed;
                    scaleInput[scaleInputLength] = '\0';
                    scaleFactor = parse_decimal(scaleInput);
                }
                if (is_key_pressed(259) && scaleInputLength > 0) {
                    scaleInput[--scaleInputLength] = '\0';
                    scaleFactor = scaleInputLength > 0 ?
                                  parse_decimal(scaleInput) : 0.0;
                }
            }
            if (is_key_pressed(257)) apply_scale();
            if (is_key_pressed(256)) {
                scaleMode = false;
                scaleEditing = false;
                cout << "Scaling cancelled.\n";
            }
        } else if (tintMode) {
            if (tintEditing >= 0) {
                char typed = get_char_pressed();
                bool validCharacter = (typed >= '0' && typed <= '9') ||
                                      (typed == '-' && tintInputLength == 0);
                if (validCharacter && tintInputLength < 4) {
                    tintInput[tintInputLength] = typed;
                    tintInput[tintInputLength + 1] = '\0';
                    int value = parse_signed_integer(tintInput);
                    if (value >= -255 && value <= 255) {
                        tintInputLength++;
                        tintValues[tintEditing] = value;
                    } else {
                        tintInput[tintInputLength] = '\0';
                    }
                }
                if (is_key_pressed(259) && tintInputLength > 0) {
                    tintInput[--tintInputLength] = '\0';
                    tintValues[tintEditing] = parse_signed_integer(tintInput);
                }
            }
            if (is_key_pressed(257)) apply_tint();
            if (is_key_pressed(256)) {
                tintMode = false;
                tintEditing = -1;
                tintInput[0] = '\0';
                cout << "Tint cancelled.\n";
            }
            continue;
        } else if (textEntryMode) {
            if (textEntryFocused) {
                char typed = get_char_pressed();
                bool isLetter = (typed >= 'A' && typed <= 'Z') ||
                                (typed >= 'a' && typed <= 'z');
                bool isDigit = typed >= '0' && typed <= '9';
                if ((isLetter || isDigit) && pendingTextLength < 99) {
                    pendingText[pendingTextLength++] = typed;
                    pendingText[pendingTextLength] = '\0';
                }
                if (is_key_pressed(259) && pendingTextLength > 0) {
                    pendingText[--pendingTextLength] = '\0';
                }
            }
            if (is_key_pressed(257)) apply_text_entry();
            if (is_key_pressed(256)) {
                textEntryMode = false;
                textEntryFocused = false;
                pendingText[0] = '\0';
                pendingTextLength = 0;
                cout << "Text entry cancelled.\n";
            }
            continue;
        }
        if (textPlacementMode) {
            if (!textPlacementDragging && is_mouse_left_pressed()) {
                Position mouse = get_canvas_mouse_pos();
                if (mouse.x >= 0 && mouse.x < img.W && mouse.y >= 0 && mouse.y < img.H) {
                    textPlacementDragging = true;
                    cout << "Drag to the text position and release the mouse button.\n";
                }
            }

            if (textPlacementDragging && !is_mouse_left_down()) {
                Position mouse = get_canvas_mouse_pos();
                if (mouse.x < 0) mouse.x = 0;
                if (mouse.x >= img.W) mouse.x = img.W - 1;
                if (mouse.y < 0) mouse.y = 0;
                if (mouse.y >= img.H) mouse.y = img.H - 1;
                save_undo();
                text(img, pendingText, mouse.x, mouse.y, pendingTextSize,
                     textRed, textGreen, textBlue);
                cout << "Text placed at (" << mouse.x << ", " << mouse.y << ").\n";
                textPlacementMode = false;
                textPlacementDragging = false;
                pendingText[0] = '\0';
                pendingTextSize = 0;
            }

            if (textPlacementMode) continue;
        }

        if (is_key_pressed('Q')) close_display();

        if (is_key_pressed('U')) undo_action();
        if (is_key_pressed('Y')) redo_action();
        if (is_key_pressed('I')) load_canvas_picture();
        if (is_key_pressed('P')) insert_picture();

        if (is_key_pressed('-')) {
            if (brushSize > 2) brushSize -= 2;
            cout << "Brush size: " << brushSize << "\n";
        }
        if (is_key_pressed('=')) {
            if (brushSize < 50) brushSize += 2;
            cout << "Brush size: " << brushSize << "\n";
        }

        if (is_key_pressed('B')) {
            mouseMode = 'B';
            dragging = false;
            if (!choose_drawing_color("brush")) mouseMode = '0';
        }
        if (is_key_pressed('E')) {
            mouseMode = 'E';
            dragging = false;
            drawingRed = 255;
            drawingGreen = 255;
            drawingBlue = 255;
            cout << "Eraser selected. Drag the mouse to erase.\n";
        }
        if (is_key_pressed('K')) {
            choosingDrawingColor = false;
            pendingDrawingTool = '0';
            mouseMode = 'K';
            dragging = false;
            cout << "Bucket fill selected. Click an area to fill it.\n";
        }

        if (is_key_pressed('R')) {
            mouseMode = 'R';
            dragging = false;
            if (!choose_drawing_color("rectangle")) mouseMode = '0';
        }
        if (is_key_pressed('1')) {
            mouseMode = '1';
            dragging = false;
            if (!choose_drawing_color("circle")) mouseMode = '0';
        }
        if (is_key_pressed('S')) {
            mouseMode = 'S';
            dragging = false;
            if (!choose_drawing_color("diamond")) mouseMode = '0';
        }
        if (is_key_pressed('3')) {
            mouseMode = '3';
            dragging = false;
            if (!choose_drawing_color("triangle")) mouseMode = '0';
        }
        if (is_key_pressed('C')) {
            mouseMode = 'C';
            dragging = false;
            cout << "Drag mouse to crop image.\n";
        }
        if (is_key_pressed('L')) {
            mouseMode = 'L';
            dragging = false;
            if (!choose_drawing_color("line")) mouseMode = '0';
        }
        if (is_key_pressed('A')) {
            mouseMode = 'A';
            dragging = false;
            if (!choose_drawing_color("arc")) mouseMode = '0';
        }

        if (mouseMode == 'K' && is_mouse_left_pressed()) {
            Position mouse = get_canvas_mouse_pos();
            if (mouse.x >= 0 && mouse.x < img.W &&
                mouse.y >= 0 && mouse.y < img.H) {
                bucket_fill(mouse.x, mouse.y);
            }
        }

        if (mouseMode != '0' && mouseMode != 'K' && is_mouse_left_pressed()) {
            Position mouse = get_canvas_mouse_pos();
            if (mouse.x >= 0 && mouse.x < img.W && mouse.y >= 0 && mouse.y < img.H) {
                firstX = mouse.x;
                firstY = mouse.y;
                currentX = firstX;
                currentY = firstY;
                save_undo();
                if (mouseMode == 'B' || mouseMode == 'E') {
                    brush_line(img, firstX, firstY, firstX, firstY, brushSize,
                               drawingRed, drawingGreen, drawingBlue);
                }
                dragging = true;
            }
        }

        if (dragging && is_mouse_left_down()) {
            Position mouse = get_canvas_mouse_pos();
            int previousX = currentX;
            int previousY = currentY;
            currentX = mouse.x;
            currentY = mouse.y;
            if (currentX < 0) currentX = 0;
            if (currentX >= img.W) currentX = img.W - 1;
            if (currentY < 0) currentY = 0;
            if (currentY >= img.H) currentY = img.H - 1;
            if (mouseMode == 'B' || mouseMode == 'E') {
                brush_line(img, previousX, previousY, currentX, currentY, brushSize,
                           drawingRed, drawingGreen, drawingBlue);
            }
        }

        if (dragging && !is_mouse_left_down()) {
            Position mouse = get_canvas_mouse_pos();
            int previousX = currentX;
            int previousY = currentY;
            currentX = mouse.x;
            currentY = mouse.y;
            if (currentX < 0) currentX = 0;
            if (currentX >= img.W) currentX = img.W - 1;
            if (currentY < 0) currentY = 0;
            if (currentY >= img.H) currentY = img.H - 1;

            if (mouseMode == 'B' || mouseMode == 'E') {
                brush_line(img, previousX, previousY, currentX, currentY, brushSize,
                           drawingRed, drawingGreen, drawingBlue);
            }

            int startX = firstX;
            int startY = firstY;
            int endX = currentX;
            int endY = currentY;

            if (startX > endX) {
                int temp = startX;
                startX = endX;
                endX = temp;
            }
            if (startY > endY) {
                int temp = startY;
                startY = endY;
                endY = temp;
            }

            int width = endX - startX + 1;
            int height = endY - startY + 1;

            if (mouseMode == 'B') {
                brush_line(img, currentX, currentY, currentX, currentY, brushSize,
                           drawingRed, drawingGreen, drawingBlue);
                cout << "Brush stroke completed.\n";
            } else if (mouseMode == 'E') {
                brush_line(img, currentX, currentY, currentX, currentY, brushSize, 255, 255, 255);
                cout << "Erasing completed.\n";
            } else if (mouseMode == 'R') {
                rectangle(img, startX, startY, width, height, drawingRed, drawingGreen, drawingBlue);
                cout << "Rectangle drawn.\n";
            } else if (mouseMode == '1') {
                int dx = currentX - firstX;
                int dy = currentY - firstY;
                if (dx < 0) dx = -dx;
                if (dy < 0) dy = -dy;
                int radius = dx;
                if (dy > radius) radius = dy;
                circle(img, firstX, firstY, radius, drawingRed, drawingGreen, drawingBlue);
                cout << "Circle drawn.\n";
            } else if (mouseMode == 'S') {
                int dx = currentX - firstX;
                int dy = currentY - firstY;
                if (dx < 0) dx = -dx;
                if (dy < 0) dy = -dy;
                int size = dx;
                if (dy > size) size = dy;
                shape(img, 3, firstX, firstY, size, drawingRed, drawingGreen, drawingBlue);
                cout << "Diamond drawn.\n";
            } else if (mouseMode == '3') {
                int dx = currentX - firstX;
                int dy = currentY - firstY;
                if (dx < 0) dx = -dx;
                if (dy < 0) dy = -dy;
                int size = dx;
                if (dy > size) size = dy;
                triangle(img, firstX, firstY, size, drawingRed, drawingGreen, drawingBlue);
                cout << "Triangle drawn.\n";
            } else if (mouseMode == 'C') {
                if (crop(img, startX, startY, width, height)) cout << "Image cropped successfully.\n";
                else cout << "Invalid crop area.\n";
            } else if (mouseMode == 'L') {
                line(img, firstX, firstY, currentX, currentY, drawingRed, drawingGreen, drawingBlue);
                cout << "Line drawn.\n";
            } else if (mouseMode == 'A') {
                int dx = currentX - firstX;
                int dy = currentY - firstY;
                if (dx < 0) dx = -dx;
                if (dy < 0) dy = -dy;
                int radius = dx;
                if (dy > radius) radius = dy;
                arc(img, firstX, firstY, radius, drawingRed, drawingGreen, drawingBlue);
                cout << "Arc drawn.\n";
            }

            dragging = false;
            mouseMode = '0';
            firstX = -1;
            firstY = -1;
        }

        if (is_key_pressed('G')) {
            save_undo();
            grey(img);
            cout << "Grey effect applied.\n";
        }
        if (is_key_pressed('D')) {
            save_undo();
            red(img);
            cout << "Red effect applied.\n";
        }
        if (is_key_pressed('H')) {
            start_tint_entry();
            continue;
        }
        if (is_key_pressed('N')) {
            int thickness = read_number("Enter border thickness: ");
            if (thickness > 0) {
                save_undo();
                border(img, thickness, 255, 255, 255);
                cout << "White border added.\n";
            } else cout << "Thickness must be positive.\n";
        }
        if (is_key_pressed('O')) {
            save_undo();
            border(img, 10, 255, 255, 255);
            cout << "White border added.\n";
        }
        if (is_key_pressed('F')) {
            save_undo();
            frame(img, 8, 255, 0, 0);
            cout << "Red frame added.\n";
        }
        if (is_key_pressed('M')) {
            save_undo();
            mirror(img);
            cout << "Image mirrored.\n";
        }
        if (is_key_pressed('T')) {
            stretchMode = true;
            stretchWidth = img.W;
            stretchHeight = img.H;
            stretchEditing = '0';
            cout << "Use the on-window width and height fields, then click APPLY.\n";
        }
        if (is_key_pressed('[')) {
            double factor;
            cout << "Enter reduction factor: ";
            cin >> factor;
            if (factor > 0.0 && factor < 1.0) {
                save_undo();
                if (scale(img, factor)) cout << "Image reduced.\n";
                else cout << "Could not reduce image.\n";
            } else cout << "Factor must be between 0 and 1.\n";
        }
        if (is_key_pressed(']')) {
            double factor;
            cout << "Enter enlargement factor: ";
            cin >> factor;
            if (factor > 1.0 && img.H * factor <= 880 && img.W * factor <= 1000) {
                save_undo();
                if (scale(img, factor)) cout << "Image enlarged.\n";
                else cout << "Could not enlarge image.\n";
            } else cout << "Factor must be greater than 1.\n";
        }
        if (is_key_pressed('X')) {
            start_text_entry();
        }
        if (is_key_pressed('V')) {
            if (save_bmp(img, outputFile)) cout << "Image saved as output.bmp.\n";
            else cout << "Could not save image.\n";
        }
    }

    clear_history(undoStack, undoCount);
    clear_history(redoStack, redoCount);
    return 0;
}
