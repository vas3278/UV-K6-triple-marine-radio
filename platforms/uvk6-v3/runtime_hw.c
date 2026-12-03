#include "triple/platform_io.h"
#include "triple/integration.h"
#include "triple/loop.h"
#include "triple/telemetry.h"
#include "triple/lcd_dirty.h"
#include "triple/rx_store.h"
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
#include "factory_hw.h"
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
 if(gTriple.diag_mode!=TR_DIAG_LEGACY&&gTriple.diag_mode!=TR_DIAG_WINDOWS){frame_pos=sizeof frame;return;}
 uint32_t wanted=tr_uart_baud(gTriple.baud_index);
 if(wanted!=baud){
  if(frame_pos<sizeof frame){frame_pos+=platform.uart_write(0,(const uint8_t*)frame+frame_pos,sizeof frame-frame_pos);return;}
  if(!platform.uart_config(0,wanted))return;
  baud=wanted;
 }
 if(gTriple.diag_mode==TR_DIAG_WINDOWS){
  TrWindowDiag *d=&runtime.rx.wd;
  if(runtime.rx.windows_diag&&d->tail!=d->head){
   unsigned n=d->head>d->tail?d->head-d->tail:TR_WD_RING-d->tail;
   d->tail=(d->tail+platform.uart_write(0,d->ring+d->tail,n))&(TR_WD_RING-1u);
  }
  return;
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
 TRIPLE_InitOnce();tr_mic_configure(&gTriple,8,4);tr_runtime_init(&runtime);
 runtime.tx.tone=tr_v3_tx_tone;runtime.key_release_required=true;
 tr_v3_ui_bind(&platform);tr_v3_rx_bind(&runtime,&platform.rx);
 tr_v3_tx_bind(&gTriple,&platform.tx);tr_v3_uart_bind(&platform);
 platform.clock_us=tr_v3_clock_us;platform.tx_inhibit=tr_v3_tx_inhibit;platform.led=tr_v3_led;
 platform.tx.stop(platform.tx.ctx);
 TrNorIO nor;tr_v3_flash_bind(&nor);
 bool storage_ok=tr_v3_storage_init(&storage,&nor);
 bool save_failed=false;
 if(storage_ok){bool repaired=tr_v3_storage_recover(&storage,&gTriple);if(!repaired){runtime.notice=2;runtime.notice_since=0;}}
 else {runtime.notice=2;runtime.notice_since=0;}
 uint8_t saved[64],pending[64],current[64];uint32_t dirty_since=0;
 tr_store_payload(saved,&gTriple,0);memcpy(pending,saved,sizeof saved);
 tr_splash_split(gStatusLine,gFrameBuffer);for(unsigned p=0;p<8;p++)platform.display_page(0,p,p?gFrameBuffer[p-1]:gStatusLine);
 uint32_t splash_start=platform.clock_us(0);while((uint32_t)(platform.clock_us(0)-splash_start)<1500000u)platform.backlight(0,10);
 TrLoop loop;tr_loop_init(&loop,platform.clock_us(0));
 uint32_t battery_ms=0,draw=0;unsigned battery_index=0;
 TrLcdDirty lcd={0};static uint8_t old_status[128],old_frame[7][128];
 uint8_t previous_diag=TR_DIAG_OFF;bool visit_valid[3]={false},have_a=false;
 uint32_t visit_start[3]={0},last_a=0;
 for(;;){
  uint32_t us=platform.clock_us(0),delta=tr_loop_clock(&loop,us),ms=loop.ms;
  if(previous_diag!=gTriple.diag_mode){previous_diag=gTriple.diag_mode;frame_pos=sizeof frame;frame_ms=ms;memset(visit_valid,0,sizeof visit_valid);have_a=false;tr_v3_rx_metrics_bind(previous_diag==TR_DIAG_LEGACY?&metrics:0);}
  metrics.loop_last=delta;if(delta>metrics.loop_max)metrics.loop_max=delta;
  if(tr_loop_keys_due(&loop,us)){uint8_t raw=0;uint32_t t=platform.clock_us(0);TrKey k=platform.poll_keys(0,&raw);tr_loop_key(&loop,k,raw);metrics.key_us=platform.clock_us(0)-t;}
  if(ms-battery_ms>=125u){battery_ms=ms;uint32_t t=platform.clock_us(0);BOARD_ADC_GetBatteryInfo(&gBatteryVoltages[battery_index++%4],&gBatteryCurrent);tr_v3_battery_update();metrics.adc_us=platform.clock_us(0)-t;}
  int oldslot=runtime.rx.slot;TrRxPhase oldphase=runtime.rx.phase;
  uint32_t t=platform.clock_us(0);
  bool editing_before=runtime.keys.station_control||runtime.keys.edit;TrKey held_before=runtime.keys.held;bool fired_before=runtime.keys.fired;uint32_t repeat_before=runtime.keys.repeat;
  TrEvent ev=tr_runtime_tick_tx(&runtime,&gTriple,&platform.rx,&platform.tx,t,ms,loop.key,loop.raw,tr_v3_runtime_inhibit(platform.tx_inhibit(0),loop.raw,runtime.tx.phase));
  if(ev==EV_SAVE){
   platform.rx.mute(platform.rx.ctx,true);tr_v3_rx_invalidate();
   platform.tx.stop(platform.tx.ctx);tr_ptt_init(&runtime.ptt);tr_ptt_input_init(&runtime.input);runtime.key_release_required=true;
   tr_user_sort(&gTriple);tr_sched_init(&runtime.rx);memset(runtime.q,0,sizeof runtime.q);
   tr_store_payload(current,&gTriple,0);
   bool ok=storage_ok&&tr_v3_storage_save(&storage,&gTriple,true)&&(!memcmp(saved,current,64)||tr_v3_storage_save(&storage,&gTriple,false));
   runtime.notice=ok?1:2;runtime.notice_since=ms;save_failed=!ok;
   if(ok){memcpy(saved,current,64);memcpy(pending,current,64);}
  }
  if(!runtime.keys.station_control&&!runtime.keys.edit&&(editing_before||held_before!=runtime.keys.held||fired_before!=runtime.keys.fired||repeat_before!=runtime.keys.repeat||ev!=EV_NONE||gTriple.selected!=(pending[8]&3u))){
   tr_store_payload(current,&gTriple,0);
   if(memcmp(current,pending,64)){memcpy(pending,current,64);dirty_since=ms;save_failed=false;}
  }
  /* Commit settings only with no PTT, in an idle RF window. No repeated
   * writes to unchanged payload and no erase/program during TX. */
  if(storage_ok&&!save_failed&&!runtime.keys.station_control&&!runtime.keys.edit&&!runtime.keys.menu&&!runtime.keys.channel_open&&!runtime.keys.channel_list&&memcmp(saved,pending,64)&&ms-dirty_since>=3000u&&loop.raw==0&&loop.key==KNONE&&runtime.tx.phase==TX_RX&&!platform.tx.active(platform.tx.ctx)&&gTriple.tx_owner<0&&runtime.rx.phase==TR_IDLE){
   if(tr_v3_storage_save(&storage,&gTriple,false))memcpy(saved,pending,64);
   else{save_failed=true;runtime.notice=2;runtime.notice_since=ms;}
  }
  uint32_t nt=platform.clock_us(0);
  metrics.tick_us=nt-t;tr_timing_add(&metrics.tr_diag_tick,metrics.tick_us);
  int ns=runtime.rx.slot;
  if((gTriple.diag_mode==TR_DIAG_LEGACY)){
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
   if(!lcd.pending&&(runtime.keys.refresh_requested||ms-draw>=100u)){
  runtime.keys.refresh_requested=false;
    draw=ms;uint32_t r=platform.clock_us(0);TrDisplayView view;tr_runtime_view(&runtime,&gTriple,ms,platform.battery_level(0),&view);
    if(!view.menu&&!view.channel_open&&!view.channel_list&&!view.station_control)view.ants_phase=0;
    if(view.tx<0&&!view.menu)view.menu_blink=false;
    if(!view.diagnostic){view.diag_age=view.diag_seq=0;view.diag_raw=(TrProbeSample){0};view.diag_count=0;view.diag_valid=false;view.diag_phase=0;}
    bool first=!lcd.valid;
    if(tr_lcd_view_changed(&lcd,&view)){
     if(!first){memcpy(old_status,gStatusLine,128);memcpy(old_frame,gFrameBuffer,896);}
     tr_display_split(gStatusLine,gFrameBuffer,&view);
     lcd.pending=first?255u:tr_lcd_diff(gStatusLine,gFrameBuffer,old_status,old_frame);
    }
    metrics.render_us=platform.clock_us(0)-r;
   }
   if(lcd.pending){unsigned page=tr_lcd_next(lcd.pending);uint32_t l=platform.clock_us(0);platform.display_page(0,page,page==0?gStatusLine:gFrameBuffer[page-1]);lcd.pending&=(uint8_t)~(1u<<page);metrics.lcd_us=platform.clock_us(0)-l;tr_timing_add(&metrics.tr_diag_lcd,metrics.lcd_us);}
  }
  uint32_t u=platform.clock_us(0);diag(ms);metrics.uart_us=platform.clock_us(0)-u;
 }
}
