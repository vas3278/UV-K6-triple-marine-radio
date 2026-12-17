#ifndef BSP_UART_H
#define BSP_UART_H
#include "bsp_mmio.h"
#include "diag_events.h"
typedef struct {const bsp_mmio *io;uint32_t baud,clock_hz;uint8_t ready;} bsp_uart;
int bsp_uart6_init(bsp_uart *,const bsp_mmio *,uint32_t,uint32_t);
size_t bsp_uart6_drain(bsp_uart *,diag_log *,size_t);
#endif
