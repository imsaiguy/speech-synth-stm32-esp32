/* English text to phonemes: an exception list for common irregular words,
 * then letter-to-sound rules in the style of the 1976 US Naval Research
 * Laboratory report (NRL 7948). Numbers and symbols are spelled out.
 *
 * Rule contexts:  ' ' word boundary   # one or more vowels
 *   : any number of consonants   ^ one consonant   . voiced consonant
 *   + E I or Y   % suffix (E ER ES ED ELY ING)
 */
#include <string.h>
#include <ctype.h>
#include "text.h"

typedef struct { const char *left, *match, *right, *out; } rule_t;

static const rule_t rules[] = {
    /* A */
    {" ","A"," ","AX"}, {" ","ARE"," ","AA R"}, {" ","AR","O","AX R"},
    {"","AR","#","EH R"}, {" :","ANY","","EH N IY"}, {"","A","WA","AX"},
    {"","AW","","AO"}, {"#:","ALLY","","AX L IY"}, {" ","AL","#","AX L"},
    {"","AGAIN","","AX G EH N"}, {"#:","AG","E","IH JH"},
    {" :","ABLE","","EY B AX L"}, {"","ABLE","","AX B AX L"},
    {"","A","^+#","EY"}, {"","ANG","+","EY N JH"}, {"","A","^%","EY"}, {"","A","^Y ","EY"}, {"#:","A"," ","AX"},
    {"","ARR","","AX R"}, {" :","AR"," ","AA R"}, {"","AR"," ","ER"},
    {"","AR","","AA R"}, {"","AIR","","EH R"}, {"","AI","","EY"},
    {"","AY","","EY"}, {"","AU","","AO"}, {"#:","AL"," ","AX L"},
    {"#:","ALS"," ","AX L Z"}, {"","ALK","","AO K"}, {"","AL","^","AO L"},
    {" :","ABL","","EY B AX L"}, {"","A","^E ","EY"}, {"","A","^ES ","EY"},
    {"","A","","AE"},
    /* B */
    {" ","BE","^#","B IH"}, {"","BEING","","B IY IH NG"},
    {" ","BOTH"," ","B OW TH"}, {" ","BUS","#","B IH Z"},
    {"","BUIL","","B IH L"}, {"","BB","","B"}, {"","B","","B"},
    /* C */
    {" ","CH","^","K"}, {"^E","CH","","K"}, {"","CH","","CH"},
    {" S","CI","#","S AY"}, {"","CI","A","SH"}, {"","CI","O","SH"},
    {"","CI","EN","SH"}, {"","C","+","S"}, {"","CK","","K"},
    {"","COM","%","K AH M"}, {"","CC","+","K S"}, {"","CC","","K"},
    {"","C","","K"},
    /* D */
    {"#:","DED"," ","D IH D"}, {".E","D"," ","D"}, {"#:^E","D"," ","T"},
    {" ","DE","^#","D IH"}, {" ","DO"," ","D UW"}, {" ","DOES","","D AH Z"},
    {" ","DOING","","D UW IH NG"}, {"","DU","A","JH UW"}, {"","DG","+","JH"},
    {"","DD","","D"}, {"","D","","D"},
    /* E */
    {"#:","E"," ",""}, {"':^","E"," ",""}, {" :","E"," ","IY"},
    {"#","ED"," ","D"}, {"#:","E","D ",""}, {"","EV","ER","EH V"},
    {"","E","^%","IY"}, {"","ERI","#","IY R IY"}, {"","ERI","","EH R IH"},
    {"#:","ER","#","ER"}, {"","ER","#","EH R"}, {"","ER","","ER"},
    {" ","EVEN","","IY V EH N"}, {"#:","E","W",""}, {"@","EW","","UW"},
    {"","EW","","Y UW"}, {"","E","O","IY"}, {"#:&","ES"," ","IH Z"},
    {"#:","E","S ",""}, {"#:","ELY"," ","L IY"}, {"#:","EMENT","","M EH N T"},
    {"","EFUL","","F UH L"}, {"","EE","","IY"}, {"","EARN","","ER N"},
    {" ","EAR","^","ER"}, {"","EAD","","EH D"}, {"#:","EA"," ","IY AX"},
    {"","EA","SU","EH"}, {"","EA","","IY"}, {"","EIGH","","EY"},
    {"","EI","","IY"}, {" ","EYE","","AY"}, {"","EY","","IY"},
    {"","EU","","Y UW"}, {"","E","","EH"},
    /* F */
    {"","FUL","","F UH L"}, {"","FF","","F"}, {"","F","","F"},
    /* G */
    {"","GIV","","G IH V"}, {" ","G","I^","G"}, {"","GE","T","G EH"},
    {"SU","GGES","","G JH EH S"}, {"","GG","","G"}, {" B#","G","","G"},
    {"","G","+","JH"}, {"","GREAT","","G R EY T"}, {"#","GH","",""},
    {"","G","","G"},
    /* H */
    {" ","HAV","","HH AE V"}, {" ","HERE","","HH IY R"},
    {" ","HOUR","","AW ER"}, {"","HOW","","HH AW"}, {"","H","#","HH"},
    {"","H","",""},
    /* I */
    {" ","IN","","IH N"}, {" ","I"," ","AY"}, {"","IN","D ","AY N"},
    {"","IER","","IY ER"}, {"#:R","IED","","IY D"}, {"","IED"," ","AY D"},
    {"","IEN","","IY EH N"}, {"","IE","T","AY EH"}, {" :","I","%","AY"},
    {"","I","%","IY"}, {"","IE","","IY"}, {"","I","^+:#","IH"},
    {"","IR","#","AY R"}, {"","IZ","%","AY Z"}, {"","IS","%","AY Z"},
    {"","I","D%","AY"}, {"+^","I","^+","IH"}, {"","I","T%","AY"},
    {"#:^","I","^+","IH"}, {"","I","^+","AY"}, {"","IR","","ER"},
    {"","IGH","","AY"}, {"","ILD","","AY L D"}, {"","IGN"," ","AY N"},
    {"","IGN","^","AY N"}, {"","IGN","%","AY N"}, {"","IQUE","","IY K"},
    {"","I","","IH"},
    /* J K */
    {"","J","","JH"},
    {" ","K","N",""}, {"","KK","","K"}, {"","K","","K"},
    /* L */
    {"","LO","C#","L OW"}, {"L","L","",""}, {"#:^","L","%","AX L"},
    {"","LEAD","","L IY D"}, {"#:^","LE"," ","AX L"}, {"","L","","L"},
    /* M N */
    {"","MOV","","M UW V"}, {"","MM","","M"}, {"","M","","M"},
    {"E","NG","+","N JH"}, {"","NG","R","NG G"}, {"","NG","#","NG G"},
    {"","NGL","%","NG G AX L"}, {"","NG","","NG"}, {"","NK","","NG K"},
    {" ","NOW"," ","N AW"}, {"","NN","","N"}, {"","N","","N"},
    /* O */
    {"","OF"," ","AX V"}, {"","OROUGH","","ER OW"}, {"#:","OR"," ","ER"},
    {"#:","ORS"," ","ER Z"}, {"","OR","","AO R"}, {" ","ONE","","W AH N"},
    {"","BROWN","","B R AW N"}, {"","DOWN","","D AW N"}, {"","TOWN","","T AW N"},
    {"","CROWN","","K R AW N"}, {"","CLOWN","","K L AW N"}, {"","OW","","OW"}, {" ","OVER","","OW V ER"}, {"","OV","","AH V"},
    {"","O","^%","OW"}, {"","O","^EN","OW"}, {"","O","^I#","OW"},
    {"","OL","D","OW L"}, {"","OUGHT","","AO T"}, {"","OUGH","","AH F"},
    {" ","OU","","AW"}, {"H","OU","S#","AW"}, {"","OUS","","AX S"},
    {"","OUR","","AO R"}, {"","OULD","","UH D"}, {"^","OU","^L","AH"},
    {"","OUP","","UW P"}, {"","OU","","AW"}, {"","OY","","OY"},
    {"","OING","","OW IH NG"}, {"","OI","","OY"}, {"","OOR","","AO R"},
    {"","OOK","","UH K"}, {"","OOD","","UH D"}, {"","OO","","UW"},
    {"","O","E","OW"}, {"","O"," ","OW"}, {"","OAR","","AO R"}, {"","OA","","OW"},
    {" ","ONLY","","OW N L IY"}, {" ","ONCE","","W AH N S"},
    {"C","O","N","AA"}, {"","O","NG","AO"}, {" :^","O","N","AH"},
    {"I","ON","","AX N"}, {"#:","ON"," ","AX N"}, {"#^","ON","","AX N"},
    {"","O","ST ","OW"}, {"","OF","^","AO F"}, {"","OTHER","","AH DH ER"},
    {"","OSS"," ","AO S"}, {"#:^","OM","","AH M"}, {"","O","","AA"},
    /* P Q R */
    {"","PH","","F"}, {"","PEOP","","P IY P"}, {"","POW","","P AW"},
    {"","PUT"," ","P UH T"}, {"","PP","","P"}, {"","P","","P"},
    {"","QUAR","","K W AO R"}, {"","QU","","K W"}, {"","Q","","K"},
    {" ","RE","^#","R IY"}, {"","RR","","R"}, {"","R","","R"},
    /* S */
    {"","SH","","SH"}, {"#","SION","","ZH AX N"}, {"","SOME","","S AH M"},
    {"#","SUR","#","ZH ER"}, {"","SUR","#","SH ER"}, {"#","SU","#","ZH UW"},
    {"#","SSU","#","SH UW"}, {"#","SED"," ","Z D"}, {"#","S","#","Z"},
    {"","SAID","","S EH D"}, {"^","SION","","SH AX N"}, {"","S","S",""},
    {".","S"," ","Z"}, {"#:.E","S"," ","Z"}, {"#:^##","S"," ","Z"},
    {"#:^#","S"," ","S"}, {"U","S"," ","S"}, {" :#","S"," ","Z"},
    {" ","SCH","","S K"}, {"","S","C+",""}, {"#","SM","","Z M"},
    {"","S","","S"},
    /* T */
    {" ","THE"," ","DH AX"}, {"","TO"," ","T UW"}, {"","THAT"," ","DH AE T"},
    {" ","THIS"," ","DH IH S"}, {" ","THEY","","DH EY"},
    {" ","THERE","","DH EH R"}, {"","THER","","DH ER"},
    {"","THEIR","","DH EH R"}, {" ","THAN"," ","DH AE N"},
    {" ","THEM"," ","DH EH M"}, {"","THESE"," ","DH IY Z"},
    {" ","THEN","","DH EH N"}, {"","THROUGH","","TH R UW"},
    {"","THOSE","","DH OW Z"}, {"","THOUGH"," ","DH OW"},
    {" ","THUS","","DH AH S"}, {"","TH","","TH"}, {"#:","TED"," ","T IH D"},
    {"S","TI","#N","CH"}, {"","TI","O","SH"}, {"","TI","A","SH"},
    {"","TIEN","","SH AX N"}, {"","TUR","#","CH ER"}, {"","TU","A","CH UW"},
    {" ","TWO","","T UW"}, {"","TCH","","CH"}, {"","TT","","T"},
    {"","T","","T"},
    /* U */
    {" ","UN","I","Y UW N"}, {" ","UN","","AH N"}, {" ","UPON","","AX P AO N"},
    {"@","UR","#","UH R"}, {"","UR","#","Y UH R"}, {"","UR","","ER"},
    {"","U","^ ","AH"}, {"","U","^^","AH"}, {"","UY","","AY"},
    {" G","U","#",""}, {"G","U","%",""}, {"G","U","#","W"},
    {"#N","U","","Y UW"}, {"@","U","","UW"}, {"","U","","Y UW"},
    /* V W */
    {"","VIEW","","V Y UW"}, {"","V","","V"},
    {" ","WERE","","W ER"}, {"","WA","S","W AA"}, {"","WA","T","W AA"},
    {"","WHERE","","W EH R"}, {"","WHAT","","W AH T"},
    {"","WHOL","","HH OW L"}, {"","WHO","","HH UW"}, {"","WH","","W"},
    {"","WAR","","W AO R"}, {"","WOR","^","W ER"}, {"","WR","","R"},
    {"","W","","W"},
    /* X Y Z */
    {" ","X","","Z"}, {"","X","","K S"},
    {"","YOUNG","","Y AH NG"}, {" ","YOU","","Y UW"}, {" ","YES","","Y EH S"},
    {" ","Y","","Y"}, {"#:^","Y"," ","IY"}, {"#:^","Y","I","IY"},
    {" :","Y"," ","AY"}, {" :","Y","#","AY"}, {" :","Y","^+:#","IH"},
    {" :","Y","^#","AY"}, {"","Y","","IH"},
    {"","ZZ","","Z"}, {"","Z","","Z"},
};
#define NRULES ((int)(sizeof rules / sizeof rules[0]))

