/* Unit checks of src/recomp_rt/win/cp1252.h: the club name of the save name suggestion becomes UTF-8, so that
 * the host can create the file, and the character codes of the default fonts. */
#include "cp1252.h"

#include <stdio.h>

static int failed;

static void check(const char *in, int max, size_t size, const char *want)
{
    char out[64];
    memset(out, 'x', sizeof out);
    cp1252_file_name(out, size < sizeof out ? size : sizeof out, in, max);
    if (strcmp(out, want)) {
        printf("FAIL \"%s\": got \"%s\", want \"%s\"\n", in, out, want);
        failed = 1;
    }
}

static void utf8(const char *in, const char *want)
{
    char out[64];
    memset(out, 'x', sizeof out);
    cp1252_from_utf8(out, sizeof out, in);
    if (strcmp(out, want)) {
        printf("FAIL utf8 \"%s\": result \"%s\", want \"%s\"\n", in, out, want);
        failed = 1;
    }
}

int main(void)
{
    utf8("Arsenal", "Arsenal");
    utf8("K\xc3\xb6ln", "K\xf6ln");
    utf8("A\xe2\x82\xac" "B", "A\x80" "B");                      /* the euro sign */
    utf8("A\xe4\xb8\xad" "B", "A?B");                              /* a character outside the code page */
    utf8("Goal \xf0\x9f\x98\x80!", "Goal ?!");                    /* an emoji: four bytes, one '?' */
    utf8("ab\xe2\x82", "ab?");                                     /* a cut sequence at the end stops at the zero */
    utf8("ab\xf0\x9f", "ab?");
    utf8("ab\xc3", "ab?");
    utf8("a\xe2\x82" "b", "a?b");                                  /* a cut sequence before a letter keeps the letter */
    utf8("a\x80" "b", "a?b");                                       /* a stray continuation byte */
    {
        char three[3] = {'x', 'x', 'x'};                            /* the bytes after the zero must not be read */
        char src[4] = {'\xe2', 0, '\xbf', '\xbf'};
        cp1252_from_utf8(three, sizeof three, src);
        if (strcmp(three, "?")) { printf("FAIL utf8 cut before zero: result \"%s\"\n", three); failed = 1; }
    }
    /* The character codes of the default fonts: s, S, z, Z with caron and oe, OE. */
    {
        static const unsigned short codes[][2] = {
            {0x9a, 0x0161}, {0x8a, 0x0160}, {0x9e, 0x017e}, {0x8e, 0x017d}, {0x9c, 0x0153}, {0x8c, 0x0152},
            {0x80, 0x20ac}, {0x92, 0x2019}, {0x81, 0x81}, {0x9d, 0x9d}, {0x7f, 0x7f}, {0xa0, 0xa0}, {0x0161, 0x0161}};
        for (size_t i = 0; i < sizeof codes / sizeof codes[0]; i++)
            if (cp1252_glyph_code(codes[i][0]) != codes[i][1]) {
                printf("FAIL glyph code 0x%x\n", codes[i][0]);
                failed = 1;
            }
    }
    check("Arsenal", 24, 49, "Arsenal");
    check("K\xf6ln", 24, 49, "K\xc3\xb6ln");                      /* o with diaeresis */
    check("M\xe1laga", 24, 49, "M\xc3\xa1laga");                  /* a with acute */
    check("N\xfc" "rnberg", 24, 49, "N\xc3\xbc" "rnberg");
    check("Fenerbah\xe7" "e", 24, 49, "Fenerbah\xc3\xa7" "e");
    check("Be\x9a" "ikta\x9a", 24, 49, "Be\xc5\xa1" "ikta\xc5\xa1");   /* 0x9a is s with caron in code page 1252 */
    check("A\x80" "B", 24, 49, "A\xe2\x82\xac" "B");              /* 0x80 is the euro sign, three bytes */
    check("A\x81" "B", 24, 49, "AB");                              /* 0x81 has no character */
    check("A/B:C*D", 24, 49, "ABCD");                              /* characters a file name cannot hold */
    check("Club  ", 24, 49, "Club");                               /* trailing spaces */
    check("K\xf6ln K\xf6ln", 6, 49, "K\xc3\xb6ln K");              /* the limit counts characters */
    check("\xf6\xf6\xf6\xf6", 24, 6, "\xc3\xb6\xc3\xb6");          /* the buffer limit counts bytes and keeps whole characters */
    if (!failed) printf("ok   cp1252 file names and UTF-8 texts\n");
    return failed;
}
