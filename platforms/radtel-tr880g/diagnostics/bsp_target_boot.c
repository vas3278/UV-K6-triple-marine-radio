/* Target composition, deliberately not entered by the link-check vector. */
#include "bsp_target.h"
#include <stdio.h>
static bsp_boot boot;
static uint32_t beat,sequence;
_Static_assert(sizeof(bsp_boot)<18000,"BSP state budget");
static int cpu(void *c,bsp_identity *i){(void)c;return bsp_target_prepare(i);}
static int low(void *c){
 (void)c;
 const unsigned ports[]={2,1,5,0};const uint16_t masks[]={0x8030,0x800,0x100,0x10};
 for(unsigned i=0;i<4;i++)if(bsp_mmio_low(&bsp_target_mmio,ports[i],masks[i]))return -1;
 return 0;
}
static void settle(void *c){(void)c;__asm volatile(".rept 40\n nop\n .endr\n dsb\n isb" ::: "memory");}
static int clocks(void *c,bsp_clock_profile *p){(void)c;return bsp_clock_init(&bsp_target_mmio,settle,100000,p);}
static void delay(void *c,unsigned us){
 (void)c;
 /* At nominal 48 MHz, at least 48 CPU cycles per requested us.
    Counted instructions, no dependency on an inherited DWT configuration. */
 for(unsigned n=0;n<us;n++)for(unsigned i=0;i<48;i++)__asm volatile("nop" ::: "memory");
}
static int rf_bus(void *c,bsp_rf *r){(void)c;return bsp_rf_prepare(r,&bsp_target_mmio,delay);}
static int off(void *c,bsp_rf *r){(void)c;const bsp_io io={.ctx=r,.rf_read=bsp_rf_read,.rf_write=bsp_rf_off_write};return bsp_rf_verify_off(&io);}
static int uart(void *c,bsp_uart *u,const bsp_clock_profile *p){(void)c;return bsp_uart6_init(u,&bsp_target_mmio,p->apb2,115200);}
int bsp_target_boot(void){
 const bsp_boot_ops ops={0,cpu,low,clocks,rf_bus,off,uart};
 int e=bsp_boot_run(&boot,&ops);
 if(e && boot.stage>=BOOT_RF_BUS && boot.clock.apb2==48000000u){
  /* Best effort: export retained failure journal, not an RF-ready signal. */
  if(!bsp_uart6_init(&boot.uart,&bsp_target_mmio,boot.clock.apb2,115200)){
   for(unsigned i=0;i<1000000u && boot.app.log.used;i++){
    bsp_uart6_drain(&boot.uart,&boot.app.log,128);
   }
   for(unsigned i=0;i<100000u;i++)if(bsp_target_mmio.read(bsp_target_mmio.ctx,0x40011400u)&0x40u)break;
  }
 }
 if(!e){
  /* Polled SysTick, no interrupt or external clock dependency. */
  bsp_target_mmio.write(0,0xe000e014u,4799999u);
  bsp_target_mmio.write(0,0xe000e018u,0);
  bsp_target_mmio.write(0,0xe000e010u,5);
  char buf[192];int n=snprintf(buf,sizeof buf,"{\"event\":\"target_identity\",\"pid\":%lu,\"series\":%lu,\"flash_kib\":%lu,\"core_hz_nominal\":%lu}",(unsigned long)boot.identity.pid,(unsigned long)boot.identity.series,(unsigned long)boot.identity.flash_kib,(unsigned long)boot.clock.core);
  if(n>0&&(size_t)n<sizeof buf)diag_log_push(&boot.app.log,buf,(size_t)n);
 }
 return e;
}
int bsp_target_service(void){
 if(!boot.ready)return -1;
 if(bsp_watchdog_reload(&bsp_target_mmio)){boot.ready=0;return -1;}
 if(bsp_target_mmio.read(0,0xe000e010u)&0x10000u){
  if(++beat>=10){beat=0;char line[96];int n=snprintf(line,sizeof line,"{\"event\":\"heartbeat\",\"seq\":%lu}",(unsigned long)++sequence);if(n>0&&(size_t)n<sizeof line)diag_log_push(&boot.app.log,line,(size_t)n);}
 }
 bsp_uart6_drain(&boot.uart,&boot.app.log,128);
 return 0;
}
