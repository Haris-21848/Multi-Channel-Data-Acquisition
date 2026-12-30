/*
 * multichannel.h
 *
 *  Multi data channel logger - STM32F407
 *  ADC2 (PB1, PB0) -> DMA2 Stream2/Ch1 -> adc_buf[]
 *  adc_buf[] -> text -> DMA2 Stream7/Ch4 -> USART1_TX -> CP2102 -> laptop
 *
 *  Created on: 07-Oct-2026
 *      Author: User
 */

#ifndef MULTICHANNEL_H_
#define MULTICHANNEL_H_

#include <stdint.h>

/* ---------------------------------------------------------------------------
 * User configuration
 * ------------------------------------------------------------------------- */

/* ADC input: PB1 (ADC2_IN9) only */
#define ADC_NUM_CH      1

/* Clocks after reset (HSI = 16 MHz, all bus prescalers = 1).
 * If you later configure the PLL, update these two values.                  */
#define HCLK_HZ         16000000UL
#define PCLK2_HZ        16000000UL

#define UART_BAUDRATE   115200UL

/* ---------------------------------------------------------------------------
 * Shared data - written by DMA, read by the CPU
 * ------------------------------------------------------------------------- */
extern volatile uint16_t adc_buf[ADC_NUM_CH];   /* 12-bit results, 0..4095   */

/* ---------------------------------------------------------------------------
 * Time base (SysTick, 1 ms)
 * ------------------------------------------------------------------------- */
void systick_init(void);
void delay_ms(uint32_t ms);

/* ---------------------------------------------------------------------------
 * ADC
 * ------------------------------------------------------------------------- */
void ADC_init(void);
void ADC_Enable(void);
void ADC_Start(void);

/* ---------------------------------------------------------------------------
 * DMA
 * ------------------------------------------------------------------------- */
void DMA_init(void);                                    /* stream setup only */
void DMA_configs(uint32_t sourceaddr, uint32_t destaddr, uint16_t size);
                                         /* ADC->memory: sets PAR/M0AR/NDTR
                                            and ENABLES DMA2 Stream2         */
int  DMA_UARTsend(const uint8_t *data, uint16_t size);  /* 0 = ok, -1 = busy */
int  DMA_UARTbusy(void);                                /* 1 while sending   */

/* ---------------------------------------------------------------------------
 * UART
 * ------------------------------------------------------------------------- */
void uart_init(void);
void uart_send(int ch);
char uart_receive(void);
int  __io_putchar(int ch);          /* lets printf() use USART1 (polling)   */

#endif /* MULTICHANNEL_H_ */