/* whole-word exceptions, already stressed where they should be */
static const char *const words[][2] = {
    {"A","AX"}, {"THE","DH AX"}, {"OF","AX V"}, {"TO","T UW"},
    {"ARE","AA R"}, {"WAS","W AH Z"}, {"YOUR","Y AO R"}, {"I","AY1"},
    {"WHAT","W AH1 T"}, {"IS","IH Z"}, {"AS","AE Z"}, {"HIS","HH IH Z"},
    {"HAS","HH AE Z"}, {"HAVE","HH AE V"}, {"DOES","D AH Z"},
    {"BEEN","B IH N"}, {"SAYS","S EH Z"}, {"ANY","EH1 N IY"},
    {"MANY","M EH1 N IY"}, {"FRIEND","F R EH1 N D"}, {"GONE","G AO1 N"},
    {"DONE","D AH1 N"}, {"NONE","N AH1 N"}, {"LOVE","L AH1 V"},
    {"COME","K AH1 M"}, {"GIVE","G IH1 V"}, {"LIVE","L IH1 V"},
    {"WORD","W ER1 D"}, {"WORK","W ER1 K"}, {"WORLD","W ER1 L D"},
    {"WOMAN","W UH1 M AX N"}, {"WOMEN","W IH1 M IH N"},
    {"SURE","SH UH1 R"}, {"SUGAR","SH UH1 G ER"}, {"WATER","W AO1 T ER"},
    {"FATHER","F AA1 DH ER"}, {"BUSY","B IH1 Z IY"},
    {"MINUTE","M IH1 N IH T"}, {"BUY","B AY1"}, {"GUY","G AY1"},
    {"HEART","HH AA1 R T"}, {"EARTH","ER1 TH"}, {"HEARD","HH ER1 D"},
    {"ISLAND","AY1 L AX N D"}, {"IRON","AY1 ER N"}, {"ANSWER","AE1 N S ER"},
    {"LISTEN","L IH1 S AX N"}, {"ENGLISH","IH1 NG G L IH SH"},
    {"LANGUAGE","L AE1 NG G W IH JH"}, {"SCIENCE","S AY1 AX N S"},
    {"IDEA","AY D IY1 AX"}, {"AREA","EH1 R IY AX"}, {"HUMAN","HH Y UW1 M AX N"},
    {"EIGHT","EY1 T"}, {"HALF","HH AE1 F"}, {"FOUR","F AO1 R"},
    {"SEVEN","S EH1 V AX N"}, {"ELEVEN","IH L EH1 V AX N"},
    {"HUNDRED","HH AH1 N D R IH D"}, {"ZERO","Z IY1 R OW"},
    {"MINUS","M AY1 N AX S"}, {"HELLO","HH AX L OW1"},
    {"ABOUT","AX B AW1 T"}, {"INTO","IH1 N T UW"}, {"AGAIN","AX G EH1 N"},
    {"COMPUTER","K AX M P Y UW1 T ER"}, {"ROBOT","R OW1 B AA T"},
    {"NUCLEO","N UW1 K L IY OW"},
    {"ELECTRONICS","IH L EH K T R AA1 N IH K S"},
    {"MICROCONTROLLER","M AY1 K R OW K AX N T R OW L ER"},
    {"OSCILLOSCOPE","AX S IH1 L AX S K OW P"},
    {"VOLTAGE","V OW1 L T IH JH"}, {"CURRENT","K ER1 AX N T"},
    {"CIRCUIT","S ER1 K IH T"}, {"RESISTOR","R IH Z IH1 S T ER"},
    {"CAPACITOR","K AX P AE1 S IH T ER"},
    {"SYNTHESIZER","S IH1 N TH AX S AY Z ER"},
    {"PHONEME","F OW1 N IY M"}, /* Gettysburg Address */
    {"AGO","AX G OW1"}, {"FATHERS","F AA1 DH ER Z"},
    {"CONTINENT","K AA1 N T AX N AX N T"}, {"CONCEIVED","K AX N S IY1 V D"},
    {"DEDICATE","D EH1 D AX K EY T"}, {"DEDICATED","D EH1 D AX K EY T IH D"},
    {"PROPOSITION","P R AA P AX Z IH1 SH AX N"}, {"CREATED","K R IY EY1 T IH D"},
    {"EQUAL","IY1 K W AX L"}, {"ENGAGED","EH N G EY1 JH D"},
    {"CIVIL","S IH1 V AX L"}, {"ENDURE","EH N D UH1 R"},
    {"BATTLEFIELD","B AE1 T AX L F IY L D"}, {"FIELD","F IY1 L D"},
    {"FINAL","F AY1 N AX L"}, {"PLACE","P L EY1 S"}, {"LIVING","L IH1 V IH NG"},
    {"ALTOGETHER","AO L T AX G EH1 DH ER"},
    {"CONSECRATE","K AA1 N S AX K R EY T"},
    {"CONSECRATED","K AA1 N S AX K R EY T IH D"},
    {"ABOVE","AX B AH1 V"}, {"POOR","P UH1 R"}, {"DETRACT","D IH T R AE1 K T"},
    {"REMEMBER","R IH M EH1 M B ER"}, {"FORGET","F ER G EH1 T"},
    {"UNFINISHED","AH N F IH1 N IH SH T"}, {"ADVANCED","AX D V AE1 N S T"},
    {"REMAINING","R IH M EY1 N IH NG"}, {"HONORED","AA1 N ER D"},
    {"INCREASED","IH N K R IY1 S T"}, {"DEVOTION","D IH V OW1 SH AX N"},
    {"RESOLVE","R IH Z AA1 L V"}, {"GOVERNMENT","G AH1 V ER M AX N T"},
    {"IMSAI","IH1 M S AY"}, {"PEOPLE","P IY1 P AX L"}, {"READ","R IY1 D"},
    {"TODAY","T AX D EY1"}, {"MACHINE","M AX SH IY1 N"}, {"SUPPLY","S AX P L AY1"},
    {"FREQUENCY","F R IY1 K W AX N S IY"}, {"GENERATOR","JH EH1 N ER EY T ER"},
    {"AMPLIFIER","AE1 M P L AX F AY ER"},
};

