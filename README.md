# Multi-Channel-Data-Acquisition
Baremetal STM32F407 data acquisition: an ADC reads a potentiometer, DMA moves the samples to memory, and USART1 streams them through a CP2102 USB-UART bridge to a PC terminal (RealTerm). Register-level C, no HAL, on the STM32F4 Discovery board.
