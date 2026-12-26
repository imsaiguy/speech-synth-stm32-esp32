/* Speech synthesizer for NUCLEO-F446RE, bare metal.
 *
 * Audio: PA4 (header A2), DAC1, 16 kHz.
 * Serial: ST-LINK virtual COM port, 115200 baud (USART2, PA2/PA3).
 * Blue button B1 (PC13): short press speaks a demo sentence, holding it for a
 * second recites the Gettysburg Address. Press again to stop the recital.
 */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "synth.h"
#include "text.h"
#include "gettysburg.h"

#define REG(a)      (*(volatile uint32_t *)(a))
#define RCC_CR      REG(0x40023800)
#define RCC_PLLCFGR REG(0x40023804)
#define RCC_CFGR    REG(0x40023808)
#define RCC_AHB1ENR REG(0x40023830)
#define RCC_APB1ENR REG(0x40023840)
#define FLASH_ACR   REG(0x40023C00)
#define GPIOA_MODER REG(0x40020000)
#define GPIOA_AFRL  REG(0x40020020)
#define GPIOC_IDR   REG(0x40020810)
#define U2_SR       REG(0x40004400)
#define U2_DR       REG(0x40004404)
#define U2_BRR      REG(0x40004408)
#define U2_CR1      REG(0x4000440C)
#define TIM6_CR1    REG(0x40001000)
#define TIM6_DIER   REG(0x4000100C)
#define TIM6_SR     REG(0x40001010)
#define TIM6_ARR    REG(0x4000102C)
#define DAC_CR      REG(0x40007400)
#define DAC_DHR12R1 REG(0x40007408)
#define NVIC_ISER1  REG(0xE000E104)
#define SYST_CSR    REG(0xE000E010)
#define SYST_RVR    REG(0xE000E014)

#define LONG_PRESS_MS 1000

#define DEMO "HH AX L OW1 , AY1 AE M AX N UW1 K L IY OW ."

/* audio ring buffer, emptied by the sample timer */
#define ABUF 1024
static volatile int16_t abuf[ABUF];
static volatile unsigned ahead, atail;

void TIM6_DAC_IRQHandler(void)
{
    TIM6_SR = 0;
    if (atail != ahead) {
        DAC_DHR12R1 = 2048 + abuf[atail];
        atail = (atail + 1) % ABUF;
    }
}

static int button(void) { return !(GPIOC_IDR & (1 << 13)); }

/* a new press during the recital stops it */
static int reciting, stopped, released;

static void play(int v)
{
    if (reciting) {
        if (!button()) released = 1;
        else if (released) stopped = 1;
        if (stopped) return;            /* discard the rest */
    }
    unsigned next = (ahead + 1) % ABUF;
    while (next == atail) { }
    abuf[ahead] = v;
    ahead = next;
}

/* serial */
static volatile char rxbuf[1024];
static volatile unsigned rxh, rxt;

void USART2_IRQHandler(void)
{
    if (U2_SR & 0x28) {                 /* data or overrun */
        char c = U2_DR;
        unsigned next = (rxh + 1) % sizeof rxbuf;
        if (next != rxt) { rxbuf[rxh] = c; rxh = next; }
    }
}

static void putch(int c) { while (!(U2_SR & 0x80)) { } U2_DR = c; }
static void puts_(const char *s) { while (*s) putch(*s++); }
static void putn(int n)
{
    char t[12]; int i = 0;
    if (n < 0) { putch('-'); n = -n; }
    do { t[i++] = '0' + n % 10; n /= 10; } while (n);
    while (i) putch(t[--i]);
}

static void send_sample(int v) { putch(v & 0xFF); putch((v >> 8) & 0xFF); }

/* English text, or phonemes if the line starts with '[' */
static const char *to_phonemes(char *line)
{
    static char ph[3000];
    while (*line == ' ') line++;
    if (*line != '[') {
        text_to_phonemes(line, ph, sizeof ph);
        return ph;
    }
    char *end = strchr(++line, ']');
    if (end) *end = 0;
    return line;
}

static void say(const char *phonemes, int dump)
{
    const char *bad = "";
    int n = synth_prepare(phonemes, &bad);
    if (n < 0) {
        puts_("unknown phoneme: "); puts_(bad); puts_("\r\n");
        return;
    }
    if (dump) {                         /* send samples to the PC */
        puts_("PCM "); putn(n); puts_("\r\n");
        synth_run(send_sample);
    } else {
        synth_run(play);
    }
    puts_("ok\r\n");
}

static void recite(void)
{
    reciting = 1;
    stopped = released = 0;
    for (int i = 0; i < GETTYSBURG_PIECES && !stopped; i++) {
        static char piece[128];
        strncpy(piece, gettysburg[i], sizeof piece - 1);
        say(to_phonemes(piece), 0);
    }
    reciting = 0;
    while (button()) { }
}

