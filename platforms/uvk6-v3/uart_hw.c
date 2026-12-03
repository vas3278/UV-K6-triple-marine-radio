#include "uart_hw.h"
#include "py32f071_ll_usart.h"
#include "py32f071_ll_rcc.h"
#if TR_UART_TX_DMA
#include <string.h>
#include "py32f071_ll_dma.h"
#include "py32f071_ll_system.h"
#define TX_CH LL_DMA_CHANNEL_1
static uint8_t tx_stage[32];
static bool tx_busy;
volatile uint32_t tr_dma_start,tr_dma_done,tr_dma_error;
static bool tx_ready(void){
 if(!tx_busy)return true;
 if(!LL_DMA_IsActiveFlag_TC1(DMA1)&&!LL_DMA_IsActiveFlag_TE1(DMA1))return false;
 LL_USART_DisableDMAReq_TX(USART1);
 LL_DMA_DisableChannel(DMA1,TX_CH);
 if(LL_DMA_IsActiveFlag_TE1(DMA1))tr_dma_error++;else tr_dma_done++;
 LL_DMA_ClearFlag_GI1(DMA1);tx_busy=false;return true;
}
static void tx_init(void){
 LL_DMA_DisableChannel(DMA1,TX_CH);
 LL_DMA_InitTypeDef d;LL_DMA_StructInit(&d);
 d.Direction=LL_DMA_DIRECTION_MEMORY_TO_PERIPH;
 d.Mode=LL_DMA_MODE_NORMAL;
 d.PeriphOrM2MSrcAddress=LL_USART_DMA_GetRegAddr(USART1);
 d.PeriphOrM2MSrcIncMode=LL_DMA_PERIPH_NOINCREMENT;
 d.PeriphOrM2MSrcDataSize=LL_DMA_PDATAALIGN_BYTE;
 d.MemoryOrM2MDstAddress=(uint32_t)(uintptr_t)tx_stage;
 d.MemoryOrM2MDstIncMode=LL_DMA_MEMORY_INCREMENT;
 d.MemoryOrM2MDstDataSize=LL_DMA_MDATAALIGN_BYTE;
 d.NbData=sizeof tx_stage;d.Priority=LL_DMA_PRIORITY_LOW;
 LL_DMA_Init(DMA1,TX_CH,&d);
 LL_SYSCFG_SetDMARemap(DMA1,TX_CH,LL_SYSCFG_DMA_MAP_USART1_WR);
 LL_DMA_ClearFlag_GI1(DMA1);
}
#endif
/* USART1 initialized by board UART_Init; exclusive ownership required. */
static bool config(void *ctx,uint32_t baud){
 (void)ctx;
#if TR_UART_TX_DMA
 if(!tx_ready())return false;
#endif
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
 (void)ctx;
#if TR_UART_TX_DMA
 if(!tx_ready()||!n)return 0;
 if(n>sizeof tx_stage)n=sizeof tx_stage;
 memcpy(tx_stage,p,n);
 LL_DMA_SetDataLength(DMA1,TX_CH,(uint32_t)n);
 __DMB();tx_busy=true;tr_dma_start++;
 LL_DMA_EnableChannel(DMA1,TX_CH);
 LL_USART_EnableDMAReq_TX(USART1);
 return n;
#else
 size_t i=0;
 while(i<n&&i<4u&&LL_USART_IsActiveFlag_TXE(USART1))LL_USART_TransmitData8(USART1,p[i++]);
 return i;
#endif
}
void tr_v3_uart_bind(TrPlatformIO *p){
#if TR_UART_TX_DMA
 tx_init();
#endif
 p->uart_config=config;p->uart_write=write_some;}