/* little words that should not be stressed */
static const char *const weak[] = {
    "AN","AND","AT","AM","BE","BUT","BY","CAN","FOR","FROM","IN","IT","ITS",
    "OF","ON","OR","SO","THAT","THEN","WITH","WILL","WOULD","COULD","SHOULD",
    "WE","HE","SHE","ME","MY","THEIR","THEM","THAN","THIS","WERE","DO",
};

static const char *const letters[26] = {
    "EY1","B IY1","S IY1","D IY1","IY1","EH1 F","JH IY1","EY1 CH","AY1",
    "JH EY1","K EY1","EH1 L","EH1 M","EH1 N","OW1","P IY1","K Y UW1",
    "AA1 R","EH1 S","T IY1","Y UW1","V IY1","D AH1 B AX L Y UW",
    "EH1 K S","W AY1","Z IY1",
};

static char *out_p, *out_end;

static void emit(const char *s)
{
    int n = strlen(s);
    if (!n || out_p + n + 2 > out_end) return;
    memcpy(out_p, s, n);
    out_p += n;
    *out_p++ = ' ';
    *out_p = 0;
}

static int vowel(char c)  { return c && strchr("AEIOUY", c) != 0; }
static int conso(char c)  { return c >= 'A' && c <= 'Z' && !vowel(c); }

