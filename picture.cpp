#include "helper.h"
#include <fstream>
#include <iostream>

using namespace std;

int main()
{
    ifstream rdr("input2.bmp", ios::binary);
    if (!rdr)
    {
        cout << "Image not found!" << endl;
        return 0;
    }
    cout << "Image opened!" << endl;
    char header[54];
    rdr.read(header, 54);
    Picture* img = new Picture;
    img->W = *(int*)&header[18];
    img->H = *(int*)&header[22];
    rdr.seekg(*(int*)&header[10]);
    int pad = (4 - (img->W * 3) % 4) % 4;
    for (int r = img->H - 1; r >= 0; r--)
    {
        for (int c = 0; c < img->W; c++)
        {
            unsigned char bgr[3];
            rdr.read((char*)bgr, 3);
            img->pic[r][c][0] = bgr[2];
            img->pic[r][c][1] = bgr[1];
            img->pic[r][c][2] = bgr[0];
        }
        rdr.ignore(pad);
    }
    rdr.close();
    cout << "Image loaded!" << endl;
    cout << "Opening display..." << endl;
    while (display(*img, 60)) {}
    cout << "Program ended!" << endl;
    return 0;
}