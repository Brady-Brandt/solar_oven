#include "FreeMono9pt7b.h"
#include "pico/stdlib.h"
#include "display.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include <stdint.h>
#include "pins.h"
#include "font.h"
#include "FreeMono9pt7b.h"
#include "FreeMono12pt7b.h"
#include "FreeMono18pt7b.h"
#include "FreeMono24pt7b.h"


#define DISPLAY_SLEEP_OUT              0x11
#define DISPLAY_NORMAL_DISPLAY_MODE    0x13
#define DISPLAY_INVERSION              0x21
#define DISPLAY_ON                     0x29
#define DISPLAY_CASET                  0x2A
#define DISPLAY_RASET                  0x2B
#define DISPLAY_MEM_WRITE              0x2C
#define DISPLAY_MADCTL                 0x36
#define DISPLAY_INTEFACE_MODE_CTRL     0xB0
#define DISPLAY_FRMCTR1                0xB1
#define DISPLAY_INVERSION_CTRL         0xB4
#define DISPLAY_BANKING_PORCH_CTRL     0xB5
#define DISPLAY_FUNCTION_CTRL          0xB6
#define DISPLAY_ENTRY_MODE_SET         0xB7
#define DISPLAY_PWR3                   0xC2
#define DISPLAY_VCOM_CTRL              0xC5
#define DISPLAY_POSTIVE_GAMMA_CTRL     0xE0
#define DISPLAY_NEGATIVE_GAMMA_CTRL    0xE1
#define DISPLAY_DOCA                   0xE8
#define DISPLAY_CMD_SET_CTRL           0xF0


#define SPI_BAUDRATE 35000000

#define BUFFER_SIZE 2048
static uint16_t BUFFER[BUFFER_SIZE];


static void display_reset(){
   gpio_put(PIN_LCD_RESET, 0);
   sleep_ms(10);
   gpio_put(PIN_LCD_RESET, 1);
   sleep_ms(150);
}


static void send_cmd(uint8_t cmd){
    gpio_put(PIN_LCD_DC, 0);
    gpio_put(PIN_LCD_CS, 0);
    spi_write_blocking(spi0,&cmd, 1);
    gpio_put(PIN_LCD_CS,1);
}

//starts a write command and opens stream for data
static inline void start_write(){
    gpio_put(PIN_LCD_CS, 0);
    gpio_put(PIN_LCD_DC, 0);
    const uint8_t WRITE = DISPLAY_MEM_WRITE;
    spi_write_blocking(spi0, &WRITE, 1);
    gpio_put(PIN_LCD_DC, 1);
}

static inline void end_write(){
    gpio_put(PIN_LCD_CS, 1);
}

//sends a command along with its parameters
static void send_cmd_with_data(uint8_t cmd, const uint8_t* data, size_t len){
    gpio_put(PIN_LCD_DC, 0);
    gpio_put(PIN_LCD_CS, 0);
    spi_write_blocking(spi0,&cmd, 1);
    gpio_put(PIN_LCD_DC, 1);
    spi_write_blocking(spi0, data, len);
    gpio_put(PIN_LCD_CS, 1);
}


static void write_byte(uint8_t data) {
    gpio_put(PIN_LCD_DC, 1);
    gpio_put(PIN_LCD_CS, 0);
    spi_write_blocking(spi0, &data, 1);
    gpio_put(PIN_LCD_CS, 1);
}


void display_init(){
    spi_init(spi0,SPI_BAUDRATE);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);


    gpio_set_function(PIN_LCD_CLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_LCD_DIN, GPIO_FUNC_SPI);


    gpio_init(PIN_LCD_CS);
    gpio_set_dir(PIN_LCD_CS, GPIO_OUT);
    gpio_init(PIN_LCD_DC);
    gpio_set_dir(PIN_LCD_DC, GPIO_OUT);
    gpio_init(PIN_LCD_RESET);
    gpio_set_dir(PIN_LCD_RESET, GPIO_OUT);

    display_reset();
    send_cmd(DISPLAY_CMD_SET_CTRL);
    write_byte(0xC3);
    send_cmd(DISPLAY_CMD_SET_CTRL);
    write_byte(0x96);

    send_cmd(DISPLAY_MADCTL);
    //0xE8
    write_byte(0xE8);

    // not defined in the data sheet
    // using a lot of the initialization code provided by the manufacturer
    send_cmd(0x3A);
    write_byte(0x05);

    send_cmd(DISPLAY_INTEFACE_MODE_CTRL);
    write_byte(0x80);

    send_cmd(DISPLAY_FUNCTION_CTRL);
    write_byte(0x00);
    write_byte(0x02);

    send_cmd(DISPLAY_BANKING_PORCH_CTRL);
    write_byte(0x02);
    write_byte(0x03);
    write_byte(0x00);
    write_byte(0x04);

    send_cmd(DISPLAY_FRMCTR1);
    write_byte(0x80);
    write_byte(0x10);

    send_cmd(DISPLAY_INVERSION_CTRL);
    write_byte(0x00);

    send_cmd(DISPLAY_ENTRY_MODE_SET);
    write_byte(0xC6);

    send_cmd(DISPLAY_VCOM_CTRL);
    write_byte(0x1C);

    // not defined in the data sheet
    send_cmd(0xE4);
    write_byte(0x31);

    send_cmd(DISPLAY_DOCA);
    write_byte(0x40);
    write_byte(0x8A);
    write_byte(0x00);
    write_byte(0x00);
    write_byte(0x29);
    write_byte(0x19);
    write_byte(0xA5);
    write_byte(0x33);

    send_cmd(DISPLAY_PWR3);
    // not defined in the datasheet
    send_cmd(0xA7);
    send_cmd(DISPLAY_POSTIVE_GAMMA_CTRL);
    write_byte(0xF0);
    write_byte(0x09);
    write_byte(0x13);
    write_byte(0x12);
    write_byte(0x12);
    write_byte(0x2B);
    write_byte(0x3C);
    write_byte(0x44);
    write_byte(0x4B);
    write_byte(0x1B);
    write_byte(0x18);
    write_byte(0x17);
    write_byte(0x1D);
    write_byte(0x21);

    send_cmd(DISPLAY_NEGATIVE_GAMMA_CTRL);
    write_byte(0xF0);
    write_byte(0x09);
    write_byte(0x13);
    write_byte(0x0C);
    write_byte(0x0D);
    write_byte(0x27);
    write_byte(0x3B);
    write_byte(0x44);
    write_byte(0x4D);
    write_byte(0x0B);
    write_byte(0x17);
    write_byte(0x17);
    write_byte(0x1D);
    write_byte(0x21);

    send_cmd(DISPLAY_CMD_SET_CTRL);
    write_byte(0x3C);
    send_cmd(DISPLAY_CMD_SET_CTRL);
    write_byte(0x69);
    send_cmd(DISPLAY_NORMAL_DISPLAY_MODE);
    send_cmd(DISPLAY_SLEEP_OUT);
    send_cmd(DISPLAY_ON);
}



