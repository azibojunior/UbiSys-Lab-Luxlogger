// UIDraw.h - small drawing helpers for the day graph
#ifndef UIDRAW_H
#define UIDRAW_H

#include <stdint.h>

// Draws a filled bar that grows upwards: its bottom row is yBottom.
void UIDraw_Bar(int16_t x, int16_t yBottom, int16_t width, int16_t height);

// Draws a small dot of 2 pixels (used for an hour without data).
void UIDraw_Dot(int16_t x, int16_t y);

#endif
