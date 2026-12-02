#ifndef TR_RUNTIME_HW_H
#define TR_RUNTIME_HW_H
/* Exclusive RX-TX runtime loop; never returns. */
_Noreturn void TRIPLE_Run(void);
#ifdef ENABLE_UART
void tr_w83_uart_service(void);
#endif
#endif
