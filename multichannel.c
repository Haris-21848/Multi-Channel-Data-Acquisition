#include <stdint.h>
#include <stdio.h>
#include "stm32f407xx.h"
#include "multichannel.h"

#define ADC2_En                 (1U << 9)
#define ADC_CCR_PRESCALER_DIV4  (1U << 16)
#define ADC2_CR1_SCAN_EN        (1U << 8)
#define ADC2_CR1_RES_12BIT      (0U << 24)
#define ADC2_CR2_ADON           (1U << 0)
#define ADC2_CR2_CONT           (1U << 1)
#define ADC2_CR2_DMA_EN         (1U << 8)
#define ADC2_CR2_DDS            (1U << 9)
#define ADC2_CR2_EOCS           (1U << 10)
#define ADC2_CR2_ALIGN_RIGHT    (0U << 11)
#define ADC2_CR2_SWSTART        (1U << 30)
#define ADC_SMP_480CYC          7U

volatile uint16_t adc_buf[ADC_NUM_CH];

#define DMA2_EN                 (1U << 22)
#define DMA_Stream_EN           (1U << 0)
#define DMA_DIR_P2M             (0U << 6)
#define DMA_DIR_M2P             (1U << 6)
#define DMA_Circular_mode       (1U << 8)
#define DMA_Memory_increment    (1U << 10)
#define DMA_PSIZE_8             (0U << 11)
#define DMA_PSIZE_16            (1U << 11)
#define DMA_MSIZE_8             (0U << 13)
#define DMA_MSIZE_16            (1U << 13)
#define DMA_PRIO_HIGH           (2U << 16)
#define DMA_CHSEL(n)            ((uint32_t)(n) << 25)

#define DMA_ALLFLAGS            0x3DU
#define DMA2_S2_FLAGS           (DMA_ALLFLAGS << 16)
#define DMA2_S7_FLAGS           (DMA_ALLFLAGS << 22)

#define GPIOA_En                (1U << 0)
#define GPIOB_En                (1U << 1)
#define UART1_En                (1U << 4)
#define USART1_UE               (1U << 13)
#define TE                      (1U << 3)
#define RE                      (1U << 2)
#define USART_DMAT              (1U << 7)
#define TXE                     (1U << 7)
#define TC                      (1U << 6)
#define RXNE                    (1U << 5)

static volatile uint32_t ms_ticks;

void SysTick_Handler(void)
{
	ms_ticks++;
}

void systick_init(void)
{
	SysTick->LOAD = (HCLK_HZ / 1000U) - 1U;
	SysTick->VAL  = 0U;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
	                SysTick_CTRL_TICKINT_Msk   |
	                SysTick_CTRL_ENABLE_Msk;
}

void delay_ms(uint32_t ms)
{
	uint32_t start = ms_ticks;
	while ((ms_ticks - start) < ms)
	{
	}
}

void ADC_init(void)
{
	RCC->APB2ENR |= ADC2_En;
	RCC->AHB1ENR |= GPIOB_En;

	GPIOB->MODER |= (3U << (1 * 2));

	ADC123_COMMON->CCR &= ~ADC_CCR_ADCPRE;
	ADC123_COMMON->CCR |= ADC_CCR_PRESCALER_DIV4;

	ADC2->CR1 = ADC2_CR1_SCAN_EN | ADC2_CR1_RES_12BIT;

	ADC2->CR2 = ADC2_CR2_CONT | ADC2_CR2_ALIGN_RIGHT |
	            ADC2_CR2_DMA_EN | ADC2_CR2_DDS | ADC2_CR2_EOCS;

	ADC2->SMPR2 &= ~(7U << 27);
	ADC2->SMPR2 |=  (ADC_SMP_480CYC << 27);

	ADC2->SQR1 = 0U;
	ADC2->SQR3 = 9U;

}

void ADC_Enable(void)
{
	ADC2->CR2 |= ADC2_CR2_ADON;

	for (volatile uint32_t d = 0; d < 2000U; d++)
	{
	}
}

void ADC_Start(void)
{
	ADC2->SR = 0U;
	ADC2->CR2 |= ADC2_CR2_SWSTART;
}

