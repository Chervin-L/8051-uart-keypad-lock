# 8051 Keypad Lock, Temperature Monitor and Voice Readout

[简体中文](./README_ch.md) · [V1 firmware](./v1-single-mcu/) · [V2 firmware](./v2-dual-mcu/串口通信/)

This course project combines a six-digit keypad lock, temperature monitoring, ultrasonic ranging and voice prompts. **V1** runs all four functions on one MCU. **V2** checks the passcode on a separate keypad board. When the code is correct, the monitoring board receives a UART message, updates the LEDs and plays the “Correct” prompt.

> [!NOTE]
> Both MCUs have limited timers and other resources. With several functions running at once, resource conflicts frequently disrupt UART communication. This project is intended for coursework only.

## Demo videos

Bilingual V2 demo

https://github.com/user-attachments/assets/7981c96d-2e3f-42aa-b32e-fd6bec32edfd

Original recording

https://github.com/user-attachments/assets/392e7ba6-1583-46a6-8a57-10a6730e329f

| V1 · Single MCU | V2 · Two MCUs over UART |
| --- | --- |
| One STC89C52RC handles the keypad, sensing, display and audio. | An STC15F2K60S2 validates the code. An STC89C52RC handles sensing and feedback. |
| Six probes. The main screen shows T1–T4 and the ranging screen shows the mean of T5 and T6. | Three probes. The main screen shows T1 and T2. A button displays and announces the water temperature from T3. |
| A valid code opens the temperature screen. | Monitoring starts independently. The keypad board sends the verification result over UART. |

## V1 · Six probes on one MCU

