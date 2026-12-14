// ROLLNO:BSCS26120
#include "picture.h"
#include "helper.h"
#include <fstream>
#include <iostream>
using namespace std;

Picture img;

bool load_bmp(Picture& img, char filename[]) {
    ifstream file(filename, ios::binary);
    if (!file) {
        return false;
    }

    unsigned char header[54];
    file.read((char*)header, 54);

    if (header[0] != 'B' || header[1] != 'M') {
        file.close();
        return false;
    }

    int width = header[18] + header[19] * 256;
    int height = header[22] + header[23] * 256;

    if (width <= 0 || width > 1000 || height <= 0 || height > 1000) {
        file.close();
        return false;
    }

    img.W = width;
    img.H = height;

    int padding = (4 - (width * 3) % 4) % 4;
    int y = height - 1;
    while (y >= 0) {
        int x = 0;
        while (x < width) {
            unsigned char bgr[3];
            file.read((char*)bgr, 3);

            img.pic[y][x][0] = bgr[2];
            img.pic[y][x][1] = bgr[1];
            img.pic[y][x][2] = bgr[0];
            x++;
        }

        file.ignore(padding);
        y--;
    }

    file.close();
    return true;
}

bool save_bmp(Picture& img, char filename[]) {
    ofstream file(filename, ios::binary);
    if (!file) {
        return false;
    }

    int padding = (4 - (img.W * 3) % 4) % 4;
    int dataSize = (img.W * 3 + padding) * img.H;
    int fileSize = 54 + dataSize;

    unsigned char header[54] = {0};
    header[0] = 'B';
    header[1] = 'M';

    header[2] = fileSize % 256;
    header[3] = (fileSize / 256) % 256;
    header[4] = (fileSize / 65536) % 256;

    header[10] = 54;
    header[14] = 40;

    header[18] = img.W % 256;
    header[19] = img.W / 256;

    header[22] = img.H % 256;
    header[23] = img.H / 256;

    header[26] = 1;
    header[28] = 24;

    header[34] = dataSize % 256;
    header[35] = (dataSize / 256) % 256;
    header[36] = (dataSize / 65536) % 256;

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
    if (newWidth <= 0 || newWidth > 1000 || newHeight <= 0 || newHeight > 1000) {
        return false;
    }
    if (img.W <= 0 || img.H <= 0) {
        return false;
    }

    Picture* newPicture = new Picture;
    int y = 0;
    while (y < newHeight) {
        int sourceY = y * img.H / newHeight;
        int x = 0;
        while (x < newWidth) {
            int sourceX = x * img.W / newWidth;
            newPicture->pic[y][x][0] = img.pic[sourceY][sourceX][0];
            newPicture->pic[y][x][1] = img.pic[sourceY][sourceX][1];
            newPicture->pic[y][x][2] = img.pic[sourceY][sourceX][2];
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
    if (factor <= 0.0) {
        return false;
    }

    int newWidth = (int)(img.W * factor);
    int newHeight = (int)(img.H * factor);
    if (newWidth < 1) {
        newWidth = 1;
    }
    if (newHeight < 1) {
        newHeight = 1;
    }

    return stretch(img, newWidth, newHeight);
}

bool crop(Picture& img, int startX, int startY, int newWidth, int newHeight) {
    if (startX < 0 || startY < 0 || newWidth <= 0 || newWidth > 1000 ||
        newHeight <= 0 || newHeight > 1000 ||
        startX + newWidth > img.W || startY + newHeight > img.H) {
        return false;
    }

    Picture* newPicture = new Picture;
    int y = 0;
    while (y < newHeight) {
        int x = 0;
        while (x < newWidth) {
            newPicture->pic[y][x][0] = img.pic[startY + y][startX + x][0];
            newPicture->pic[y][x][1] = img.pic[startY + y][startX + x][1];
            newPicture->pic[y][x][2] = img.pic[startY + y][startX + x][2];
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
    if (thickness <= 0) {
        return;
    }

    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            if (x < thickness || x >= img.W - thickness ||
                y < thickness || y >= img.H - thickness) {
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
    if (thickness <= 0) {
        return;
    }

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

void rectangle(Picture& img, int startX, int startY, int width, int height, unsigned char red, unsigned char green, unsigned char blue) {
    if (width <= 0 || height <= 0) {
        return;
    }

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

void circle(Picture& img, int centerX, int centerY, int radius, unsigned char red, unsigned char green, unsigned char blue) {
    if (radius <= 0) {
        return;
    }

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

void shape(Picture& img, int shapeType, int centerX, int centerY, int size, unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) {
        return;
    }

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
                if (absX < 0) {
                    absX = -absX;
                }
                if (absY < 0) {
                    absY = -absY;
                }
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

void draw_char(Picture& img, char ch, int startX, int startY, int size, unsigned char red, unsigned char green, unsigned char blue) {
    if (ch >= 'a' && ch <= 'z') {
        ch = ch - 'a' + 'A';
    }

    int index;
    if (ch >= 'A' && ch <= 'Z') {
        index = ch - 'A';
    } else if (ch >= '0' && ch <= '9') {
        index = 26 + ch - '0';
    } else {
        return;
    }

    static const int font[36][7] = {
        {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
        {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
        {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
        {14, 17, 16, 23, 17, 17, 14}, {17, 17, 17, 31, 17, 17, 17},
        {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12},
        {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
        {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
        {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
        {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
        {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
        {17, 17, 17, 21, 21, 27, 17}, {17, 17, 10, 4, 10, 17, 17},
        {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31},
        {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
        {14, 17, 1, 6, 8, 16, 31}, {30, 1, 1, 14, 1, 1, 30},
        {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14},
        {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
        {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14}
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

void text(Picture& img, const char str[], int startX, int startY, int size, unsigned char red, unsigned char green, unsigned char blue) {
    if (size <= 0) {
        return;
    }

    int cursorX = startX;
    int i = 0;
    while (str[i] != '\0') {
        draw_char(img, str[i], cursorX, startY, size, red, green, blue);
        cursorX += 6 * size;
        i++;
    }
}

void read_coordinates(int& x, int& y) {
    cout << "Enter X coordinate: ";
    cin >> x;
    cout << "Enter Y coordinate: ";
    cin >> y;
}

int main() {
    char inputFile[] = "input2.bmp";
    char outputFile[] = "output.bmp";

    if (!load_bmp(img, inputFile)) {
        img.W = 400;
        img.H = 300;

        int y = 0;
        while (y < img.H) {
            int x = 0;
            while (x < img.W) {
                img.pic[y][x][0] = 30;
                img.pic[y][x][1] = 120;
                img.pic[y][x][2] = 220;
                x++;
            }
            y++;
        }
        cout << "input2.bmp was not found. A blank image was created.\n";
    }

    cout << "\n========== PAINT PROGRAM ==========\n";
    cout << "R: Draw rectangle (enter position, width and height)\n";
    cout << "1: Draw circle (enter center and radius)\n";
    cout << "S: Draw diamond (enter center and size)\n";
    cout << "X: Write text (enter position, text and size)\n";
    cout << "T: Stretch image (enter new width and height)\n";
    cout << "[ : Reduce image (enter factor between 0 and 1)\n";
    cout << "] : Enlarge image (enter factor greater than 1)\n";
    cout << "C: Crop image (enter center and crop width and height)\n";
    cout << "O: Add white border\n";
    cout << "F: Add red frame\n";
    cout << "M: Mirror image\n";
    cout << "B: Reload input2.bmp\n";
    cout << "V: Save as output.bmp\n";
    cout << "Q: Quit\n";
    cout << "===================================\n";

    while (display(img, 60)) {
        if (is_key_pressed('Q')) {
            close_display();
        }

        if (is_key_pressed('R')) {
            int startX, startY, width, height;

            cout << "\nEnter rectangle position:\n";
            read_coordinates(startX, startY);
            cout << "\nEnter rectangle width: ";
            cin >> width;
            cout << "Enter rectangle height: ";
            cin >> height;

            if (width > 0 && height > 0) {
                rectangle(img, startX, startY, width, height, 0, 255, 0);
                cout << "Green rectangle drawn.\n";
            } else {
                cout << "Width and height must be positive.\n";
            }
        }

        if (is_key_pressed('1')) {
            int centerX, centerY, radius;

            cout << "\nEnter circle center:\n";
            read_coordinates(centerX, centerY);
            cout << "\nEnter circle radius: ";
            cin >> radius;

            if (radius > 0) {
                circle(img, centerX, centerY, radius, 255, 0, 255);
                cout << "Magenta circle drawn.\n";
            } else {
                cout << "Radius must be positive.\n";
            }
        }

        if (is_key_pressed('S')) {
            int centerX, centerY, size;

            cout << "\nEnter diamond center:\n";
            read_coordinates(centerX, centerY);
            cout << "\nEnter diamond size: ";
            cin >> size;

            if (size > 0) {
                shape(img, 3, centerX, centerY, size, 0, 255, 255);
                cout << "Cyan diamond drawn.\n";
            } else {
                cout << "Size must be positive.\n";
            }
        }

        if (is_key_pressed('X')) {
            int startX, startY;
            char userText[100];
            int textSize;

            cout << "\nEnter text position:\n";
            read_coordinates(startX, startY);
            cout << "\nEnter your text (maximum 99 characters): ";
            cin >> ws;
            cin.getline(userText, 100);

            cout << "Enter text size: ";
            cin >> textSize;

            if (textSize > 0) {
                text(img, userText, startX, startY, textSize, 255, 255, 255);
                cout << "White text drawn.\n";
            } else {
                cout << "Text size must be positive.\n";
            }
        }

        if (is_key_pressed('T')) {
            int newWidth, newHeight;

            cout << "\nEnter new image width (maximum 1000): ";
            cin >> newWidth;
            cout << "Enter new image height (maximum 1000): ";
            cin >> newHeight;

            if (stretch(img, newWidth, newHeight)) {
                cout << "Image size changed.\n";
            } else {
                cout << "Invalid image dimensions.\n";
            }
        }

        if (is_key_pressed('[')) {
            double factor;

            cout << "\nEnter reduction factor (greater than 0 and less than 1): ";
            cin >> factor;

            if (factor > 0.0 && factor < 1.0 && scale(img, factor)) {
                cout << "Image reduced.\n";
            } else {
                cout << "Enter a factor greater than 0 and less than 1.\n";
            }
        }

        if (is_key_pressed(']')) {
            double factor;

            cout << "\nEnter enlargement factor (greater than 1): ";
            cin >> factor;

            if (factor > 1.0 && scale(img, factor)) {
                cout << "Image enlarged.\n";
            } else {
                cout << "Enter a factor greater than 1.\n";
            }
        }

        if (is_key_pressed('C')) {
            int centerX, centerY, cropWidth, cropHeight;

            cout << "\nEnter crop center:\n";
            read_coordinates(centerX, centerY);
            cout << "\nEnter crop width: ";
            cin >> cropWidth;
            cout << "Enter crop height: ";
            cin >> cropHeight;

            int startX = centerX - cropWidth / 2;
            int startY = centerY - cropHeight / 2;

            if (startX < 0) startX = 0;
            if (startY < 0) startY = 0;
            if (startX + cropWidth > img.W) startX = img.W - cropWidth;
            if (startY + cropHeight > img.H) startY = img.H - cropHeight;

            if (crop(img, startX, startY, cropWidth, cropHeight)) {
                cout << "Image cropped.\n";
            } else {
                cout << "Invalid crop size.\n";
            }
        }

        if (is_key_pressed('O')) {
            border(img, 10, 255, 255, 255);
            cout << "White border added.\n";
        }

        if (is_key_pressed('F')) {
            frame(img, 8, 255, 0, 0);
            cout << "Red frame added.\n";
        }

        if (is_key_pressed('M')) {
            mirror(img);
            cout << "Image mirrored.\n";
        }

        if (is_key_pressed('B')) {
            if (load_bmp(img, inputFile)) {
                cout << "Original image loaded again.\n";
            } else {
                cout << "Could not load input2.bmp.\n";
            }
        }

        if (is_key_pressed('V')) {
            if (save_bmp(img, outputFile)) {
                cout << "Image saved as output.bmp.\n";
            } else {
                cout << "Could not save output.bmp.\n";
            }
        }
    }

    return 0;
}

/*
Build and run on Windows (in the w64devkit terminal that comes with the raylib installer):
g++ paint.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./paint_app.exe

Build and run on macOS:
g++ -std=c++17 paint.cpp helper.cpp -o paint_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./paint_app

Build and run on Linux:
g++ -std=c++17 -O2 paint.cpp helper.cpp -o paint_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./paint_app
*/