/* does ctx match the text to the right (dir 1) or left (dir -1) of pos? */
static int context(const char *ctx, const char *w, int pos, int dir)
{
    int n = strlen(ctx);
    for (int k = 0; k < n; k++) {
        char c = ctx[dir > 0 ? k : n - 1 - k];
        char t = w[pos];
        switch (c) {
        case ' ': if (isalpha((unsigned char)t) || t == '\'') return 0; break;
        case '#':
            if (!vowel(t)) return 0;
            while (vowel(w[pos])) pos += dir;
            continue;
        case ':': while (conso(w[pos])) pos += dir; continue;
        case '^': if (!conso(t)) return 0; break;
        case '.': if (!t || !strchr("BDVGJLMNRWZ", t)) return 0; break;
        case '+': if (!t || !strchr("EIY", t)) return 0; break;
        case '&': if (!t || !strchr("SCGZXJH", t)) return 0; break;
        case '@': if (!t || !strchr("TSRDLZNJ", t)) return 0; break;
        case '%':
            if (!strncmp(w + pos, "ING", 3)) { pos += 3; continue; }
            if (t != 'E') return 0;
            if (!strncmp(w + pos, "ELY", 3)) pos += 3;
            else if (w[pos+1] == 'R' || w[pos+1] == 'S' || w[pos+1] == 'D') pos += 2;
            else pos += 1;
            continue;
        default: if (t != c) return 0;
        }
        pos += dir;
    }
    return 1;
}

