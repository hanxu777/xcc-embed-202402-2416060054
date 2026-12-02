#ifndef APP_H
#define APP_H
#include "main.h"
void App_Init(void);
void App_Task(void);
void Display_Init(void);
void Display_Text(int x, int y, const char *text, int scale, uint16_t fg, uint16_t bg);
void Display_Fill(int x, int y, int w, int h, uint16_t color);
int Clock_Valid(const uint8_t packet[7]);
#endif