[Keil project](./v1-single-mcu/132.uvproj) · [C source](./v1-single-mcu/132.c) · [Proteus circuit](./v1-single-mcu/1602P1.pdsprj) · [Author’s original article](https://blog.csdn.net/m0_51932187/article/details/120634068)

### Prototype and measurements

| Front, rear and parts list | Startup, temperature and ranging screens |
| :---: | :---: |
| ![V1 assembly, soldering and parts list](./docs/v1/51prototype.jpg) | ![The LCD showing startup, four temperatures and the combined ranging screen](./docs/v1/hardware_running.jpg) |

The LCD masks each digit with an asterisk. A 74HC595 drives LEDs that count the digits entered. Three incorrect attempts trigger a repeating alarm. A valid code opens the four-channel display. In the ranging photo, the top row shows the mean of the other two probes (**23.4 °C**) and the bottom row shows the distance (**0.05 m**).

### Temperature and distance tests

| Water temperature | Ultrasonic ranging |
| :---: | :---: |
| ![Water temperature reading of 19.0 °C](./docs/v1/temperature_test.jpg) | ![Ultrasonic distance reading in meters](./docs/v1/distance_test.jpg) |

These photographs show separate tests. The complete V1 system shown above combines mean temperature and distance on one screen.

### Controls

| Control | What happens |
| --- | --- |
| Matrix key `15`, then six digits | Start entry from the welcome screen. The demo code is `123456`. The sixth digit triggers comparison. |
| Matrix key `14` | Delete the last digit and update the LEDs. |
| [K1 / P3.2 / INT0](./v1-single-mcu/132.c#L1013) | Show the mean of T5 and T6 alongside the HC-SR04-P distance. Matrix key `10` returns to T1–T4. |
| [K2 / P3.3 / INT1](./v1-single-mcu/132.c#L1045) | Read T1–T4 again and announce their mean to one decimal place through the WT588D. |
| Matrix key `13` | Enter and confirm a replacement code. It lives in RAM and resets on restart. The routine overwrites the old code before confirmation. |

Key numbers come from [the scanner](./v1-single-mcu/132.c#L564). K1 and K2 follow the interrupt handlers, which reverse the button order described in the article.

### Proteus simulation and probe identification

| Proteus before and after startup | Individual DS18B20 ROM IDs |
| :---: | :---: |
| <img src="./docs/v1/simulation.jpg" height="400" alt="Proteus circuit and LCD before and after startup"> | <img src="./docs/v1/probe-id_ds18b20.jpg" height="400" alt="Five DS18B20 ROM IDs on the LCD"> |

The left image shows the LCD at startup. The right image records five probe IDs. The firmware expects six. Connect one probe at a time and record its ROM ID in the byte order used by the [address table](./v1-single-mcu/132.c#L15).

For example, the third screen reads `DC3C01F096F67428`. Reversing the byte order gives `28 74 F6 96 F0 01 3C DC`.

<details>
<summary>V1 pin assignments and shared pin</summary>

| Module | Firmware pin assignments |
| --- | --- |
| 4×4 keypad | P1 |
| LCD1602 | RS, RW and EN on P0.0–P0.2. D4–D7 on P2.4–P2.7. |
| DS18B20 and JQ8900 | 1-Wire DQ on P0.3. Single-wire audio commands on P0.4. |
| HC-SR04-P | Trig on P0.6 and Echo on P0.7 |
| WT588D | RST, SCL, CS, SDA and BUSY on P2.4 through P2.0, in descending order |
| 74HC595 | SER, RCLK1 and SRCLK on P3.4–P3.6 |

**Check P2.4 before wiring.** The source assigns this pin to both LCD D4 and WT588D reset. Verify the physical circuit and reset behavior.

</details>

## V2 · Two microcontrollers linked over UART

Compared with V1, V2 adds **an STC15F2K60S2 keypad board, a second LCD1602 and a UART link**. The keypad board handles entry, verification and passcode changes while the monitor continues to display temperatures. V2 uses three probes instead of six. Channels A and B remain visible, and channel C provides the water temperature for display and voice readout.

[Dual-MCU Proteus circuit](./v2-dual-mcu/simulation/LCDShow.pdsprj)

The bilingual demo and the original recording are shown in [Demo videos](#demo-videos).

The video covers the startup prompt at **00:53**, water temperature at **01:21**, ranging at **01:33**, passcode entry at **02:03** and a passcode change at **02:36**.

### Program flow and Proteus simulation

![V2 program flow showing the monitor polling the UART and the keypad checking a passcode and sending a result](./docs/v2/program-flow-en.svg)

**Figure 3.1. Dual-board program flow.** This diagram follows the current firmware. Solid lines show control flow on each board. The dashed green arrow shows the UART transfer. A valid passcode sends `0x07` to the monitor before the keypad waits for key `13` to change the code. Three consecutive incorrect entries trigger a continuous alarm.

The monitor handles two external interrupts. [K1 / INT0](./v2-dual-mcu/串口通信/twos.c#L572) displays and announces the water temperature on channel C. [K2 / INT1](./v2-dual-mcu/串口通信/twos.c#L614) starts continuous ranging until reset. The button labels follow the firmware and differ from the original report.

![Course report Fig. 3.2 showing three probes on the left, the keypad on the right and two LCDs](./docs/v2/proteus-uart.png)

**Figure 3.2. Dual-MCU Proteus circuit.** The added controller on the right drives its own LCD and scans the matrix keypad. The sensor circuit remains on the left. Each simulated DS18B20 ROM ID must match its firmware entry. The report’s simulation omitted the JQ8900 and WT588D modules. The hardware video demonstrates the voice prompts.

### Hardware on each board

| Keypad · STC15F2K60S2 | Monitor · STC89C52RC |
| :---: | :---: |
| ![Matrix keypad, LCD and controller](./docs/v2/15__keypad.jpg) | ![Ultrasonic sensor, LCD and probe wiring](./docs/v1/51monitor.jpg) |
| ![Keypad solder joints and LCD wiring](./docs/v2/15__keypad_back.jpg) | ![Rear wiring of the monitoring board](./docs/v1/51monitor-back.jpg) |
| [Keil project](./v2-dual-mcu/串口通信/two.uvproj) · [Verification and UART transmission](./v2-dual-mcu/串口通信/two15.c) | [Keil project](./v2-dual-mcu/串口通信/twos.uvproj) · [UART reception and sensing](./v2-dual-mcu/串口通信/twos.c) |

### Passcode verification and UART feedback

1. **Enter the code.** The STC15 scans P1 and checks six digits locally. On success, [the sender](./v2-dual-mcu/串口通信/two15.c#L354) writes `0x07` to the UART. The digits stay on the keypad board.
2. **Observe the response.** [The receiver](./v2-dual-mcu/串口通信/twos.c#L551) reads the byte from `SBUF`, passes it to the 74HC595 and selects the corresponding JQ8900 track. Both programs target 9600 baud. Check each oscillator and timer setting before connecting the boards.
## Build and reproduce

1. Open the desired project in Keil µVision with C51 and the corresponding STC device support. Read source comments as GBK. V1 and the V2 monitor include `reg52.h`. The V2 keypad needs `stc15.h`. All three use `intrins.h`.
2. Replace the probe ROM addresses with those on your bench. Build **one** target for V1 or **both** targets for V2 using **Rebuild all target files**. The configured outputs are shown below.
3. In Proteus, check the MCU model, clock and Program File before running. V1 uses an AT89C51 simulation model. V2 uses AT89C51 and AT89C52 models. Both circuits specify 12 MHz. Check the Keil target descriptions and actual crystals independently.
4. For speech, use the [WT588D project, BIN and WAV clips](./resources/wt588d/) and [JQ8900 tracks](./resources/jq8900/). Relink the WAV folder locally before rebuilding the voice project. Its original Windows profile path was replaced with a placeholder. Check active-low BUSY, clip addresses and track order. The audio BIN is separate from the MCU HEX files.

| Target | HEX path relative to its Proteus circuit |
| --- | --- |
| V1 controller | `Objects/132.hex` |
| V2 keypad | `../串口通信/Objects/two.hex` |
| V2 monitor | `../串口通信/Objects/twos.hex` |

Keep the V2 folder name `串口通信` (“serial communication”) so the saved Proteus references resolve. Build outputs, vendor installers and unrelated example projects are excluded.

## Debugging notes

| Observation | Diagnosis or next check |
| --- | --- |
| Flashing failed or the board stayed in reset | The original build had RX pin contention, persistent CH340 power and a separate reset-switch wiring fault. Checking the minimal circuit isolated them. |
| LCD text was garbled only on hardware | The [V1 initialization](./v1-single-mcu/132.c#L179) sends `0x30` three times, then `0x20`, before selecting four-bit mode. |
| One probe responded, or a reading stopped changing | Record each ROM address and use [Match ROM](./v1-single-mcu/132.c#L300). Swapping probes exposed a sensor that returned its ID but failed to update its reading. |
| WT588D remained silent | The original tests checked the speaker, socket and BUSY signal, then adopted the module manual’s [three-wire timing](./v1-single-mcu/132.c#L462). |
| V2 sends once but may stall on another attempt | [SendData](./v2-dual-mcu/串口通信/two15.c#L480) sets `busy`. No clear operation appears in that source. Test repeated transmissions and verify UART interrupt handling. |
| Ranging interferes with serial reception | [V2 ranging](./v2-dual-mcu/串口通信/twos.c#L614) overwrites `TMOD` and stays in the interrupt. Both versions wait for Echo without a timeout. |
