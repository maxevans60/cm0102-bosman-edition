/* Routine news of a human manager's internationals (issue 306; option hide_international_news, off).
 *
 * News::send_to_club_manager 0x7861e0 (news, club) delivers three items about the club's players on international
 * duty, by the type at item +0: 0x1d, the players a national squad picked (national_teams_post_call_up_news
 * 0x76e0b0); 0x21, one player called up (0x76fd10); and 0x24, how the players did in a match
 * (send_club_international_report_news 0x7706c0). With the option on the first two are not delivered. A report is
 * delivered only when a player of the club in that squad got his first cap, scored or was the man of the match.
 * The items are still made as in the original, so the random numbers are the same; only the delivery stops. */
#include "win.h"
#include "options.h"
#include "intl_news.h"
#include "../rt.h"

#define TODAY 0xae2c90u
#define STAFF_CAPS 0x22u
#define STAFF_CLUB 0x39u
#define NEWS_CALL_UPS 0x1du
#define NEWS_CALLED_UP 0x21u
#define NEWS_REPORT 0x24u
#define SCORERS 128
#define SQUAD 64

static struct { uint32_t staff, date; } scorers[SCORERS];
static int scorer_next;
static uint32_t notable[SQUAD];         /* the clubs whose report of the match in hand is delivered */
static int notable_count;

void intl_news_goal(uint32_t staff)
{
    scorers[scorer_next].staff = staff;
    scorers[scorer_next].date = rd32(g_mem, TODAY);
    scorer_next = (scorer_next + 1) % SCORERS;
}

static int scored(uint32_t staff)
{
    for (int i = 0; i < SCORERS; i++)
        if (scorers[i].staff == staff && scorers[i].date == rd32(g_mem, TODAY)) return 1;
    return 0;
}

int intl_news_hidden(uint32_t item, uint32_t club)
{
    if (!item || !options_bool(OPT_HIDE_INTERNATIONAL_NEWS)) return 0;
    uint32_t type = rd32(g_mem, item);
    if (type == NEWS_CALL_UPS || type == NEWS_CALLED_UP) return 1;
    if (type != NEWS_REPORT) return 0;
    for (int i = 0; i < notable_count; i++)
        if (notable[i] == club) return 0;
    return 1;
}

/* send_club_international_report_news, thiscall (national team, fixture, result, star player, squad, count), ret 0x18.
 * The original clears the squad entries as it goes, so the clubs are noted before it. */
void o_007706c0(void);
RT_WRAP(007706c0, intl_news_report)
{
    uint32_t star = rt_arg(3), squad = rt_arg(4);
    int count = (int8_t)rt_arg(5);
    notable_count = 0;
    for (int i = 0; i < count && i < SQUAD; i++) {
        uint32_t staff = rd32(g_mem, squad + 4u * (uint32_t)i);
        if (staff && (staff == star || rd8(g_mem, staff + STAFF_CAPS) == 1u || scored(staff)))
            notable[notable_count++] = rd32(g_mem, staff + STAFF_CLUB);
    }
    o_007706c0();
}
