// ROLLNO:BSCS26120
#include "picture.h"
#include "helper.h"
#include <fstream>
#include <iostream>
using namespace std;

Picture img; // You can load any bmp image into this Picture struct and display() will show it in a window.

bool load_bmp(char filename[], Picture& img) {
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
    while ( y >= 0 )
    {
        int x = 0;
        while ( x < width) {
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


bool save_bmp(char filename[], Picture& img) {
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
    while ( y >= 0 ) {
        int x = 0;
        while ( x < img.W) {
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
    if (newWidth <= 0 || newWidth > 1000 ||
        newHeight <= 0 || newHeight > 1000) {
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
    if (startX < 0 || startY < 0 ||
        newWidth <= 0 || newWidth > 1000 ||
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
            if (x == start || x == endX - 1 ||
                y == start || y == endY - 1) {
                img.pic[y][x][0] = red;
                img.pic[y][x][1] = green;
                img.pic[y][x][2] = blue;
            }
            x++;
        }
        y++;
    }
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
    }

    cout << "Hold left mouse: paint | Click: print position\n";
    cout << "T: stretch to 800x600 | [ or ]: scale down/up\n";
    cout << "C: crop 200x150 around mouse | B: reload input2.bmp\n";
    cout << "O: add white border | F: add red frame\n";
    cout << "V: save output.bmp | Q: quit\n";

    while (display(img, 60)) {
        // is_key_pressed: true only ONCE per key press
        if (is_key_pressed('Q')) {
            close_display();   // display() returns false next time, so the loop ends
        }
        if (is_key_pressed('T')) {
            stretch(img, 800, 600);
        }
        if (is_key_pressed('[')) {
            scale(img, 0.8);
        }
        if (is_key_pressed(']')) {
            scale(img, 1.25);
        }
        if (is_key_pressed('C')) {
            Position pos = get_mouse_pos();
            int cropWidth = 200;
            int cropHeight = 150;
            int startX = pos.x - cropWidth / 2;
            int startY = pos.y - cropHeight / 2;
            if (startX < 0) startX = 0;
            if (startY < 0) startY = 0;
            if (startX + cropWidth > img.W) startX = img.W - cropWidth;
            if (startY + cropHeight > img.H) startY = img.H - cropHeight;
            if (startX >= 0 && startY >= 0) {
                crop(img, startX, startY, cropWidth, cropHeight);
            }
        }
        if (is_key_pressed('O')) {
            border(img, 10, 255, 255, 255);
        }
        if (is_key_pressed('F')) {
            frame(img, 8, 255, 0, 0);
        }
        if (is_key_pressed('B')) {
            load_bmp(img, inputFile);
        }
        if (is_key_pressed('V')) {
            save_bmp(img, outputFile);
            cout << "Saved output.bmp\n";
        }

        // is_mouse_left_pressed: true only in the one frame the button goes down
        if (is_mouse_left_pressed()) {
            Position pos = get_mouse_pos();
            cout << "Clicked at " << pos.x << ", " << pos.y
                << " after " << get_time() << " seconds\n";
        }

        // is_mouse_left_down: true in EVERY frame while the button is held
        if (is_mouse_left_down()) {
            Position pos = get_mouse_pos();

            // 5x5 patch (25 pixels around cursor), clamped to image bounds
            int dy = -2;
            while (dy <= 2) {
                int dx = -2;
                while (dx <= 2) {
                    int px = pos.x + dx;
                    int py = pos.y + dy;
                    if (px >= 0 && px < img.W && py >= 0 && py < img.H) {
                        img.pic[py][px][0] = 255;
                        img.pic[py][px][1] = 255;
                        img.pic[py][px][2] = 0;
                    }
                    dx++;
                }
                dy++;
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