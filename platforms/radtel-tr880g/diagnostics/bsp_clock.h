#ifndef BSP_CLOCK_H
#define BSP_CLOCK_H
#include "bsp_mmio.h"
typedef enum {CLOCK_OK,CLOCK_PRECONDITION,CLOCK_WATCHDOG,CLOCK_TIMEOUT,CLOCK_READBACK} bsp_clock_result;
typedef struct {uint32_t core,apb1,apb2;} bsp_clock_profile;
int bsp_watchdog_reload(const bsp_mmio *);
bsp_clock_result bsp_clock_init(const bsp_mmio *,void (*settle)(void *),uint32_t,bsp_clock_profile *);
#endif
