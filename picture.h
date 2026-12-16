
// ROLLNO:BSCS26120
#ifndef PICTURE_H
#define PICTURE_H

struct Picture {
    unsigned char pic[1000][1000][3];
    int W;
    int H;
};

bool load_bmp(Picture& img, char filename[]);
bool save_bmp(Picture& img, char filename[]);

bool stretch(Picture& img, int newWidth, int newHeight);
bool scale(Picture& img, double factor);
bool crop(Picture& img, int startX, int startY, int newWidth, int newHeight);

void border(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue);
void frame(Picture& img, int thickness, unsigned char red, unsigned char green, unsigned char blue);
void mirror(Picture& img);

void rectangle(Picture& img, int startX, int startY, int width, int height, unsigned char red, unsigned char green, unsigned char blue);

void circle(Picture& img, int centerX, int centerY, int radius, unsigned char red, unsigned char green, unsigned char blue);

void shape(Picture& img, int shapeType, int centerX, int centerY, int size, unsigned char red, unsigned char green, unsigned char blue);

void draw_char(Picture& img, char ch, int startX, int startY, int size, unsigned char red, unsigned char green, unsigned char blue);

void text(Picture& img, const char str[], int startX, int startY, int size, unsigned char red, unsigned char green, unsigned char blue);

int read_number(const char message[]);

void line(Picture& img, int x1, int y1, int x2, int y2, unsigned char red, unsigned char green, unsigned char blue);

void arc(Picture& img, int centerX, int centerY, int radius, unsigned char red, unsigned char green, unsigned char blue);

void triangle(Picture& img, int topX, int topY, int size, unsigned char red, unsigned char green, unsigned char blue);

void tint(Picture& img, int redAmount, int greenAmount, int blueAmount);
void grey(Picture& img);
void red(Picture& img);

#endif