static void set_address_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t data_col[4] = { x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF };
    uint8_t data_row[4] = { y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF };

    send_cmd_with_data(DISPLAY_CASET, data_col, 4);
    send_cmd_with_data(DISPLAY_RASET, data_row, 4);
}


void display_draw_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color){
    if(w == 0 || h == 0) return;

    set_address_window(x,y,x + w - 1,y + h - 1);

    start_write(); 

    uint32_t pixels = (uint32_t)w * h;

    color = __builtin_bswap16(color);

    uint16_t buffer_len = 0;
    for(uint32_t i = 0; i < pixels; i++) {
        BUFFER[buffer_len++] = color;
        if(buffer_len == BUFFER_SIZE){
            spi_write_blocking(spi0, (uint8_t*)BUFFER, buffer_len * sizeof(BUFFER[0]));
            buffer_len = 0;
        }
    }
    if(buffer_len != 0)
        spi_write_blocking(spi0, (uint8_t*)BUFFER, buffer_len * sizeof(BUFFER[0]));

    end_write();
}


void display_get_text_size(char* text, FontSize size, uint16_t* w, uint8_t* h, uint8_t* lower){
    GFXfont font;
    switch (size) {
        case FONT_9PT:
            font = FreeMono9pt7b;
            break;
        case FONT_12PT:
            font = FreeMono12pt7b;
            break;
        case FONT_18PT:
            font = FreeMono18pt7b;
            break;
        case FONT_24PT:
            font = FreeMono24pt7b;
            break;
        default:
            font = FreeMono9pt7b; 
    }


    uint16_t width = 0;
    int16_t height = 0;
    int8_t l = 0;
    while(*text){
        char c = *text++;
        GFXglyph glyph = font.glyph[c - font.first];
        if(glyph.yOffset < height) height = glyph.yOffset;
        if(glyph.yOffset + glyph.height > l) l = glyph.yOffset + glyph.height;
        width += glyph.xAdvance;
    }

    *w = width;
    *h = (uint8_t)(-height);
    *lower = l;
}


void display_draw_text(const char* text, uint16_t x, uint16_t y, uint16_t color, FontSize size){
    GFXfont font;
    switch (size) {
        case FONT_9PT:
            font = FreeMono9pt7b;
            break;
        case FONT_12PT:
            font = FreeMono12pt7b;
            break;
        case FONT_18PT:
            font = FreeMono18pt7b;
            break;
        case FONT_24PT:
            font = FreeMono24pt7b;
            break;
        default:
            font = FreeMono9pt7b;
    }

    while(*text){
        char c = *text++;
        GFXglyph glyph = font.glyph[c - font.first];
        uint8_t *bitmap = font.bitmap;

        uint16_t bitmap_offset = glyph.bitmapOffset;
        uint8_t current_byte = 0, bit = 0;

        for (uint8_t row = 0; row < glyph.height; row++) {
            for (uint8_t col = 0; col < glyph.width; col++) {
                if (!(bit++ & 7)) {
                    current_byte = bitmap[bitmap_offset++];
                }
                if (current_byte & 0x80) {
                    // TODO OPTIMIZE THIS
                    display_draw_box(x + (glyph.xOffset + col), y + (glyph.yOffset + row),
                            1, 1, color);
                }
                current_byte <<= 1;
            }
        }
        x += glyph.xAdvance;
    }
}


void display_draw_circle(int x0, int y0, int r, uint16_t color){
    int x = r;
    int y = 0;
    int err = 0;

    while (x >= y)
    {
        display_draw_box(x0 + x, y0 + y, 1,1,color);
        display_draw_box(x0 + y, y0 + x,1,1,color);
        display_draw_box(x0 - y, y0 + x,1,1,color);
        display_draw_box(x0 - x, y0 + y,1,1,color);
        display_draw_box(x0 - x, y0 - y, 1,1,color);
        display_draw_box(x0 - y, y0 - x, 1,1,color);
        display_draw_box(x0 + y, y0 - x, 1,1,color);
        display_draw_box(x0 + x, y0 - y,1,1,color);

        y++;

        if (err <= 0)
        {
            err += 2*y + 1;
        }
        else
        {
            x--;
            err -= 2*x + 1;
        }
    }
}


void display_draw_image(const uint16_t* data, uint16_t x, uint16_t y, uint16_t w, uint16_t h){
    set_address_window(x,y,x + w - 1,y + h - 1);
    start_write();
    spi_write_blocking(spi0, (uint8_t*)data, 2 * w * h);
    end_write();
}
