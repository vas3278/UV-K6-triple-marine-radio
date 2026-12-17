#ifndef DIAG_TFT_H
#define DIAG_TFT_H
#include <stdint.h>
#include <stddef.h>
typedef int (*diag_tft_cmd)(void *,uint8_t,const uint8_t *,size_t);
typedef int (*diag_tft_pixels)(void *,const uint8_t *,size_t);
/* Stock address axes: logical portrait (x,y) -> controller (y,x).
 * Orientation/mirror and offsets require physical validation. */
int diag_tft_window(diag_tft_cmd,void *,unsigned,unsigned,unsigned,unsigned);
int diag_tft_solid(diag_tft_cmd,diag_tft_pixels,void *,unsigned,unsigned,unsigned,unsigned,uint16_t);
#endif