/* mark the first full vowel of a phoneme string with stress */
static void emit_stressed(char *ph)
{
    static const char *const v[] = {"IY","IH","EH","AE","AA","AH","AO","UH",
                                    "UW","ER","EY","AY","OY","AW","OW"};
    int done = 0;
    for (char *t = strtok(ph, " "); t; t = strtok(0, " ")) {
        char tmp[8];
        strncpy(tmp, t, 6); tmp[6] = 0;
        for (int i = 0; i < 15 && !done; i++)
            if (!strcmp(t, v[i])) { strcat(tmp, "1"); done = 1; }
        emit(tmp);
    }
}

static void word(const char *w)      /* upper case letters and ' */
{
    static char buf[48], padded[52], ph[256];
    int len = strlen(w);

    for (unsigned i = 0; i < sizeof words / sizeof words[0]; i++)
        if (!strcmp(w, words[i][0])) { emit(words[i][1]); return; }

    int has_vowel = 0;
    for (const char *p = w; *p; p++) has_vowel |= vowel(*p);
    if (!has_vowel || len == 1) {            /* LCD, STM, a lone letter */
        for (; *w; w++)
            if (isalpha((unsigned char)*w)) emit(letters[*w - 'A']);
        return;
    }

    /* pad with spaces so that contexts can run off either end */
    memset(padded, 0, sizeof padded);
    padded[0] = ' ';
    strcpy(padded + 1, w);
    padded[len + 1] = ' ';

    ph[0] = 0;
    for (int pos = 1; pos <= len; ) {
        int i;
        for (i = 0; i < NRULES; i++) {
            const rule_t *r = &rules[i];
            int n = strlen(r->match);
            if (strncmp(padded + pos, r->match, n)) continue;
            if (!context(r->left, padded, pos - 1, -1)) continue;
            if (!context(r->right, padded, pos + n, 1)) continue;
            if (*r->out && strlen(ph) + strlen(r->out) + 2 < sizeof ph) {
                strcat(ph, r->out);
                strcat(ph, " ");
            }
            pos += n;
            break;
        }
        if (i == NRULES) pos++;              /* apostrophe etc. */
    }

    for (unsigned i = 0; i < sizeof weak / sizeof weak[0]; i++)
        if (!strcmp(w, weak[i])) { emit(strcpy(buf, "")); goto plain; }
    emit_stressed(ph);
    return;
plain:
    for (char *t = strtok(ph, " "); t; t = strtok(0, " ")) emit(t);
}

