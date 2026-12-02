#include "app.h"
#include "font8x16.h"
static void cmd(uint8_t c) { *(volatile uint16_t*)0x6c000000=c; }
static void data(uint16_t d) { *(volatile uint16_t*)0x6c000080=d; }
void lcd_send_cmd_data(uint8_t cmd_val, const uint8_t *p, uint8_t n)
{
    cmd(cmd_val);
    for(uint8_t i=0;i<n;i++)
    {
        data(p[i]);
    }
}

void panel_init(void)
{
    HAL_Delay(50);
    lcd_send_cmd_data(0xCF, (uint8_t[]){0x00,0xC1,0x30}, 3);
    lcd_send_cmd_data(0xED, (uint8_t[]){0x64,0x03,0x12,0x81},4);
    lcd_send_cmd_data(0xE8, (uint8_t[]){0x85,0x10,0x7A},3);
    lcd_send_cmd_data(0xCB, (uint8_t[]){0x39,0x2C,0x00,0x34,0x02},5);
    lcd_send_cmd_data(0xF7, (uint8_t[]){0x20},1);
    lcd_send_cmd_data(0xEA, (uint8_t[]){0x00,0x00},2);
    lcd_send_cmd_data(0xC0, (uint8_t[]){0x1B},1);
    lcd_send_cmd_data(0xC1, (uint8_t[]){0x01},1);
    lcd_send_cmd_data(0xC5, (uint8_t[]){0x30,0x30},2);
    lcd_send_cmd_data(0xC7, (uint8_t[]){0xB7},1);
    lcd_send_cmd_data(0x36, (uint8_t[]){0x68},1);
    lcd_send_cmd_data(0x3A, (uint8_t[]){0x55},1);
    lcd_send_cmd_data(0xB1, (uint8_t[]){0x00,0x1A},2);
    lcd_send_cmd_data(0xB6, (uint8_t[]){0x0A,0xA2},2);
    lcd_send_cmd_data(0xF2, (uint8_t[]){0x00},1);
    lcd_send_cmd_data(0x26, (uint8_t[]){0x01},1);
    lcd_send_cmd_data(0xE0, (uint8_t[]){0x0F,0x2A,0x28,0x08,0x0E,0x08,0x54,0xA9,0x43,0x0A,0x0F,0x00,0x00,0x00,0x00},15);
    lcd_send_cmd_data(0xE1, (uint8_t[]){0x00,0x15,0x17,0x07,0x11,0x06,0x2B,0x56,0x3C,0x05,0x10,0x0F,0x3F,0x3F,0x0F},15);

    cmd(0x11);
    HAL_Delay(120);
    cmd(0x29);
}


static void window(int x,int y,int w,int h) {
    cmd(0x2a);data(x>>8);data(x);data((x+w-1)>>8);data(x+w-1);
    cmd(0x2b);data(y>>8);data(y);data((y+h-1)>>8);data(y+h-1);cmd(0x2c);
}
void Display_Fill(int x,int y,int w,int h,uint16_t color) {
    window(x,y,w,h);for(int i=0;i<w*h;i++)data(color);
}
void Display_Text(int x,int y,const char *s,int scale,uint16_t fg,uint16_t bg) {
    for(;*s && x+8*scale<=320;s++,x+=8*scale) {
        unsigned char c=(unsigned char)*s;if(c<32 || c>126)c='?';
        window(x,y,8*scale,16*scale);
        for(int py=0;py<16*scale;py++)for(int px=0;px<8*scale;px++)
            data((font8x16[c-32][py/scale] & (1<<(px/scale)))?fg:bg);
    }
}
void Display_Init(void) { panel_init();Display_Fill(0,0,320,240,0xffff); }
