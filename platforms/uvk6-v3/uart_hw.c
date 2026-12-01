#include "uart_hw.h"
#include "py32f071_ll_usart.h"
#include "py32f071_ll_rcc.h"
/* USART1 initialized by board UART_Init; exclusive ownership required. */
static bool config(void *ctx,uint32_t baud){
 (void)ctx;
 if(baud<9600u||baud>921600u||!LL_USART_IsActiveFlag_TC(USART1))return false;
 LL_RCC_ClocksTypeDef clocks;LL_RCC_GetSystemClocksFreq(&clocks);
 if(!clocks.PCLK1_Frequency)return false;
 LL_USART_Disable(USART1);
#if defined(USART_CR3_OVER8)
 LL_USART_SetBaudRate(USART1,clocks.PCLK1_Frequency,LL_USART_GetOverSampling(USART1),baud);
#else
 LL_USART_SetBaudRate(USART1,clocks.PCLK1_Frequency,baud);
#endif
 LL_USART_Enable(USART1);return true;
}
static size_t write_some(void *ctx,const uint8_t *p,size_t n){
 (void)ctx;size_t i=0;
 while(i<n&&i<4u&&LL_USART_IsActiveFlag_TXE(USART1))LL_USART_TransmitData8(USART1,p[i++]);
 return i;
}
void tr_v3_uart_bind(TrPlatformIO *p){p->uart_config=config;p->uart_write=write_some;}
