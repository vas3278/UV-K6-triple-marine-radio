#ifndef BSP_RF_H
#define BSP_RF_H
#include "bsp_mmio.h"
typedef struct {const bsp_mmio *io;void (*delay_us)(void *,unsigned);uint8_t ready;} bsp_rf;
/* Diagnostic-only bus. Requires serialized access, verified clocks/board and external LOW requests. */
int bsp_rf_prepare(bsp_rf *,const bsp_mmio *,void (*)(void *,unsigned));
int bsp_rf_read(void *,unsigned,uint8_t,uint16_t *);
int bsp_rf_off_write(void *,unsigned,uint8_t,uint16_t);
#endif
