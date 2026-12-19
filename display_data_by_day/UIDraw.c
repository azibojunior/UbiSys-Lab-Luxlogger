// UIDraw.c - small drawing helpers for the day graph
#include "UIDraw.h"
#include "SH1101A.h"       // PutPixel() and SetColor() from the professor's display driver

void UIDraw_Bar(int16_t x, int16_t yBottom, int16_t width, int16_t height)
{
    int16_t column, row;

    SetColor(WHITE);
    for (column = 0; column < width; column++) {
        for (row = 0; row < height; row++) {
            PutPixel(x + column, yBottom - row);
        }
    }
}

void UIDraw_Dot(int16_t x, int16_t y)
{
    SetColor(WHITE);
    PutPixel(x, y);
    PutPixel(x + 1, y);
}
