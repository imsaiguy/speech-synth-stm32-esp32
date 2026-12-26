/* English text to phonemes. */
#ifndef TEXT_H
#define TEXT_H

/* Writes a phoneme string that synth_prepare() accepts. */
void text_to_phonemes(const char *text, char *out, int max);

#endif
