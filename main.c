#include <stdio.h> // for sprintf if you want to use it, or write a custom formatter
#include "stm32f407xx.h"
#include"multichannel.h"
int main(void)
{
    // 1. Initialize System Tick for your delay_ms function
    systick_init();

    // 2. Initialize Peripherals
    uart_init();
    ADC_init();
    DMA_init();

    // 3. Configure DMA for ADC2 (Source: ADC2->DR, Dest: adc_buf, Size: 1)
    DMA_configs((uint32_t)&ADC2->DR, (uint32_t)adc_buf, 1);

    // 4. Start the hardware
    ADC_Enable();
    ADC_Start(); // This triggers continuous DMA transfers in the background

    char tx_buffer[32];
    int len;

    while (1)
    {
        // 5. Format the data (adc_buf[0] is automatically updated by DMA)
        // Using sprintf for simplicity, but you can use the bare-metal formatter from earlier
        len = sprintf(tx_buffer, "Potentiometer: %u\r\n", adc_buf[0]);

        // 6. Send via UART DMA
        DMA_UARTsend((uint8_t*)tx_buffer, len);

        // 7. Wait for a short time before sending the next reading
        delay_ms(500);
    }
}
