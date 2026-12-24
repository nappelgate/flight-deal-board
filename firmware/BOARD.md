# Board: Waveshare ESP32-S3-Touch-LCD-7, Rev1.2

Read from the chip on 2026-12-24: ESP32-S3 rev 0.2, 16 MB flash, 8 MB octal PSRAM.

## Flashing
- Use the USB-C port marked **UART1** (CH343 chip, shows up as a COM port).
- The small UART switch must be on **UART1**. On UART2 the PC sees the COM port but the chip never answers.
- Automatic reset works, so BOOT is not normally needed.
- The backlight is on/off only (CH422G expander); it can't be dimmed.

## Size (mm, measured by hand and checked against Waveshare's drawing)
- Glass 192.96 x 110.76 x 1.2; visible area 154.88 x 86.72
- Depth from the glass front: metal back 6.85, mounting tabs 8.65-8.75, tallest part 18.22, UART1 center about 11.74
- 190 px QR code = 36.8 mm wide (target: at least 35)
