// ROLLNO:BSCS26120
#ifndef PICTURE_H
#define PICTURE_H

struct Picture {
    unsigned char pic[1000][1000][3];
    int W;
    int H;
};
bool load_bmp(Picture& img,  char* fileName);
bool save_bmp(Picture& img, char* fileName);
bool stretch(Picture& img, int newWidth, int newHeight);
bool scale(Picture& img, double factor);
bool crop(Picture& img, int startX, int startY, int newWidth, int newHeight);
void border(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue);
void frame(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue);

#endif // PICTURE_H