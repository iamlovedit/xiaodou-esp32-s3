#pragma once
#include "robot.h"
enum { WIDTH=240, HEIGHT=240, ROWS=20 };
// One strip in host-order RGB565. The caller converts to SPI byte order.
void face_draw(const Face *face, unsigned y, uint16_t *strip);