/* ---------- numbers ---------- */
static const char *const ones[] = {
    "ZERO","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE",
    "TEN","ELEVEN","TWELVE","THIRTEEN","FOURTEEN","FIFTEEN","SIXTEEN",
    "SEVENTEEN","EIGHTEEN","NINETEEN"};
static const char *const tens[] = {
    "","","TWENTY","THIRTY","FORTY","FIFTY","SIXTY","SEVENTY","EIGHTY","NINETY"};

static void number(long n)
{
    if (n >= 1000000) {
        number(n / 1000000); word("MILLION");
        if (n % 1000000) number(n % 1000000);
    } else if (n >= 1000) {
        number(n / 1000); word("THOUSAND");
        if (n % 1000) number(n % 1000);
    } else if (n >= 100) {
        number(n / 100); word("HUNDRED");
        if (n % 100) number(n % 100);
    } else if (n >= 20) {
        word(tens[n / 10]);
        if (n % 10) word(ones[n % 10]);
    } else {
        word(ones[n]);
    }
}

void text_to_phonemes(const char *s, char *out, int max)
{
    out_p = out;
    out_end = out + max;
    *out = 0;

    while (*s) {
        unsigned char c = *s;
        if (isalpha(c)) {
            char w[44];
            int n = 0;
            while (isalpha((unsigned char)*s) || (*s == '\'' && isalpha((unsigned char)s[1]))) {
                if (n < 43) w[n++] = toupper((unsigned char)*s);
                s++;
            }
            w[n] = 0;
            word(w);
        } else if (isdigit(c)) {
            int n = 0;
            while (isdigit((unsigned char)s[n])) n++;
            if (n > 9 || (n > 1 && *s == '0')) {       /* digit by digit */
                while (n--) word(ones[*s++ - '0']);
            } else {
                long v = 0;
                while (n--) v = v * 10 + (*s++ - '0');
                number(v);
            }
            if (*s == '.' && isdigit((unsigned char)s[1])) {
                word("POINT");
                for (s++; isdigit((unsigned char)*s); s++) word(ones[*s - '0']);
            }
        } else {
            if (strchr(".!", c)) emit(".");
            else if (c == '?') emit("?");
            else if (strchr(",;:()", c) || (c == '-' && s[1] == ' ')) emit(",");
            else if (c == '-' && isdigit((unsigned char)s[1])
                     && (out_p == out || s[-1] == ' ')) word("MINUS");
            else if (c == '%') word("PERCENT");
            else if (c == '&') word("AND");
            else if (c == '+') word("PLUS");
            else if (c == '=') word("EQUALS");
            s++;
        }
    }
}
