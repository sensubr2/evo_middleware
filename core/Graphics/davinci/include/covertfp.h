/***************************************************************************
File Name: covertfp.h
Description: It contains the prototype for the covert FP functions.
Author: Sindhura
Module/Component: Graphics
Date: 04-01-2010
****************************************************************************/

typedef struct _tag_FingerprintData
{
    uint8_t initialised;
    uint8_t show;
    uint8_t showOnFullscreenOSD;
    uint8_t bpp; /* Bytes Per Pixel */
    uint8_t *dataStart;
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
    void *   tag;
}FingerprintData;

void fingerprint_init(void * tag, uint16_t x, uint16_t y, uint16_t w, uint16_t h, hDavinciCanvas fingerprint_canvas, uint8_t show_on_fullscreenOSD);
void fingerprint_show(uint8_t show);
void fingerprint_deinit(TAG tag);

