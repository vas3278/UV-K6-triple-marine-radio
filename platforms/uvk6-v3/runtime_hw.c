#include "triple/platform_io.h"
#include "triple/integration.h"
#include "triple/loop.h"
#include "triple/telemetry.h"
#include "ui.h"
#include "probe_hw.h"
#include "rx_hw.h"
#include "tx_hw.h"
#include "uart_hw.h"
#include "flash_hw.h"
#include "storage_bridge.h"
#include "bench_guard.h"
#include "board.h"
#include "driver/st7565.h"
#include "helper/battery.h"
#include <string.h>
static TrPlatformIO platform;
static TrRuntime runtime;
static TrV3Storage storage;
static TrTelemetryMetrics metrics;
static uint32_t frame[TR_TDR4_WORDS],seq,frame_ms;
static size_t frame_pos=sizeof frame;
static uint32_t baud;
static void led_tick(uint32_t ms){
 if(platform.tx.active(platform.tx.ctx)){platform.led(0,2);return;}
 if(!gTriple.led_mode){platform.led(0,0);return;}
 if(runtime.rx.phase==TR_ACTIVE||runtime.rx.phase==TR_MONITOR||runtime.rx.phase==TR_ZERO){platform.led(0,1);return;}
 if(gTriple.led_mode==1){platform.led(0,0);return;}
 unsigned span=(unsigned)gTriple.led_cycle*250u,pulse=gTriple.led_pulse,small=pulse*7u/3u;
 unsigned i=(ms%(span*4u))/span,t=ms%span;
 unsigned yellow=span*3u/5u;if(small*2u+pulse>yellow)small=(yellow-pulse)/2u;
 unsigned second=yellow+small;if(second+pulse>span)second=span-pulse;
 uint8_t state=0;
 if(i<3&&gTriple.slot[i].rx_enabled&&runtime.q[i].signal&&ms-runtime.q[i].last_signal_ms<1000u){
  if(t/small<=i&&t%small<pulse)state=1;
  else if(t>=yellow&&t<yellow+pulse)state=3;
  else if(t>=second&&t<second+pulse&&runtime.rx.tone_blocked[i])state=3;
 }
 platform.led(0,state);
}

static void diag(uint32_t ms){
 if(!gTriple.telemetry){frame_pos=sizeof frame;return;}
 uint32_t wanted=tr_uart_baud(gTriple.baud_index);
 if(wanted!=baud){
  if(frame_pos<sizeof frame){frame_pos+=platform.uart_write(0,(const uint8_t*)frame+frame_pos,sizeof frame-frame_pos);return;}
  if(!platform.uart_config(0,wanted))return;
  baud=wanted;
 }
 if(ms-frame_ms>=50u){
  frame_ms=ms;
  if(frame_pos==sizeof frame){tr_tdr4_encode(frame,++seq,ms,&runtime,&gTriple,&metrics,platform.clock_us,0);frame_pos=0;}
  else metrics.uart_skipped++;
 }
 if(frame_pos<sizeof frame)frame_pos+=platform.uart_write(0,(const uint8_t*)frame+frame_pos,sizeof frame-frame_pos);
}
/* Entry only after board, radio, calibration, SysTick and USART initialization.
 * No reference UI or foreground scheduler may execute concurrently. */
