# Nucleo speech synthesizer

Formant speech synthesizer for the NUCLEO-F446RE.

## Wiring
Audio comes out of **A2** (PA4). Connect A2 -> 1 to 10 uF capacitor -> amplified
speaker input, and GND to the amplifier ground. Do not drive a bare speaker.

## Use
Close any other serial program, then:

    python say.py

or use any terminal at COM3, 115200 baud. A short press of the blue button speaks a demo. Hold it for one second to
hear the Gettysburg Address (or type `/g`); press again to stop.

## English
Type ordinary sentences; numbers are spoken. `/t some words` shows the phonemes
chosen. Put phonemes in [brackets] to fix a word the rules get wrong. Add it
to the `words` list in text.c to make the fix permanent.

## Phonemes
Vowels: IY IH EH AE AA AH AO UH UW ER AX, and EY AY OY AW OW
Glides and liquids: W Y R L.  Nasals: M N NG
Fricatives: F V TH DH S Z SH ZH HH.  Stops: P B T D K G.  Affricates: CH JH
Q = glottal stop, _ = short silence, 1 after a vowel = stress, . , ? = phrase end

Settings: /p pitch(Hz)  /s speed(%)  /f voice size(%)  /w 1 whisper  /h help

## Files
synth.c is the synthesizer (phoneme table at the top), main.c the board code.
`.\build.ps1 -Flash` rebuilds and programs the board.
