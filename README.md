# STM32F407 ADC → DMA → UART Data Logger

A baremetal data acquisition system on the **STM32F407** (STM32F4 Discovery). The ADC samples a potentiometer continuously, **DMA** moves each result into memory without the CPU, and **USART1** sends the values through a **CP2102** USB-to-serial bridge to a PC terminal such as **RealTerm**.

## How it works

```
Potentiometer → ADC2 (PB1) → DMA2 Stream2 → adc_buf[] → text → DMA2 Stream7 → USART1 TX (PB6) → CP2102 → PC
```

1. **ADC2** converts the voltage on **PB1** (channel 9) continuously, in 12-bit mode.
2. **DMA2 Stream2** (channel 1, circular mode) copies each result into `adc_buf[]`, so the CPU never reads the ADC itself.
3. The main loop formats the latest value as text every 500 ms.
4. **DMA2 Stream7** (channel 4) sends the text to **USART1**, and the CP2102 presents it to the PC as a virtual COM port.

Both the ADC-to-memory and the memory-to-UART transfers run on DMA.

## Hardware

| Item | Details |
|---|---|
| Board | STM32F4 Discovery (STM32F407VG) |
| Analog input | Potentiometer wiper on **PB1** |
| ADC | ADC2, channel 9, 12-bit, 480-cycle sample time |
| DMA | DMA2 (Stream2 for the ADC, Stream7 for USART1 TX) |
| UART | USART1 on **PB6 (TX)** and **PB7 (RX)**, alternate function 7 |
| USB-UART bridge | CP2102 module |
| Programming | On-board ST-LINK over mini-USB |
| Clock | Default 16 MHz HSI, no PLL |

### Wiring

| STM32 | CP2102 |
|---|---|
| PB6 (TX) | RX |
| PB7 (RX) | TX |
| GND | GND |

Connect the potentiometer's outer pins to the board's **3V** pin and **GND**, and its wiper to **PB1**.

## Software

- Language: **C at register level**, using the CMSIS device header (`stm32f407xx.h`). No HAL.
- IDE: **STM32CubeIDE**
- Terminal: **RealTerm** or any serial terminal
- Reference: STM32F407 reference manual and datasheet

### Files

| File | Purpose |
|---|---|
| `main.c` | Starts the peripherals, then formats and sends a reading every 500 ms |
| `multichannel.c` | SysTick delay, ADC, DMA and USART1 drivers |
| `multichannel.h` | Clock and baud settings, `adc_buf[]`, function declarations |

### Settings

| Setting | Value |
|---|---|
| Baud rate | 115200 |
| Data / parity / stop | 8 / none / 1 |
| ADC resolution | 12-bit (0 to 4095) |
| Output rate | One reading every 500 ms |

### Example output

```
Potentiometer: 2048
Potentiometer: 2051
Potentiometer: 3977
```

## How to run

1. Open the project in STM32CubeIDE.
2. Connect the Discovery board to the PC over the mini-USB (ST-LINK) port.
3. Build and flash the firmware.
4. Connect the CP2102 as shown above and open its COM port in RealTerm at 115200 baud.
5. Turn the potentiometer and watch the value change from 0 to about 4095.

## Current status

The logger works end to end: the potentiometer reading streams to the PC terminal.

## Limitations

- It samples a **single channel (PB1)**. `ADC_NUM_CH` and scan mode are already in the code, but only one channel is configured.
- The clock is the default 16 MHz HSI, so the ADC and UART timings depend on it. If you add a PLL, update `HCLK_HZ` and `PCLK2_HZ` in `multichannel.h`.
- The output is plain text with no timestamps.

## Adding more channels

1. Increase `ADC_NUM_CH` in `multichannel.h`.
2. Set the pin to analog mode and set its sample time.
3. Set the sequence length in `SQR1` and the channel order in `SQR3`.
4. Pass the new buffer size to `DMA_configs()`.

## Possible improvements

- Add a second input, such as a temperature sensor
- Add timestamps or a simple data frame
- Use the DMA transfer-complete flag instead of a fixed delay
- Plot the values live on the PC

## What I learned

- Configuring ADC, DMA and USART registers directly from the reference manual
- Moving data with DMA in both directions, ADC to memory and memory to UART
- Debugging ST-LINK and CP2102 driver and connection problems

## License

MIT License. See `LICENSE`.

## Author

**Haris Siddiqi**: Computer Engineering student at FAST-NUCES, Lahore
[LinkedIn](https://www.linkedin.com/in/haris-siddiqi-337122330/)
