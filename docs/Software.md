# 💻 Software Design & Drivers

The firmware is written in standard C (`libc`), emphasizing direct register manipulation (`avr/io.h`).

### Custom Drivers
* **`wokwi_dht`**: Implementation of the 40-bit custom digital protocol. Interrupts are disabled (`cli()`) during critical timing sequences.
* **`wokwi_adc`**: Internal temperature sensing using the microcontroller's ADC. Formula: `T = (voltage - 0.5) * 100.0`.
* **`wokwi_display`**: Implements multiplexing logic triggered by the 1ms timer ISR.

### Interrupt-Driven Design
The system relies on a **1ms TIMER1 ISR** to manage:
1. **Display Refresh**: Cycling through the 4 digits.
2. **Debouncing**: Polling the 'Mode' button with a 50ms interval.
