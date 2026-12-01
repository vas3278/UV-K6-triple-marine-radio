#include "ui.h"
#include "driver/keyboard.h"
#include "driver/gpio.h"
#include "driver/st7565.h"
#include "driver/backlight.h"
#include "helper/battery.h"
#include "probe_hw.h"
#include <string.h>
static TrKey keys(void *ctx,uint8_t *raw){
 (void)ctx;*raw=GPIO_IsPttPressed()?1u:0u;
 KEY_Code_t k=KEYBOARD_Poll();
 if(k<=KEY_9)return (TrKey)k;
 switch(k){case KEY_MENU:return KM;case KEY_UP:return KUP;case KEY_DOWN:return KDOWN;case KEY_EXIT:return KEXIT;case KEY_STAR:return KSTAR;case KEY_F:return KF;default:return KNONE;}
}
static unsigned battery(void *ctx){(void)ctx;return gBatteryDisplayLevel;}
static void light(void *ctx,uint8_t level){
 (void)ctx;static uint32_t last;uint32_t now=tr_v3_clock_us(0);
 gBacklightCountdown_500ms=0;
 if(level>10)level=10;
 if(BACKLIGHT_GetBrightness()!=level)BACKLIGHT_SetBrightness(level);
 if(now-last>=10000u){last=now;BACKLIGHT_Update();}
}
static bool page(void *ctx,unsigned n,const uint8_t data[128]){
 (void)ctx;if(n>=8)return false;
 if(n==0){if(data!=gStatusLine)memcpy(gStatusLine,data,128);ST7565_BlitStatusLine();}
 else{if(data!=gFrameBuffer[n-1])memcpy(gFrameBuffer[n-1],data,128);ST7565_BlitLine(n-1);}
 return true;
}
void tr_v3_ui_bind(TrPlatformIO *p){p->poll_keys=keys;p->battery_level=battery;p->backlight=light;p->display_page=page;}