/* wait up to LONG_PRESS_MS to see which kind of press this is */
static void button_pressed(void)
{
    int ms = 0;
    SYST_CSR;                           /* clear the tick flag */
    while (button() && ms < LONG_PRESS_MS)
        if (SYST_CSR & (1 << 16)) ms++;
    if (ms >= LONG_PRESS_MS) recite();
    else if (ms > 20) say(DEMO, 0);     /* shorter than that is noise */
}

static void help(void)
{
    puts_("\r\nNucleo speech synthesizer. Audio on A2.\r\n"
          "Type English and press Enter. Phonemes go in [brackets].\r\nPhonemes: ");
    const char *s;
    for (int i = 0; (s = synth_names(i)); i++)
        if (*s) { puts_(s); putch(' '); }
    puts_("\r\nQ = glottal stop, 1 after a vowel = stress, . , ? = pauses\r\n"
          "/p 110 pitch Hz   /s 100 speed %   /f 100 voice size %\r\n"
          "/w 1 whisper      /t <text> show phonemes      /h help\r\n"
          "/g recite the Gettysburg Address (or hold the blue button)\r\n"
          "Example: [" DEMO "]\r\n");
}

static void command(char *l)
{
    int v = atoi(l + 2);
    switch (l[1]) {
    case 'p': if (v >= 50 && v <= 400) voice.pitch = v; break;
    case 's': if (v >= 30 && v <= 300) voice.speed = v; break;
    case 'f': if (v >= 70 && v <= 150) voice.size = v; break;
    case 'w': voice.whisper = v != 0; break;
    case 'g': recite(); return;
    case 'd': say(to_phonemes(l + 2), 1); return;
    case 't': puts_(to_phonemes(l + 2)); puts_("\r\n"); break;
    default:  help(); return;
    }
    puts_("ok\r\n");
}

static void init(void)
{
    /* 168 MHz from the 16 MHz internal oscillator */
    FLASH_ACR = 5 | (7 << 8);
    RCC_PLLCFGR = 8 | (168 << 6) | (7 << 24) | (2 << 28);
    RCC_CR |= 1 << 24;
    while (!(RCC_CR & (1 << 25))) { }
    RCC_CFGR = (5 << 10) | (4 << 13);   /* APB1 /4, APB2 /2 */
    RCC_CFGR |= 2;
    while ((RCC_CFGR & 0xC) != 0x8) { }

    RCC_AHB1ENR |= (1 << 0) | (1 << 2);             /* GPIOA, GPIOC */
    RCC_APB1ENR |= (1 << 4) | (1 << 17) | (1 << 29);/* TIM6 USART2 DAC */
    (void)RCC_APB1ENR;

    /* PA2, PA3 = USART2; PA4 = analog */
    GPIOA_MODER = (GPIOA_MODER & ~0x3F0u) | (2 << 4) | (2 << 6) | (3 << 8);
    GPIOA_AFRL = (GPIOA_AFRL & ~0xFF00u) | 0x7700;

    U2_BRR = 365;                       /* 42 MHz / 115200 */
    U2_CR1 = (1 << 13) | (1 << 5) | (1 << 3) | (1 << 2);

    DAC_DHR12R1 = 2048;
    DAC_CR = 1;

    TIM6_ARR = 84000000 / FS - 1;
    TIM6_DIER = 1;
    TIM6_CR1 = 1;

    SYST_RVR = 168000 - 1;              /* 1 ms tick, polled */
    SYST_CSR = 5;

    NVIC_ISER1 = (1 << (38 - 32)) | (1 << (54 - 32));
}

int main(void)
{
    static char line[512];
    unsigned len = 0;
    init();
    help();
    for (;;) {
        if (button()) {
            button_pressed();
            while (button()) { }
        }
        if (rxt == rxh) continue;
        char c = rxbuf[rxt];
        rxt = (rxt + 1) % sizeof rxbuf;
        if (c == '\r' || c == '\n') {
            if (!len) continue;
            line[len] = 0;
            len = 0;
            puts_("\r\n");
            if (line[0] == '/') command(line);
            else say(to_phonemes(line), 0);
        } else if (c == 8 || c == 127) {
            if (len) { len--; puts_("\b \b"); }
        } else if (len < sizeof line - 1) {
            line[len++] = c;
            putch(c);
        }
    }
}

/* ---------- startup ---------- */
extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;

void Reset_Handler(void)
{
    REG(0xE000ED88) |= 0xF << 20;       /* enable the FPU */
    __asm volatile ("dsb; isb");
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;
    main();
    for (;;) { }
}

static void Default_Handler(void) { for (;;) { } }

__attribute__((section(".isr_vector"), used))
static void (*const vectors[16 + 97])(void) = {
    [0] = (void (*)(void))&_estack,
    [1] = Reset_Handler,
    [2 ... 15] = Default_Handler,
    [16 ... 16 + 37] = Default_Handler,
    [16 + 38] = USART2_IRQHandler,
    [16 + 39 ... 16 + 53] = Default_Handler,
    [16 + 54] = TIM6_DAC_IRQHandler,
    [16 + 55 ... 16 + 96] = Default_Handler,
};
