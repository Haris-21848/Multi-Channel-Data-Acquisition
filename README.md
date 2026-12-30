# STM32F407 ADC → DMA → UART Data Logger

A baremetal data acquisition system on the **STM32F407** (STM32F4 Discovery). An analog input is sampled by the ADC, transferred by DMA, and streamed over UART through a **CP2102** USB-to-serial bridge to a PC terminal such as **RealTerm**.

## How it works

```
Potentiometer → ADC2 (PB1) → DMA2 → USART1 (PB6/PB7) → CP2102 → PC (RealTerm)
```

1. The ADC converts the analog voltage on **PB1**.
2. **DMA2** moves the converted values without CPU involvement.
3. **USART1** sends the values to the CP2102, which presents them to the PC as a virtual COM port.
4. RealTerm displays the live readings.

## Hardware

| Item | Details |
|---|---|
| Board | STM32F4 Discovery (STM32F407VG) |
| Analog input | Potentiometer on **PB1** |
| ADC | ADC2 |
| DMA | DMA2 |
| UART | USART1: **PB6 (TX)**, **PB7 (RX)** |
| USB-UART bridge | CP2102 module |
| Programming | On-board ST-LINK over mini-USB |

### Wiring

| STM32 | CP2102 |
|---|---|
| PB6 (TX) | RX |
| PB7 (RX) | TX |
| GND | GND |

Connect the potentiometer's outer pins to 3.3 V and GND and its wiper to **PB1**.

## Software

- Language: **C**, written at **register level** (no HAL)
- IDE: **STM32CubeIDE**
- Terminal: **RealTerm** (or any serial terminal)
- Reference: STM32F407 reference manual and datasheet

### Files

| File | Purpose |
|---|---|
| `main.c` | Application entry point |
| `multichannel.c` / `multichannel.h` | ADC, DMA and USART1 setup and handling |

## Settings

Set RealTerm (or your terminal) to match the firmware:

- Port: the CP2102 COM port
- Baud rate: **<your 115200>**
- Data bits / parity / stop bits: **8 / none / 1**

## How to run

1. Open the project in STM32CubeIDE.
2. Connect the Discovery board to the PC over the mini-USB port (ST-LINK).
3. Build and flash the firmware.
4. Connect the CP2102 as shown above and open its COM port in RealTerm.
5. Turn the potentiometer and watch the values change.

## Current status

The logger works end to end: the potentiometer reading is streamed to the PC terminal.

## Limitations

- It currently samples a **single channel (PB1)**. The code structure is meant to grow to several channels, but that is not implemented yet.
- The output is plain text values with no timestamps.

## Possible improvements

- Add more ADC channels with scan mode and DMA
- Add a temperature sensor as a second input
- Add timestamps or a simple data frame format
- Plot the data live on the PC

## What I learned

- Configuring ADC, DMA and USART registers directly from the reference manual
- Moving data with DMA instead of the CPU
- Debugging clock, pin and driver issues (ST-LINK and CP2102)

## License

MIT License. See `LICENSE`.

## Author

**Haris Siddiqi**: Computer Engineering student at FAST-NUCES, Lahore
[LinkedIn](https://www.linkedin.com/in/haris-siddiqi-337122330/)