void DMA_init(void)
{
	RCC->AHB1ENR |= DMA2_EN;

	DMA2_Stream2->CR &= ~DMA_Stream_EN;
	while (DMA2_Stream2->CR & DMA_Stream_EN) { }
	DMA2->LIFCR = DMA2_S2_FLAGS;

	DMA2_Stream2->CR = DMA_CHSEL(1)          |
	                   DMA_PRIO_HIGH         |
	                   DMA_MSIZE_16          |
	                   DMA_PSIZE_16          |
	                   DMA_Memory_increment  |
	                   DMA_Circular_mode     |
	                   DMA_DIR_P2M;
	DMA2_Stream2->FCR = 0U;

	DMA2_Stream7->CR &= ~DMA_Stream_EN;
	while (DMA2_Stream7->CR & DMA_Stream_EN) { }
	DMA2->HIFCR = DMA2_S7_FLAGS;

	DMA2_Stream7->CR = DMA_CHSEL(4)          |
	                   DMA_MSIZE_8           |
	                   DMA_PSIZE_8           |
	                   DMA_Memory_increment  |
	                   DMA_DIR_M2P;
	DMA2_Stream7->FCR = 0U;
	DMA2_Stream7->PAR = (uint32_t)&USART1->DR;
}

void DMA_configs(uint32_t sourceaddr, uint32_t destaddr, uint16_t size)
{
	DMA2_Stream2->CR &= ~DMA_Stream_EN;
	while (DMA2_Stream2->CR & DMA_Stream_EN) { }
	DMA2->LIFCR = DMA2_S2_FLAGS;

	DMA2_Stream2->PAR  = sourceaddr;
	DMA2_Stream2->M0AR = destaddr;
	DMA2_Stream2->NDTR = size;

	DMA2_Stream2->CR |= DMA_Stream_EN;
}

int DMA_UARTbusy(void)
{
	return (DMA2_Stream7->CR & DMA_Stream_EN) ? 1 : 0;
}

int DMA_UARTsend(const uint8_t *data, uint16_t size)
{
	if ((size == 0U) || DMA_UARTbusy())
	{
		return -1;
	}

	DMA2->HIFCR = DMA2_S7_FLAGS;

	DMA2_Stream7->M0AR = (uint32_t)data;
	DMA2_Stream7->NDTR = size;

	USART1->SR &= ~TC;
	DMA2_Stream7->CR |= DMA_Stream_EN;
	return 0;
}

static uint16_t compute_baudrate(uint32_t periphclk, uint32_t baud)
{
	return (uint16_t)((periphclk + (baud / 2U)) / baud);
}

void uart_init(void)
{
	RCC->APB2ENR |= UART1_En;

	RCC->AHB1ENR |= GPIOB_En;
	GPIOB->MODER   &= ~((3U << (6 * 2)) | (3U << (7 * 2)));
	GPIOB->MODER   |=  ((2U << (6 * 2)) | (2U << (7 * 2)));
	GPIOB->OSPEEDR |=  ((3U << (6 * 2)) | (3U << (7 * 2)));
	GPIOB->PUPDR   &= ~((3U << (6 * 2)) | (3U << (7 * 2)));
	GPIOB->PUPDR   |=  (1U << (7 * 2));
	GPIOB->AFR[0]  &= ~((0xFU << (6 * 4)) | (0xFU << (7 * 4)));
	GPIOB->AFR[0]  |=  ((7U << (6 * 4)) | (7U << (7 * 4)));

	USART1->BRR = compute_baudrate(PCLK2_HZ, UART_BAUDRATE);

	USART1->CR3 = USART_DMAT;
	USART1->CR1 = TE | RE;
	USART1->CR1 |= USART1_UE;
}

void uart_send(int ch)
{
	while (!(USART1->SR & TXE))
	{
	}
	USART1->DR = (ch & 0xFF);
}

char uart_receive(void)
{
	while (!(USART1->SR & RXNE))
	{
	}
	return (char)USART1->DR;
}

int __io_putchar(int ch)
{
	uart_send(ch);
	return ch;
}
