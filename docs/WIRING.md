# Wiring aur power

Power off karke connections banayein. Board ki silkscreen par GPIO number dekhein. Header ka physical pin number GPIO se alag ho sakta hai.

![JARVIS complete wiring overview](diagrams/complete-wiring.png)

GPIO number se wire dhoondhne ke liye [ESP32 GPIO connection table](diagrams/README.md#esp32-gpio-connection-table) dekhein. Neeche ki table mein power aur speaker terminals bhi diye hain.

| Device pin           | Connect to              | Kaam                |
| -------------------- | ----------------------- | ------------------- |
| INMP441 VDD          | ESP32 3V3               | Mic power           |
| INMP441 GND          | GND                     | Common reference    |
| INMP441 SCK / BCLK   | GPIO26                  | I2S0 clock          |
| INMP441 WS / LRCLK   | GPIO25                  | I2S0 word select    |
| INMP441 SD           | GPIO33                  | Mic se ESP32 data   |
| INMP441 L/R          | GND                     | Left slot select    |
| MAX98357A VIN        | Regulated 5V            | Amp power           |
| MAX98357A GND        | Supply aur ESP32 GND    | Common reference    |
| MAX98357A BCLK       | GPIO27                  | I2S1 clock          |
| MAX98357A LRC        | GPIO14                  | I2S1 word select    |
| MAX98357A DIN        | GPIO22                  | ESP32 se amp data   |
| MAX98357A SPK+       | Speaker positive        | Differential output |
| MAX98357A SPK−       | Speaker negative        | Differential output |
| Button               | GPIO32 aur GND ke beech | Press par LOW       |
| Optional onboard LED | GPIO2                   | Recording active    |

## Module lagane ka kram

1. Standalone supply ke 5V aur common GND connections pehle trace karein. Mic ka VDD board ke 3V3 se aata hai. [Power diagram](diagrams/power.png)
2. Mic ka L/R GND par jodein. SCK aur WS clock inputs hain, SD se samples GPIO33 par aate hain. [Mic diagram](diagrams/microphone.png)
3. Amp ka DIN GPIO22 se jodein. Speaker positive aur negative ko amp ke SPK+ aur SPK− par lagayein. [Amp aur speaker diagram](diagrams/amplifier-speaker.png)
4. Button ke aise do contacts GPIO32 aur GND par lagayein jo sirf dabaane par judte hain. Software 30 ms debounce karta hai. [Button aur LED diagram](diagrams/button-led.png)

Standalone power ke liye apne DevKit ka marked 5V/VIN input verify karke regulated 5V lagayein. Mic ko board ke 3V3 se supply dein. Saare logic grounds saath jodein. USB se testing ke waqt DevKit ke 5V input par doosra supply source lagane se pehle board ki power-isolation wiring check karein.

Speaker ke dono terminals amplifier se driven hote hain. SPK− ko bhi amplifier par hi rakhein. 8 Ω, 12 W speaker par 12 W uski rating hai. Actual output chhota MAX98357A aur 5V supply tay karte hain. Default software volume low hai. Agar breakout par SD/EN pin hai, uski onboard enable configuration check karein. Dono I2S output slots mein same samples aate hain. [MAX98357A breakout pinout](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts)

INMP441 ka sound port khula rakhein. 32-bit I2S slots mein driver left slot ke upper 24 bits se signed samples leta hai. `Mode::Mic` mein pehle normal speech par RMS aur peak check karein. [INMP441 datasheet](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf)
