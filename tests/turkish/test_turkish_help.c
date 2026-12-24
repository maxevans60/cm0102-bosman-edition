/* The description line of the Options box in a Turkish game (option_help.c): the Turkish text of every option
 * must be in the table, fit the two lines of the box in classic mode, and use only letters that the help font
 * (help_font.c) has: printable ASCII and the twelve Turkish bytes of the game. */
#include "help_font.h"
#include "option_help_layout.h"
#include "options.h"
#include "turkish_data.h"

#include <stdio.h>
#include <string.h>

static int help_letter(unsigned char b)
{
    static const unsigned char turkish[] = {0xc7, 0xe7, 0xd6, 0xf6, 0xdc, 0xfc, 0x81, 0x8d, 0x8f, 0x90, 0x9d, 0xa4};
    if (b >= ' ' && b <= '~') return 1;
    return memchr(turkish, b, sizeof turkish) != NULL;
}

int main(void)
{
    int faults = 0, shown = 0;
    static char text[1024];
    for (int id = 0; id < OPT_COUNT; id++) {
        const char *name = options_name((OptionId)id), *english = options_description((OptionId)id);
        if (!tr_screen_text(&turkish_screen_table, english, text, sizeof text, 0)) {
            printf("FAIL  %s: no Turkish text for its description\n", name);
            faults++;
            continue;
        }
        shown++;
        int starts[3], lengths[3];
        for (const char *p = text; *p; p++)
            if (!help_letter((unsigned char)*p)) {
                printf("FAIL  %s: byte 0x%02x is not in the help font\n", name, (unsigned char)*p);
                faults++;
                break;
            }
        if (help_font_wrap(text, OPTION_HELP_WIDTH, OPTION_HELP_LINES, starts, lengths) > OPTION_HELP_LINES) {
            printf("FAIL  %s: the Turkish description does not fit two lines (%d px)\n", name, help_font_width(text, -1));
            faults++;
        }
    }
    printf("%d Turkish descriptions checked, %d faults\n", shown, faults);
    return faults != 0;
}
