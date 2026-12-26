# Formant speech synthesizer for STM32 and ESP32

A small Klatt-style formant synthesizer written in C. Type English and the board
speaks it: letter-to-sound rules pick the phonemes and the audio is computed
live at 16 kHz, with no recorded speech.

| Folder | Board | Audio out |
|---|---|---|
| [nucleo_speech](nucleo_speech/) | NUCLEO-F446RE (bare metal, no HAL) | 12-bit DAC, A2 (PA4) |
| [speech_ttgo](speech_ttgo/) | TTGO T-Display (Arduino) | 8-bit DAC, GPIO25 |

Both use the same `synth.c` and `text.c`. Each folder has its own copy so it
builds on its own.

Listen: [demo](nucleo_speech/demo.wav) and the
[Gettysburg Address](nucleo_speech/gettysburg.wav).

## Credits
The letter-to-sound rules are written in the style of the 1976 Naval Research
Laboratory rules (NRL Report 7948). The synthesizer follows the design Dennis
Klatt published in 1980. No eSpeak code is used.

Written with Claude Code.

## License
MIT, see [LICENSE](LICENSE).
