# TTGO T-Display speech synthesizer

Formant speech synthesizer for the TTGO T-Display (original ESP32).

## Wiring
Audio comes out of **GPIO25** (DAC1). Connect GPIO25 -> 1 to 10 uF capacitor ->
amplified speaker input, and GND to the amplifier ground. Do not drive a bare
speaker.

## Build
Needs the Arduino ESP32 core 3.x and the Adafruit GFX and Adafruit ST7789
libraries. Board: LilyGo T-Display.

    arduino-cli compile --upload -p COMx --fqbn esp32:esp32:lilygo_t_display speech_ttgo

If the upload fails, add `:UploadSpeed=115200` to the board name.

## Use
A short press of the GPIO0 button speaks a greeting; hold it for one second for
the Gettysburg Address. GPIO35 starts the Address at once. Either button stops.

`python say.py` lets you type English from the PC (needs pyserial; set `PORT`
at the top of the file). Phonemes and commands are described in the
[Nucleo README](../nucleo_speech/README.md).
