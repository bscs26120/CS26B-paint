// ROLLNO:BSCS26120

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
char pendingText[100] = "";
int pendingTextSize = 0;
unsigned char textRed = 255;
unsigned char textGreen = 255;
unsigned char textBlue = 255;
unsigned char drawingRed = 255;
unsigned char drawingGreen = 255;
unsigned char drawingBlue = 255;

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
    int colorChoice = 0;
    bool validColor = false;
    cout << "\nChoose color for " << toolName << ":\n"
         << "1. Blue\n"
         << "2. Red\n"
         << "3. White\n"
         << "4. Random\n";

    while (!validColor) {
        if (!read_console_integer("Enter choice (1-4): ", colorChoice)) {
            cout << "Color selection cancelled.\n";
            return false;
        }
        if (colorChoice >= 1 && colorChoice <= 4) validColor = true;
        else cout << "Choose a number from 1 to 4.\n";
    }

    if (colorChoice == 1) {
        drawingRed = 0;
        drawingGreen = 0;
        drawingBlue = 255;
    } else if (colorChoice == 2) {
        drawingRed = 255;
        drawingGreen = 0;
        drawingBlue = 0;
    } else if (colorChoice == 3) {
        drawingRed = 255;
        drawingGreen = 255;
        drawingBlue = 255;
    } else {
        drawingRed = (unsigned char)(rand() % 256);
        drawingGreen = (unsigned char)(rand() % 256);
        drawingBlue = (unsigned char)(rand() % 256);
    }

    const char* colorNames[4] = {"Blue", "Red", "White", "Random"};
    cout << colorNames[colorChoice - 1] << " selected. Drag to draw " << toolName << ".\n";
    return true;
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
    cout << "Enter BMP file name or full path (example: picture.bmp): ";
    cin >> ws;
    cin.getline(filename, maxLength);
    if (filename[0] == '\0') return false;
    return true;
}

void load_picture() {
    char filename[1024];
    if (!ask_bmp_filename(filename, 1024)) {
        cout << "Insert picture cancelled.\n";
        return;
    }

    Picture newPicture;
    if (load_bmp(newPicture, filename)) {
        save_undo();

        int copyWidth = newPicture.W;
        int copyHeight = newPicture.H;
        if (copyWidth > img.W) copyWidth = img.W;
        if (copyHeight > img.H) copyHeight = img.H;

        int sourceStartX = (newPicture.W - copyWidth) / 2;
        int sourceStartY = (newPicture.H - copyHeight) / 2;
        int destinationStartX = (img.W - copyWidth) / 2;
        int destinationStartY = (img.H - copyHeight) / 2;

        int y = 0;
        while (y < copyHeight) {
            int x = 0;
            while (x < copyWidth) {
                int c = 0;
                while (c < 3) {
                    img.pic[destinationStartY + y][destinationStartX + x][c] =
                        newPicture.pic[sourceStartY + y][sourceStartX + x][c];
                    c++;
                }
                x++;
            }
            y++;
        }
        cout << "BMP picture loaded in the center of the canvas.\n";
    } else {
        cout << "Could not open this BMP. Supported: uncompressed 1, 4, 8, 16, or 24-bit BMP up to 1000 x 1000 pixels.\n";
    }
}

