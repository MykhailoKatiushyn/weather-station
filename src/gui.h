#ifndef GUI_H
#define GUI_H

#include <inttypes.h>
#include "types.h"

void GUI_Init(WeatherStation_t *sys);
void GUI_Update(WeatherStation_t *sys);
void GUI_Select_Theme(WeatherStation_t *sys);
#endif