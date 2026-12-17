#include "bsp_clock.h"
#define CRM 0x40023800u
static uint32_t rd(const bsp_mmio *m,uint32_t a){return m->read(m->ctx,a);}
static void wr(const bsp_mmio *m,uint32_t a,uint32_t v){m->write(m->ctx,a,v);}
static void mod(const bsp_mmio *m,uint32_t a,uint32_t mask,uint32_t v){wr(m,a,(rd(m,a)&~mask)|v);}
int bsp_watchdog_reload(const bsp_mmio *m){
 if((rd(m,CRM+0x40)&(1u<<11))&&(rd(m,0x40002c00u)&0x80u))return -1;
 if((rd(m,0x4000300cu)&7u)||(rd(m,0x40003010u)&0xfffu)!=0xfffu)return -1;
 unsigned div=rd(m,0x40003004u)&7u,load=rd(m,0x40003008u)&0xfffu;
 if(div>6||(4u<<div)*(load+1u)<4096u)return -1;
 wr(m,0x40003000u,0xaaaau);return 0;
}
static bsp_clock_result wait(const bsp_mmio *m,uint32_t a,uint32_t mask,uint32_t v,uint32_t budget){
 for(uint32_t i=0;i<budget;i++){
  if((rd(m,a)&mask)==v)return CLOCK_OK;
  if(!(i&255u)&&bsp_watchdog_reload(m))return CLOCK_WATCHDOG;
 }
 return CLOCK_TIMEOUT;
}
#define WAIT(a,mk,v) do {bsp_clock_result e=wait(m,a,mk,v,budget);if(e!=CLOCK_OK)return e;}while(0)
bsp_clock_result bsp_clock_init(const bsp_mmio *m,void (*settle)(void *),uint32_t budget,bsp_clock_profile *out){
 if(!out)return CLOCK_PRECONDITION;
 *out=(bsp_clock_profile){0};
 if(!m||!m->read||!m->write||!settle||!budget||budget>100000u)return CLOCK_PRECONDITION;
 /* Only after successful CPU takeover and external-low readback. */
 if(bsp_mmio_check_low(m,2,0x8030)||bsp_mmio_check_low(m,1,0x800)||bsp_mmio_check_low(m,5,0x100)||bsp_mmio_check_low(m,0,0x10))return CLOCK_PRECONDITION;
 if((rd(m,CRM+0x40)&0xc000u)||(rd(m,CRM+0x20)&0xc000u)!=0xc000u)return CLOCK_PRECONDITION;
 if(bsp_watchdog_reload(m))return CLOCK_WATCHDOG;
 mod(m,0x40023c00u,0x157u,0x154u);
 mod(m,CRM+0x40,0,1u<<28);
 if(!(rd(m,CRM+0x40)&(1u<<28)))return CLOCK_READBACK;
 mod(m,0x40007010u,0x13u,3u);
 mod(m,CRM+0xa4,0x30u,0x30u);
 mod(m,CRM,1u<<19,1u);WAIT(CRM,2,2);
 mod(m,CRM+0xa4,7u<<16,4u<<16);settle(m->ctx);
 mod(m,CRM+0xa0,0,1u<<14);mod(m,CRM+0xa0,0,1u<<12);mod(m,CRM+0xa0,1u<<14,0);
 mod(m,CRM+8,3,0);WAIT(CRM+8,12,0);
 mod(m,CRM,1u<<24,0);WAIT(CRM,1u<<25,0);
 mod(m,CRM+0xa4,7u<<16,0);
 mod(m,CRM+8,(15u<<4)|(7u<<10)|(7u<<13),4u<<10);
 const uint32_t pllmask=(1u<<22)|(0x1ffu<<6)|15u|(7u<<16);
 mod(m,CRM+4,pllmask,0x31801u);
 wr(m,CRM+0xc,0x009f0000u);
 mod(m,CRM,0,1u<<24);WAIT(CRM,1u<<25,1u<<25);
 mod(m,CRM+8,3,2);WAIT(CRM+8,12,8);
 mod(m,CRM+0xa4,0x30u,0);
 if((rd(m,CRM+4)&pllmask)!=0x31801u||(rd(m,CRM+8)&0xfcffu)!=0x100au||
    (rd(m,CRM+0xa0)&0x5000u)!=0x1000u||(rd(m,CRM+0xa4)&0x70030u))return CLOCK_READBACK;
 if(bsp_watchdog_reload(m))return CLOCK_WATCHDOG;
 /* SPI reset intentionally retained until individual drivers own CS. */
 *out=(bsp_clock_profile){48000000u,24000000u,48000000u};return CLOCK_OK;
}