_Noreturn void tr_v3_run(void){
 TRIPLE_InitOnce();tr_runtime_init(&runtime);
 runtime.tx.tone=tr_v3_tx_tone;runtime.key_release_required=true;
 tr_v3_ui_bind(&platform);tr_v3_rx_bind(&runtime,&platform.rx);
 tr_v3_tx_bind(&gTriple,&platform.tx);tr_v3_uart_bind(&platform);
 platform.clock_us=tr_v3_clock_us;platform.tx_inhibit=tr_v3_tx_inhibit;platform.led=tr_v3_led;
 platform.tx.stop(platform.tx.ctx);
 TrNorIO nor;tr_v3_flash_bind(&nor);
 bool storage_ok=tr_v3_storage_init(&storage,&nor);
 if(storage_ok){tr_storage_store_load(&storage.store,&gTriple);tr_storage_user_load(&storage.store,&gTriple);}
 TrLoop loop;tr_loop_init(&loop,platform.clock_us(0));
 uint32_t battery_ms=0,draw=0;unsigned battery_index=0,page=8;
 bool previous_diag=false,visit_valid[3]={false},have_a=false;
 uint32_t visit_start[3]={0},last_a=0;
 for(;;){
  uint32_t us=platform.clock_us(0),delta=tr_loop_clock(&loop,us),ms=loop.ms;
  if(previous_diag!=gTriple.telemetry){previous_diag=gTriple.telemetry;tr_v3_rx_metrics_bind(previous_diag?&metrics:0);}
  metrics.loop_last=delta;if(delta>metrics.loop_max)metrics.loop_max=delta;
  if(tr_loop_keys_due(&loop,us)){uint8_t raw=0;uint32_t t=platform.clock_us(0);TrKey k=platform.poll_keys(0,&raw);tr_loop_key(&loop,k,raw);metrics.key_us=platform.clock_us(0)-t;}
  if(ms-battery_ms>=125u){battery_ms=ms;uint32_t t=platform.clock_us(0);BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[battery_index++%4],&gBatteryCurrent);BATTERY_GetReadings(false);metrics.adc_us=platform.clock_us(0)-t;}
  int oldslot=runtime.rx.slot;TrRxPhase oldphase=runtime.rx.phase;
  uint32_t t=platform.clock_us(0);
  TrEvent ev=tr_runtime_tick_tx(&runtime,&gTriple,&platform.rx,&platform.tx,t,ms,loop.key,loop.raw,tr_v3_runtime_inhibit(platform.tx_inhibit(0),loop.raw,runtime.tx.phase));
  if(ev==EV_SAVE){
   platform.tx.stop(platform.tx.ctx);tr_ptt_init(&runtime.ptt);tr_ptt_input_init(&runtime.input);runtime.key_release_required=true;
   tr_user_sort(&gTriple);tr_sched_init(&runtime.rx);memset(runtime.q,0,sizeof runtime.q);
   runtime.notice=(storage_ok&&tr_v3_storage_save(&storage,&gTriple,true)&&tr_v3_storage_save(&storage,&gTriple,false))?1:2;runtime.notice_since=ms;
  }
  uint32_t nt=platform.clock_us(0);
  metrics.tick_us=nt-t;tr_timing_add(&metrics.tr_diag_tick,metrics.tick_us);
  int ns=runtime.rx.slot;
  if(gTriple.telemetry){
   if(oldslot>=0&&oldslot<3&&oldslot!=ns&&visit_valid[oldslot])metrics.visit_dwell[oldslot]=nt-visit_start[oldslot];
   if(ns>=0&&ns<3&&runtime.rx.phase==TR_SETTLE&&(oldslot!=ns||oldphase!=TR_SETTLE)){
    if(visit_valid[ns]){metrics.visit_period[ns]=nt-visit_start[ns];if(metrics.visit_period[ns]>metrics.visit_max[ns])metrics.visit_max[ns]=metrics.visit_period[ns];}
    visit_start[ns]=nt;visit_valid[ns]=true;metrics.visit_count[ns]++;
    if(ns==0){if(have_a)tr_timing_add(&metrics.tr_diag_cycle,nt-last_a);last_a=nt;have_a=true;}
   }
  }else{memset(visit_valid,0,sizeof visit_valid);have_a=false;}
  bool tx=platform.tx.active(platform.tx.ctx);
  led_tick(ms);
  platform.backlight(0,tr_loop_light(&loop,&gTriple,&runtime,ev,tx));
  if(tr_loop_display_due(&runtime,us,t)){
   if(page==8&&ms-draw>=100u){draw=ms;uint32_t r=platform.clock_us(0);TrDisplayView view;tr_runtime_view(&runtime,&gTriple,ms,platform.battery_level(0),&view);tr_display_split(gStatusLine,gFrameBuffer,&view);page=0;metrics.render_us=platform.clock_us(0)-r;}
   if(page<8){uint32_t l=platform.clock_us(0);platform.display_page(0,page,page==0?gStatusLine:gFrameBuffer[page-1]);page++;metrics.lcd_us=platform.clock_us(0)-l;tr_timing_add(&metrics.tr_diag_lcd,metrics.lcd_us);}
  }
  uint32_t u=platform.clock_us(0);diag(ms);metrics.uart_us=platform.clock_us(0)-u;
 }
}