int main() {
    srand((unsigned int)time(NULL));

    char outputFile[] = "output.bmp";
    char inputFile[] = "input2.bmp";

    if (load_bmp(img, inputFile)) {
        cout << "Loaded input2.bmp.\n";
    } else {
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
        cout << "Could not load input2.bmp; starting with a blank canvas.\n";
    }

    cout << "\n========== PAINT PROGRAM ==========\n";
    cout << "B : Brush (choose color, then mouse drag)\n";
    cout << "E : Eraser (mouse drag)\n";
    cout << "U : Undo\n";
    cout << "Y : Redo\n";
    cout << "I : Import BMP picture (type file name or full path in the terminal)\n";
    cout << "- / = : Decrease / increase brush size\n";
    cout << "R : Rectangle (choose color, then mouse drag)\n";
    cout << "1 : Circle (choose color, then mouse drag)\n";
    cout << "S : Diamond (choose color, then mouse drag)\n";
    cout << "3 : Triangle (choose color, then mouse drag)\n";
    cout << "C : Crop (mouse drag; no color)\n";
    cout << "L : Line (choose color, then mouse drag)\n";
    cout << "A : Arc (choose color, then mouse drag)\n";
    cout << "X : Write text (terminal prompts, then mouse drag)\n";
    cout << "T : Stretch image\n";
    cout << "[ : Reduce image\n";
    cout << "] : Enlarge image\n";
    cout << "O : White border\n";
    cout << "F : Red frame\n";
    cout << "M : Mirror image\n";
    cout << "G : Grey image\n";
    cout << "D : Red image\n";
    cout << "H : Add tint\n";
    cout << "N : Border thickness\n";
    cout << "V : Save image\n";
    cout << "Q : Quit\n";
    cout << "===================================\n";

    while (display(img, 60)) {
        if (textPlacementMode) {
            if (!textPlacementDragging && is_mouse_left_pressed()) {
                Position mouse = get_mouse_pos();
                if (mouse.x >= 0 && mouse.x < img.W && mouse.y >= 0 && mouse.y < img.H) {
                    textPlacementDragging = true;
                    cout << "Drag to the text position and release the mouse button.\n";
                }
            }

            if (textPlacementDragging && !is_mouse_left_down()) {
                Position mouse = get_mouse_pos();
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
        if (is_key_pressed('I')) load_picture();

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

        if (mouseMode != '0' && is_mouse_left_pressed()) {
            Position mouse = get_mouse_pos();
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
            Position mouse = get_mouse_pos();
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
            Position mouse = get_mouse_pos();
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
            int r = read_number("Enter red amount: ");
            int g = read_number("Enter green amount: ");
            int b = read_number("Enter blue amount: ");
            save_undo();
            tint(img, r, g, b);
            cout << "Tint applied.\n";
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
            int newWidth = read_number("Enter new image width: ");
            int newHeight = read_number("Enter new image height: ");
            if (newWidth > 0 && newWidth <= 1000 && newHeight > 0 && newHeight <= 1000) {
                save_undo();
                if (stretch(img, newWidth, newHeight)) cout << "Image stretched.\n";
                else cout << "Could not stretch image.\n";
            } else cout << "Invalid dimensions. Enter values from 1 to 1000.\n";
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
            if (factor > 1.0) {
                save_undo();
                if (scale(img, factor)) cout << "Image enlarged.\n";
                else cout << "Could not enlarge image.\n";
            } else cout << "Factor must be greater than 1.\n";
        }
        if (is_key_pressed('X')) {
            int colorChoice = 0;
            bool validColor = false;
            cout << "\nChoose text color for X:\n"
                 << "1. Blue\n"
                 << "2. Red\n"
                 << "3. White\n"
                 << "4. Random\n";
            while (!validColor) {
                if (!read_console_integer("Enter choice (1-4): ", colorChoice)) break;
                if (colorChoice >= 1 && colorChoice <= 4) validColor = true;
                else cout << "Choose a number from 1 to 4.\n";
            }
            if (!validColor) {
                cout << "Text entry cancelled.\n";
                continue;
            }

            if (colorChoice == 1) {
                textRed = 0;
                textGreen = 0;
                textBlue = 255;
            } else if (colorChoice == 2) {
                textRed = 255;
                textGreen = 0;
                textBlue = 0;
            } else if (colorChoice == 3) {
                textRed = 255;
                textGreen = 255;
                textBlue = 255;
            } else {
                textRed = (unsigned char)(rand() % 256);
                textGreen = (unsigned char)(rand() % 256);
                textBlue = (unsigned char)(rand() % 256);
            }

            pendingText[0] = '\0';
            cout << "Enter text (letters/numbers, up to 99 characters): ";
            cin >> ws;
            cin.getline(pendingText, 100);
            if (!cin) {
                if (cin.eof()) {
                    cout << "Text entry cancelled.\n";
                    cin.clear();
                    continue;
                }
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Text is too long; use no more than 99 characters.\n";
                continue;
            }

            int size = 0;
            if (!read_console_integer("Enter text size: ", size)) {
                cout << "Text entry cancelled.\n";
                continue;
            }
            if (size <= 0) {
                cout << "Text size must be positive.\n";
                continue;
            }

            pendingTextSize = size;
            textPlacementMode = true;
            cout << "In the image window, drag the mouse and release where the text should start.\n";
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

/*
Build on Windows using MSYS2 UCRT64 with Raylib installed:
g++ -std=c++17 paint.cpp -o paint_app.exe -lraylib -lopengl32 -lgdi32 -lwinmm

Run:
./paint_app.exe
*/