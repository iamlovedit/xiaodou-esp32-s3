#pragma once
#include "robot.h"
void sound_init(void);
void sound_read(int16_t *mono);
void sound_write(const int16_t *mono);
void display_start(void);
void display_offer(Face face);
