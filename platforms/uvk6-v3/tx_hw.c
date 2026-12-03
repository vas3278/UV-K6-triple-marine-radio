#include "tx_hw.h"
#include "rx_hw.h"
#include "driver/bk4819.h"
#include "driver/py25q16.h"
#include "driver/gpio.h"
#include "audio.h"
#include "radio.h"
#include "settings.h"
#include "frequencies.h"
#include "helper/battery.h"
#include "misc.h"
#include <string.h>
static VFO_Info_t tx_vfo;
static bool tx_on,pa_safe;
static uint8_t led_state=255;
void tr_v3_led(void *ctx,uint8_t state){
 (void)ctx;if(state==led_state)return;led_state=state;BK4819_ToggleGpioOut(BK4819_GPIO6_PIN2_GREEN,(state&1u)!=0);
 BK4819_ToggleGpioOut(BK4819_GPIO5_PIN1_RED,(state&2u)!=0);
}
bool tr_v3_tx_inhibit(void *ctx){
 (void)ctx;
#ifndef TR_V3_ENABLE_TX
 return true;
#else
 return gBatteryDisplayLevel==0 || gBatteryDisplayLevel>6 || SerialConfigInProgress();
#endif
}
static bool tx_start(void *ctx,unsigned owner,TrPower power){
 const TrState *s=ctx;
 if(owner>=TR_COUNT || tx_on || tr_v3_tx_inhibit(0))return false;
 const TrSlot *v=&s->slot[owner];
 if(v->mode>TR_MEMORY||tr_mod(v)==TR_AM)return false;
 const TrProfile *p=&v->profile[v->mode];
 if(p->tx_hz%10u || !p->tx_allowed || !tr_rx_frequency_valid(p->tx_hz) || TX_freq_check(p->tx_hz/10)!=0)return false;
 if(power>TR_HIGH)return false;
 /* V3 output levels are not assumed to equal V1 watts. */
 memset(&tx_vfo,0,sizeof tx_vfo);
 tx_vfo.pRX=&tx_vfo.freq_config_RX;tx_vfo.pTX=&tx_vfo.freq_config_TX;
 tx_vfo.pRX->Frequency=p->rx_hz/10;tx_vfo.pTX->Frequency=p->tx_hz/10;
 if(v->mode==TR_MEMORY){
  unsigned type=v->user.tx_type,code=v->user.tx_code;
  if(type>3||(type&&code>=(type==1?50u:104u)))return false;
  tx_vfo.pTX->CodeType=(DCS_CodeType_t)type;
  tx_vfo.pTX->Code=code;
 }
 tx_vfo.Modulation=MODULATION_FM;
 tx_vfo.CHANNEL_BANDWIDTH=tr_mod(v)==TR_FMW?BK4819_FILTER_BW_WIDE:BK4819_FILTER_BW_NARROW;
 tx_vfo.OUTPUT_POWER=power==TR_HIGH?OUTPUT_POWER_HIGH:power==TR_MID?OUTPUT_POWER_MID:OUTPUT_POWER_LOW1;
 FREQUENCY_Band_t band=FREQUENCY_GetBand(tx_vfo.pTX->Frequency);
 if(band<0||band>=BAND_N_ELEM)return false;
 uint8_t cal[3];unsigned op=power==TR_HIGH?2u:power==TR_MID?1u:0u;
 PY25Q16_ReadBufferSafe(0x100D0u+16u*(unsigned)band+3u*op,cal,3);
 unsigned max=0;for(unsigned i=0;i<3;i++){if(cal[i]==0||cal[i]==255)return false;if(cal[i]>max)max=cal[i];}
 tx_vfo.TXP_CalculatedSetting=FREQUENCY_CalculateOutputPower(cal[0],cal[1],cal[2],
  frequencyBandTable[band].lower,(frequencyBandTable[band].lower+frequencyBandTable[band].upper)/2,
  frequencyBandTable[band].upper,tx_vfo.pTX->Frequency);
 if(tx_vfo.TXP_CalculatedSetting>max)tx_vfo.TXP_CalculatedSetting=max;
 if(!tx_vfo.TXP_CalculatedSetting)return false;
 VFO_Info_t *old_current=gCurrentVfo,*old_rx=gRxVfo;
 gCurrentVfo=&tx_vfo;gRxVfo=&tx_vfo;
 tr_v3_rx_invalidate();
 BK4819_DisableDTMF();BK4819_DisableScramble();BK4819_WriteRegister(BK4819_REG_70,0);
 BK4819_WriteRegister(BK4819_REG_7D,tr_mic_register(s->mic_level,true));
 tr_v3_led(0,0);
 pa_safe=false;
 RADIO_SetModulation(MODULATION_FM);
 RADIO_SetTxParameters();
 gCurrentVfo=old_current;gRxVfo=old_rx;
 tr_v3_led(0,2);
 tx_on=true;return true;
}
static bool tx_active(void *ctx){(void)ctx;return tx_on;}
void tr_v3_tx_tone(void *ctx,unsigned hz){
 (void)ctx;if(!tx_on)return;BK4819_EnterTxMute();BK4819_SetAF(BK4819_AF_MUTE);
 BK4819_WriteRegister(BK4819_REG_70,BK4819_REG_70_ENABLE_TONE1|(66u<<BK4819_REG_70_SHIFT_TONE1_TUNING_GAIN));
 BK4819_EnableTXLink();BK4819_SetScrambleFrequencyControlWord(hz);BK4819_ExitTxMute();
}
static void tx_stop(void *ctx){
 (void)ctx;
 if(pa_safe&&!tx_on)return;
 /* Always force PA off, even after a partial start or stale software state. */
 AUDIO_AudioPathOff();
 BK4819_EnterTxMute();BK4819_SetupPowerAmplifier(0,0);BK4819_WriteRegister(BK4819_REG_70,0);
 BK4819_ToggleGpioOut(BK4819_GPIO1_PIN29_PA_ENABLE,false);
 tr_v3_led(0,0);
 BK4819_ToggleGpioOut(BK4819_GPIO0_PIN28_RX_ENABLE,true);
 BK4819_RX_TurnOn();tr_v3_rx_invalidate();tx_on=false;pa_safe=true;
}

void tr_v3_tx_bind(TrState *s,TrTxIO *io){*io=(TrTxIO){s,tx_start,tx_active,tx_stop};}
