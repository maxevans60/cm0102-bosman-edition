/* The qualifying of the Gold Cup, the OFC Nations Cup, the Africa Cup of Nations and the Asian Cup, and the draws of the Gold
 * Cup (season_nat_qual.h). Pure: no game
 * memory. Each row names its page (W is en.wikipedia.org, read on 2 December 2026). */
#include "season_nat_qual.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The names of nation.dat in the databases ("/" between the names of different databases). */
#define ALG "Algeria"
#define ANG "Angola"
#define BEN "Benin"
#define BOT "Botswana"
#define BFA "Burkina Faso"
#define BDI "Burundi"
#define CMR "Cameroon"
#define CPV "Cape Verde Islands/Cape Verde"
#define CTA "Central African Republic"
#define CHA "Chad"
#define COM "Comoros"
#define COD "Democratic Republic of Congo/Zaire"
#define DJI "Djibouti"
#define EGY "Egypt"
#define EQG "Equatorial Guinea"
#define ERI "Eritrea"
#define ETH "Ethiopia"
#define GAB "Gabon"
#define GHA "Ghana"
#define GUI "Guinea"
#define GNB "Guinea-Bissau"
#define CIV "Ivory Coast"
#define KEN "Kenya"
#define LES "Lesotho"
#define LBR "Liberia"
#define LBY "Libya"
#define MAD "Madagascar"
#define MWI "Malawi"
#define MLI "Mali"
#define MTN "Mauritania"
#define MRI "Mauritius"
#define MAR "Morocco"
#define MOZ "Mozambique"
#define NAM "Namibia"
#define NIG "Niger"
#define NGA "Nigeria"
#define RWA "Rwanda"
#define SEN "Senegal"
#define SEY "Seychelles"
#define SLE "Sierra Leone"
#define SOM "Somalia"
#define RSA "South Africa"
#define SSD "South Sudan"
#define SUD "Sudan"
#define SWZ "Swaziland/eSwatini"
#define STP "São Tomé & Principe"
#define TAN "Tanzania"
#define CGO "The Congo/Congo"
#define GAM "The Gambia/Gambia"
#define TOG "Togo"
#define TUN "Tunisia"
#define UGA "Uganda"
#define ZAM "Zambia"
#define ZIM "Zimbabwe"
#define AFG "Afghanistan"
#define BHR "Bahrain"
#define BAN "Bangladesh"
#define BHU "Bhutan"
#define BRU "Brunei Darussalam/Brunei"
#define CAM "Cambodia"
#define CHN "China/China PR"
#define TPE "Chinese Taipei/Taiwan"
#define GUM "Guam"
#define HKG "Hong Kong"
#define IND "India"
#define IDN "Indonesia"
#define IRN "Iran"
#define IRQ "Iraq"
#define JPN "Japan"
#define JOR "Jordan"
#define KUW "Kuwait"
#define KGZ "Kyrgyzstan"
#define LAO "Laos"
#define LIB "Lebanon"
#define MAC "Macau"
#define MAS "Malaysia"
#define MDV "Maldives"
#define MNG "Mongolia"
#define MYA "Myanmar"
#define NEP "Nepal"
#define PRK "North Korea"
#define OMA "Oman"
#define PAK "Pakistan"
#define PLE "Palestine"
#define QAT "Qatar"
#define KSA "Saudi Arabia"
#define SIN "Singapore"
#define KOR "South Korea"
#define SRI "Sri Lanka"
#define SYR "Syria"
#define TJK "Tajikistan"
#define THA "Thailand"
#define PHI "The Philippines/Philippines"
#define TLS "Timor/East Timor/Timor-Leste"
#define TKM "Turkmenistan"
#define UAE "United Arab Emirates"
#define UZB "Uzbekistan"
#define VIE "Vietnam"
#define YEM "Yemen"
#define AUS "Australia"

/* Gold Cup, the order of the teams. 2021 and 2023: the thirds of League A, the seconds of League B and the winners of
 * League C of the Nations League. 2025 on: the play-in in pairs, the League C nation first, at home in the first leg
 * (the best second against the best fifth of League A, the third winner against the other fifth, the second winner
 * against the best sixth, the best winner against the other sixth), then the quarter-final losers, the thirds and
 * fourths of League A and the two best seconds of League B.
 * The play-off of 2002 (Cuba v Panama, July and August 2001) was over before a game makes the object. The Gold Cups of
 * 2005 to 2013 and of 2019 had no qualifying of their own (regional cups; the Nations League qualifying). */
const NatQualEdition season_nat_qual_editions[] = {
    /* W 2003 CONCACAF Gold Cup qualification, "Qualifying round" */
    {NATQ_GOLD, 2003, 2003, "Martinique;Trinidad & Tobago;Honduras", "", "Martinique", 2},
    /* W 2015 CONCACAF Gold Cup qualification (CFU-UNCAF play-off) */
    {NATQ_GOLD, 2015, 2015, "French Guiana;Honduras", "", "", 1},
    /* W 2017 CONCACAF Gold Cup qualification (CFU-UNCAF play-off) */
    {NATQ_GOLD, 2017, 2017, "Haiti;Nicaragua", "", "", 1},
    /* W 2021 CONCACAF Gold Cup qualification */
    {NATQ_GOLD, 2021, 2021, "Cuba;Bermuda;Trinidad & Tobago;Haiti;French Guiana;Montserrat;Guyana;"
     "St Vincent & The Grenadines;Barbados;Bahamas;Guatemala;Guadeloupe", "", "United States", 1},
    /* W 2023 CONCACAF Gold Cup qualification */
    {NATQ_GOLD, 2023, 2023, "Surinam/Suriname;Martinique;Curaçao/Netherlands Antilles;Grenada;Guadeloupe;Guyana;"
     "Antigua & Barbuda;French Guiana;Sint Maarten;St Kitts & Nevis;Saint Lucia;Puerto Rico", "", "United States", 1},
    /* W 2024-25 CONCACAF Nations League Play-in; W 2025 CONCACAF Gold Cup qualification */
    {NATQ_GOLD, 2024, 2025, "Cayman Islands;Guadeloupe;St Kitts & Nevis;Cuba;Belize;French Guiana;Barbados;Guyana;"
     "Costa Rica;Jamaica;Surinam/Suriname;Honduras;Guatemala;Nicaragua;Martinique;Trinidad & Tobago;"
     "St Vincent & The Grenadines;Bermuda", "", "", 1},
    /* W 2026-27 CONCACAF Nations League Play-in; W 2027 CONCACAF Gold Cup qualification */
    {NATQ_GOLD, 2026, 2027, "Aruba;Martinique;Antigua & Barbuda;Trinidad & Tobago;Saint-Martin;El Salvador;Montserrat;"
     "Nicaragua;Curaçao/Netherlands Antilles;Guatemala;Haiti;Jamaica;Dominican Republic;Surinam/Suriname;Costa Rica;"
     "Honduras;Puerto Rico;French Guiana", "", "", 1},
    /* W 2002 OFC Nations Cup qualification (the Cook Islands withdrew before the first match) */
    {NATQ_OFC, 2002, 2002, "Samoa;Tonga;Papua New Guinea;American Samoa;New Caledonia", "Cook Islands", "Samoa", 2},
    /* W 2006 FIFA World Cup qualification - OFC first round: group 1 in Honiara and group 2 in Apia. The host table of the
     * game has one host a year for both groups: the Solomon Islands. */
    {NATQ_OFC, 2004, 2004, "Solomon Islands;Tahiti;New Caledonia;Tonga;Cook Islands;Vanuatu;Fiji;Papua New Guinea;Samoa;"
     "American Samoa", "", "Solomon Islands", 2},
    /* W 2014 FIFA World Cup qualification - OFC first round */
    {NATQ_OFC, 2011, 2012, "Samoa;Tonga;American Samoa;Cook Islands", "", "Samoa", 1},
    /* W 2018 FIFA World Cup qualification - OFC first round */
    {NATQ_OFC, 2015, 2016, "Samoa;American Samoa;Cook Islands;Tonga", "", "Tonga", 1},
    /* W 2024 OFC Men's Nations Cup qualification (American Samoa did not enter) */
    {NATQ_OFC, 2024, 2024, "Tonga;Samoa;Cook Islands", "American Samoa", "Tonga", 1},

    /* ---- The Africa Cup of Nations (slice 29c, C36): W "<year> Africa Cup of Nations qualification" ---- */
    /* 2004: Djibouti, Guinea-Bissau, and São Tomé and Príncipe withdrew before the first match. */
    {NATQ_ACN, 2002, 2004, "", "", "", 1,
     NGA ";" ANG ";" MWI "|" GUI ";" NIG ";" ETH ";" LBR "|" BEN ";" ZAM ";" SUD ";" TAN "|" BFA ";" CGO ";" MOZ ";" CTA "|"
     KEN ";" TOG ";" CPV ";" MTN "|" MLI ";" ZIM ";" SEY ";" ERI "|" MAR ";" SLE ";" GAB ";" EQG "|" SEN ";" GAM ";" LES "|"
     COD ";" LBY ";" SWZ ";" BOT "|" EGY ";" MAD ";" MRI "|" RSA ";" CIV ";" BDI "|" ALG ";" CHA ";" NAM "|" RWA ";" UGA ";" GHA,
     TUN ";" CMR, ZIM, 1, 4, 0},
    /* 2008: Djibouti withdrew before the first match (group 1 of three). */
    {NATQ_ACN, 2006, 2008, "", "", "", 1,
     CIV ";" GAB ";" MAD "|" EGY ";" MTN ";" BDI ";" BOT "|" NGA ";" UGA ";" NIG ";" LES "|" SUD ";" TUN ";" SEY ";" MRI "|"
     CMR ";" EQG ";" RWA ";" LBR "|" ANG ";" ERI ";" KEN ";" SWZ "|" SEN ";" MOZ ";" TAN ";" BFA "|" GUI ";" ALG ";" GAM ";" CPV "|"
     MLI ";" BEN ";" TOG ";" SLE "|" NAM ";" COD ";" LBY ";" ETH "|" ZAM ";" RSA ";" CGO ";" CHA "|" MAR ";" ZIM ";" MWI,
     GHA, TUN ";" BEN ";" RSA, 3, 4, 0},
    /* 2012: A to J, and group K of five (its runner-up qualified too); Mauritania withdrew from F before the first match.
     * Its runner-up stays in the ranking of the runners-up, so the ranking is by matches played. */
    {NATQ_ACN, 2010, 2012, "", "", "", 1,
     MLI ";" CPV ";" ZIM ";" LBR "|" GUI ";" NGA ";" ETH ";" MAD "|"
     ZAM ";" LBY ";" MOZ ";" COM "|" MAR ";" CTA ";" ALG ";" TAN "|" SEN ";" CMR ";" COD ";" MRI "|" BFA ";" GAM ";" NAM "|"
     NIG ";" RSA ";" SLE ";" EGY "|" CIV ";" RWA ";" BDI ";" BEN "|" GHA ";" SUD ";" CGO ";" SWZ "|" ANG ";" UGA ";" KEN ";" GNB "|"
     BOT ";" TUN ";" MWI ";" TOG ";" CHA,
     GAB ";" EQG, LBY ";" SUD, 2, 0, 11},
    /* 2013: three knockout rounds. Swaziland withdrew. The second round: pot 1, then pot 2 (the 16 of the finals of 2012 and
     * the winners of the first round). */
    {NATQ_ACN, 2012, 2013, SEY ";-;" STP ";" LES ";"
     ETH ";" BEN ";" RWA ";" NGA ";" CGO ";" UGA ";" BDI ";" ZIM ";" GAM ";" ALG ";" KEN ";" TOG ";"
     SLE ";" GNB ";" CMR ";" CHA ";" MWI ";" COD ";" TAN ";" MOZ ";" EGY ";" CTA ";" MAD ";" CPV ";" LBR ";" NAM ";"
     ZAM ";" GHA ";" CIV ";" MLI ";" TUN ";" ANG ";" GAB ";" SUD ";" EQG ";" GUI ";" BFA ";" MAR ";" SEN ";" LBY ";" NIG ";" BOT,
     "", "", 0, NULL, RSA,
     MLI ";" ANG ";" GHA ";" NGA ";" ZAM ";" CPV ";" MAR ";" TUN ";" NIG ";" ETH ";" ALG ";" CIV ";" COD ";" TOG ";" BFA, 0, 0, 0},
    /* 2015: Eritrea withdrew, Gambia was suspended. The host Equatorial Guinea (in the place of Morocco) lost in the first
     * round. */
    {NATQ_ACN, 2014, 2015, MTN ";" MRI ";-;" SSD ";"
     LBR ";" LES ";" KEN ";" COM ";" MAD ";" UGA ";" EQG ";" NAM ";" CGO ";" LBY ";" RWA ";" BDI ";" BOT ";" CTA ";" GNB ";"
     SWZ ";" SLE ";-;" SEY ";" STP ";" BEN ";" MWI ";" CHA ";" TAN ";" ZIM ";" MOZ, "", "", 2,
     RSA ";" CGO "*3;" NGA ";" SUD "|" ALG ";" MLI ";" MWI "*6;" ETH "|" GAB ";" BFA ";" ANG ";" LES "*1|"
     CMR ";" CIV ";" COD ";" SLE "*5|" GHA ";" GUI ";" UGA "*2;" TOG "|" CPV ";" ZAM ";" MOZ "*7;" NIG "|"
     TUN ";" SEN ";" EGY ";" BOT "*4", EQG, COD, 1, 0, 0},
    /* 2017: the host Gabon played friendlies in group I, which counts as a group of three. */
    {NATQ_ACN, 2015, 2017, "", "", "", 1,
     TUN ";" TOG ";" LBR ";" DJI "|" COD ";" CTA ";" ANG ";" MAD "|" MLI ";" BEN ";" EQG ";" SSD "|" BFA ";" UGA ";" BOT ";" COM "|"
     GNB ";" CGO ";" ZAM ";" KEN "|" MAR ";" CPV ";" LBY ";" STP "|" EGY ";" NGA ";" TAN ";" CHA "|" GHA ";" MOZ ";" RWA ";" MRI "|"
     CIV ";" SLE ";" SUD "|" ALG ";" ETH ";" SEY ";" LES "|" SEN ";" BDI ";" NAM ";" NIG "|" ZIM ";" SWZ ";" GUI ";" MWI "|"
     CMR ";" MTN ";" RSA ";" GAM, GAB, TOG ";" UGA, 2, 4, 0},
    /* 2019: 24 teams. The host Egypt was named when it had a place already. */
    {NATQ_ACN, 2017, 2019, STP ";" MAD ";" COM ";" MRI ";" DJI ";" SSD, "", "", 2,
     SEN ";" MAD "*1;" EQG ";" SUD "|" MAR ";" CMR ";" MWI ";" COM "*2|" MLI ";" BDI ";" GAB ";" SSD "*3|" ALG ";" BEN ";" GAM ";" TOG "|"
     NGA ";" RSA ";" LBY ";" SEY "|" GHA ";" KEN ";" ETH ";" SLE "|" ZIM ";" COD ";" LBR ";" CGO "|" GUI ";" CIV ";" CTA ";" RWA "|"
     ANG ";" MTN ";" BFA ";" BOT "|" TUN ";" EGY ";" NIG ";" SWZ "|" GNB ";" NAM ";" MOZ ";" ZAM "|" UGA ";" TAN ";" LES ";" CPV,
     EGY, "", 0, 0, 0, 1},
    /* 2021, as it was planned for January 2021 (Q277). */
    {NATQ_ACN, 2019, 2021, LBR ";" CHA ";" SSD ";" SEY ";" MRI ";" STP ";" DJI ";" GAM, "", "", 2,
     MLI ";" GUI ";" NAM ";" CHA "*1|" BFA ";" MWI ";" UGA ";" SSD "*2|" GHA ";" SUD ";" RSA ";" STP "*3|" GAM "*4;" GAB ";" COD ";" ANG "|"
     MAR ";" MTN ";" BDI ";" CTA "|" CMR ";" CPV ";" RWA ";" MOZ "|" EGY ";" COM ";" KEN ";" TOG "|" ALG ";" ZIM ";" ZAM ";" BOT "|"
     SEN ";" GNB ";" CGO ";" SWZ "|" TUN ";" EQG ";" TAN ";" LBY "|" CIV ";" ETH ";" MAD ";" NIG "|" NGA ";" SLE ";" BEN ";" LES,
     CMR, "", 0, 0, 0, 1},
    /* 2023, as it was planned for June 2023. Eritrea withdrew; Kenya (C) and Zimbabwe (K) were disqualified before the
     * first match. */
    {NATQ_ACN, 2022, 2023, "-;" BOT ";" STP ";" MRI ";" DJI ";" SSD ";" SEY ";" LES ";" SOM ";" SWZ ";" CHA ";" GAM, "", "", 2,
     NGA ";" GNB ";" SLE ";" STP "*2|" BFA ";" CPV ";" TOG ";" SWZ "*5|" CMR ";" NAM ";" BDI "|" EGY ";" GUI ";" MWI ";" ETH "|"
     GHA ";" ANG ";" CTA ";" MAD "|" ALG ";" TAN ";" UGA ";" NIG "|" MLI ";" GAM "*6;" CGO ";" SSD "*3|" ZAM ";" CIV ";" COM ";" LES "*4|"
     COD ";" MTN ";" GAB ";" SUD "|" TUN ";" EQG ";" BOT "*1;" LBY "|" MAR ";" RSA ";" LBR "|" SEN ";" MOZ ";" BEN ";" RWA,
     CIV, "", 0, 0, 0, 1},
    /* 2025 (December 2025 to January 2026, the year 2026 of the class) */
    {NATQ_ACN, 2024, 2026, SOM ";" SWZ ";" STP ";" SSD ";" CHA ";" MRI ";" DJI ";" LBR, "", "", 2,
     COM ";" TUN ";" GAM ";" MAD "|" MAR ";" GAB ";" LES ";" CTA "|" EGY ";" BOT ";" MTN ";" CPV "|" NGA ";" BEN ";" RWA ";" LBY "|"
     ALG ";" EQG ";" TOG ";" LBR "*4|" ANG ";" SUD ";" NIG ";" GHA "|" ZAM ";" CIV ";" SLE ";" CHA "*3|" COD ";" TAN ";" GUI ";" ETH "|"
     MLI ";" MOZ ";" GNB ";" SWZ "*1|" CMR ";" ZIM ";" KEN ";" NAM "|" RSA ";" UGA ";" CGO ";" SSD "*2|" SEN ";" BFA ";" BDI ";" MWI,
     MAR, "", 0, 0, 0, 1},
    /* 2027: the three hosts play in the groups. The order of the groups: 17 November 2026 (not over). */
    {NATQ_ACN, 2026, 2027, DJI ";" SSD ";" CHA ";" BDI ";" SOM ";" MRI ";" SEY ";" LES ";" ERI ";" SWZ ";" STP ";" ETH, "", "", 2,
     MAR ";" GAB ";" LES "*4;" NIG "|" ANG ";" EGY ";" MWI ";" SSD "*1|" CIV ";" GAM ";" GHA ";" SOM "*3|" RSA ";" GUI ";" KEN ";" ERI "*5|"
     COD ";" ZIM ";" EQG ";" SLE "|" BEN ";" BFA ";" MTN ";" CTA "|" CMR ";" COM ";" NAM ";" CGO "|" UGA ";" LBY ";" BOT ";" TUN "|"
     ALG ";" TOG ";" ZAM ";" BDI "*2|" SEN ";" MOZ ";" SUD ";" ETH "*6|" MLI ";" RWA ";" LBR ";" CPV "|" GNB ";" NGA ";" MAD ";" TAN,
     KEN ";" TAN ";" UGA, "", 0, 0, 0, 1},

    /* ---- The Asian Cup (slice 29c, C36): W "<year> AFC Asian Cup qualification" ---- */
    /* 2004: the first round of six groups of three and a pair; China the host, Japan the holder. */
    {NATQ_ASIAN, 2003, 2004, MYA ";" MDV ";" BRU ";" SRI ";" TPE ";" TLS ";" NEP ";" KGZ ";" AFG ";" HKG ";" LAO ";" BAN ";"
     SIN ";" PAK ";" MAC ";" BHU ";" MNG ";" GUM ";" PRK ";" IND, "", "", 2,
     UZB ";" THA ";" TJK ";" HKG "*4|" KUW ";" QAT ";" SIN "*5;" PLE "|" KSA ";" IDN ";" YEM ";" BHU "*6|" IRN ";" JOR ";" LIB ";" PRK "*7|"
     OMA ";" KOR ";" VIE ";" NEP "*3|" IRQ ";" BHR ";" MAS ";" MYA "*1|" TKM ";" UAE ";" SYR ";" SRI "*2", CHN ";" JPN, "", 0, 0, 0},
    /* 2007: Bangladesh won the play-off; Pakistan took the place of Sri Lanka, which withdrew. Four hosts. */
    {NATQ_ASIAN, 2005, 2007, BAN ";" PAK, "", "", 2,
     JPN ";" KSA ";" YEM ";" IND "|" IRN ";" KOR ";" SYR ";" TPE "|" UAE ";" OMA ";" JOR ";" PAK "*2|" AUS ";" BHR ";" KUW ";" LIB "|"
     IRQ ";" CHN ";" SIN ";" PLE "|" QAT ";" UZB ";" HKG ";" BAN "*1", IDN ";" MAS ";" THA ";" VIE, "", 0, 0, 0},
    /* 2011: India withdrew from group C. Direct: the host, the first three of 2007 and the winners of the Challenge Cups
     * of 2008 and 2010, which the game does not play. */
    {NATQ_ASIAN, 2008, 2011, LIB ";" MDV, "", "", 2,
     JPN ";" BHR ";" YEM ";" HKG "|" AUS ";" KUW ";" OMA ";" IDN "|" UAE ";" UZB ";" MAS "|" SYR ";" CHN ";" VIE ";" LIB "*1|"
     IRN ";" JOR ";" THA ";" SIN, QAT ";" IRQ ";" KSA ";" KOR ";" IND ";" PRK, "", 0, 0, 0},
    /* 2015: direct: the host, the first three of 2011 and the winners of the Challenge Cups of 2012 and 2014. */
    {NATQ_ASIAN, 2013, 2015, "", "", "", 2,
     OMA ";" JOR ";" SYR ";" SIN "|" IRN ";" KUW ";" LIB ";" THA "|" KSA ";" IRQ ";" CHN ";" IDN "|" BHR ";" QAT ";" MAS ";" YEM "|"
     UAE ";" UZB ";" HKG ";" VIE, AUS ";" JPN ";" KOR ";" PRK ";" PLE, CHN, 1, 0, 0},
    /* 2019, 2023 and 2027: the two joint rounds with the World Cup are not played here: direct are the real teams of their
     * second round, and the real entrants play the play-off rounds and the third round (item X98). */
    {NATQ_ASIAN, 2016, 2019, TPE ";" CAM ";" MDV ";" YEM ";" TJK ";" BAN ";" MAS ";" TLS ";" LAO ";" IND ";" BHU, "", "", 2,
     IND "*5;" KGZ ";" MYA ";" MAC "|" LIB ";" PRK ";" HKG ";" MAS "*4|" JOR ";" VIE ";" AFG ";" CAM "*1|" OMA ";" PLE ";" MDV "*6;" BHU "*7|"
     BHR ";" TKM ";" TPE "*8;" SIN "|" PHI ";" YEM "*2;" TJK "*3;" NEP,
     UAE ";" KSA ";" AUS ";" QAT ";" IRN ";" JPN ";" THA ";" KOR ";" UZB ";" IRQ ";" SYR ";" CHN, "", 0, 0, 0},
    {NATQ_ASIAN, 2021, 2023, GUM ";" CAM ";" IDN ";" TPE, "", "", 1,
     JOR ";" IDN "*2;" KUW ";" NEP "|" PLE ";" PHI ";" MNG ";" YEM "|" UZB ";" THA ";" MDV ";" SRI "|" IND ";" HKG ";" AFG ";" CAM "*1|"
     BHR ";" MAS ";" TKM ";" BAN "|" TJK ";" KGZ ";" SIN ";" MYA,
     CHN ";" JPN ";" SYR ";" QAT ";" KOR ";" AUS ";" IRN ";" KSA ";" UAE ";" IRQ ";" OMA ";" VIE ";" LIB,
     IDN ";" THA ";" HKG ";" MAS ";" KGZ, 5, 0, 0},
    {NATQ_ASIAN, 2024, 2027, SRI ";" CAM ";" TLS ";" MNG ";" BRU ";" MAC, "", "", 1,
     TJK ";" PHI ";" MDV ";" TLS "*2|" YEM ";" LIB ";" BHU ";" BRU "*3|" SIN ";" HKG ";" BAN ";" IND "|" THA ";" TKM ";" SRI "*1;" TPE "|"
     SYR ";" MYA ";" AFG ";" PAK "|" VIE ";" MAS ";" LAO ";" NEP,
     KSA ";" AUS ";" IRQ ";" IRN ";" UZB ";" QAT ";" UAE ";" JPN ";" KOR ";" OMA ";" PLE ";" BHR ";" JOR ";" CHN ";" IDN ";" PRK ";"
     KUW ";" KGZ, "", 0, 0, 0},
};
const int season_nat_qual_edition_count = (int)(sizeof season_nat_qual_editions / sizeof season_nat_qual_editions[0]);

/* The last round of the CAF section, W 2006 and 2010 FIFA World Cup qualification (CAF): "the top three nations of each group";
 * the host's place went to the fourth of its group. The teams: W 2006 and 2010 Africa Cup of Nations. */
static const NatQualJoint joint[] = {
    {NATQ_C_ACN, 2006, 5, 3, EGY, CIV ";" MAR ";" LBY ";" CMR ";" COD ";" ANG ";" TOG ";" GUI ";" TUN ";" ZAM ";" RSA ";" NGA ";" SEN ";"
     GHA ";" ZIM},
    {NATQ_C_ACN, 2010, 5, 3, ANG, ALG ";" MLI ";" MWI ";" CIV ";" GHA ";" BFA ";" TOG ";" EGY ";" NGA ";" BEN ";" MOZ ";" ZAM ";" CMR ";"
     GAB ";" TUN},
};

const NatQualJoint *season_nat_qual_joint(int comp, int finals)
{
    for (size_t i = 0; i < sizeof joint / sizeof joint[0]; i++)
        if (joint[i].comp == comp && joint[i].finals == finals) return &joint[i];
    return NULL;
}

const char *season_nat_qual_file(int comp)
{
    static const char *const file[NATQ_COMPS] = {NATQ_OFC, NATQ_GOLD, NATQ_ACN, NATQ_ASIAN};
    return comp >= 0 && comp < NATQ_COMPS ? file[comp] : "";
}

/* Token i of the groups from first on (count of them, 0: all) into out with its star off; *star its star (0 none), *group
 * its group from 0. */
static int token(const NatQualEdition *e, int first, int count, int i, char *out, int room, int *star, int *group)
{
    const char *p = e->groups ? e->groups : "";
    int g = 0;
    for (; *p; p += strcspn(p, ";|"), g += *p == '|', p += *p != 0) {
        if (g < first) continue;
        if (count && g >= first + count) return 0;
        if (i--) continue;
        int n = (int)strcspn(p, ";|*");
        snprintf(out, (size_t)room, "%.*s", n, p);
        *star = p[n] == '*' ? atoi(p + n + 1) : 0;
        *group = g;
        return 1;
    }
    return 0;
}

int season_nat_qual_entrant(const NatQualEdition *e, int i, char *out, int room)
{
    char name[64];
    int n = 0, star, g;
    while (season_nat_qual_name(e->teams, n, name, sizeof name)) {
        if (n++ != i) continue;
        snprintf(out, (size_t)room, "%s", name);
        return 1;
    }
    for (int k = 0; token(e, 0, 0, k, name, sizeof name, &star, &g); k++) {
        if (star || n++ != i) continue;
        snprintf(out, (size_t)room, "%s", name);
        return 1;
    }
    return 0;
}

int season_nat_qual_group(const NatQualEdition *e, int first, int count, int i)
{
    char name[64];
    int star, g, stars = 0, plain = 0;
    for (int k = 0; token(e, first, count, k, name, sizeof name, &star, &g); k++) stars += star != 0;
    for (int k = 0; token(e, first, count, k, name, sizeof name, &star, &g); k++)
        if (star ? star - 1 == i : stars + plain++ == i) return g - first;
    return -1;
}

int season_nat_qual_places(const NatQualEdition *e, int g) { return e->through + (e->two && e->two == g + 1); }

int season_nat_qual_listed(const char *list, const char *name)
{
    char one[64];
    for (int i = 0; season_nat_qual_name(list, i, one, sizeof one); i++)
        if (!strcmp(one, name)) return 1;
    return 0;
}

int season_nat_qual_real(const NatQualEdition *e, int i, char *out, int room)
{
    char name[64];
    int n = 0, star, g, last = -1, taken = 0;
    for (; season_nat_qual_name(e->direct, n, name, sizeof name); n++)
        if (n == i) {
            snprintf(out, (size_t)room, "%s", name);
            return 1;
        }
    for (int k = 0; token(e, 0, 0, k, name, sizeof name, &star, &g); k++) {
        if (g != last) {
            char other[64];
            int st, og;
            last = g, taken = 0;
            for (int q = 0; e->host_in && token(e, g, 1, q, other, sizeof other, &st, &og); q++)
                taken += season_nat_qual_listed(e->direct, other);
        }
        if (taken >= season_nat_qual_places(e, g) || season_nat_qual_listed(e->direct, name)) continue;
        taken++;
        if (n++ != i) continue;
        snprintf(out, (size_t)room, "%s", name);
        return 1;
    }
    for (int k = 0; season_nat_qual_name(e->more, k, name, sizeof name); k++, n++)
        if (n == i) {
            snprintf(out, (size_t)room, "%s", name);
            return 1;
        }
    return 0;
}

const NatQualEdition *season_nat_qual_edition(int gold, int finals)
{
    const char *file = season_nat_qual_file(gold);
    const NatQualEdition *last = NULL;
    for (int i = 0; i < season_nat_qual_edition_count; i++) {
        const NatQualEdition *e = &season_nat_qual_editions[i];
        if (strcmp(e->file, file)) continue;
        if (e->finals == finals) return e;
        last = e;
    }
    return last && finals > last->finals ? last : NULL;
}

int season_nat_qual_start(int gold, int finals)
{
    const NatQualEdition *e = season_nat_qual_edition(gold, finals);
    return e ? finals - (e->finals - e->start) : 0;
}

int season_nat_qual_next(int gold, int start, int (*held)(int))
{
    for (int y = start; y <= start + 13; y++) {
        int s = season_nat_qual_start(gold, y);
        if (s > start && held(y)) return y;
    }
    return 0;
}

int season_nat_qual_name(const char *list, int i, char *out, int room)
{
    const char *p = list ? list : "";
    for (; *p && i > 0; i--) {
        p += strcspn(p, ";");
        if (*p == ';') p++;
    }
    if (!*p) return 0;
    snprintf(out, (size_t)room, "%.*s", (int)strcspn(p, ";"), p);
    return 1;
}

/* The quarter-finals of the Gold Cups of three groups, from the year on (W 2005 to 2017 CONCACAF Gold Cup, the group and
 * knockout pages of 2011 to 2017: the matches with the group tables; W 2017 CONCACAF Gold Cup knockout stage has the
 * table of the combinations). Pairs 1 and 2 give a semi-final, pairs 3 and 4 the other. The thirds: x meets 1B (C or A),
 * z meets 1A (C or B) and y meets 1C (the other third). The pages of 2005 to 2015 show one combination each, and the
 * others follow: no third meets the winner of its own group, which leaves one choice when C is in. For A and B, 1B takes
 * A in the table of 2017 and 1A took B in 2011. */
static const struct { int from; const char *pair[8]; } brackets12[] = {
    {2005, {"1A", "2B", "1B", "3x", "2C", "2A", "1C", "3y"}},
    {2011, {"1B", "2C", "1C", "3y", "2A", "2B", "1A", "3z"}},
    {2013, {"2A", "2B", "1A", "3z", "1B", "2C", "1C", "3y"}},
    {2015, {"1A", "3z", "2A", "1B", "1C", "3y", "2C", "2B"}},
    {2017, {"1A", "2B", "1B", "3x", "1C", "3y", "2C", "2A"}},
};

int season_gold_prelim_fill(const uint32_t *cand, int nc, const uint32_t *taken, int nt, uint32_t *out, int places)
{
    int n = 0;
    for (int i = 0; i < places; i++) out[i] = 0;
    for (int i = 0; i < nc && n < places; i++) {
        int seen = !cand[i];
        for (int j = 0; j < nt && !seen; j++) seen = taken[j] == cand[i];
        for (int j = 0; j < n && !seen; j++) seen = out[j] == cand[i];
        if (!seen) out[n++] = cand[i];
    }
    return n;
}

int season_gold_bracket12(int year, const char thirds[2], char out[8][3])
{
    const char *const *pair = NULL;
    for (size_t i = 0; i < sizeof brackets12 / sizeof brackets12[0]; i++)
        if (brackets12[i].from <= year) pair = brackets12[i].pair;
    char a = thirds[0] < thirds[1] ? thirds[0] : thirds[1], b = thirds[0] < thirds[1] ? thirds[1] : thirds[0];
    if (!pair || a < 'A' || b > 'C' || a == b) return 0;
    char first = b == 'C' ? 'C' : 0;                        /* the third that meets 1A or 1B */
    for (int k = 0; k < 8 && !first; k++)
        if (pair[k][1] == 'x' || pair[k][1] == 'z') first = pair[k][1] == 'x' ? 'A' : 'B';
    for (int k = 0; k < 8; k++) {
        char group = pair[k][1];
        if (group == 'x' || group == 'z') group = first;
        else if (group == 'y') group = first == a ? b : a;
        out[k][0] = pair[k][0], out[k][1] = group, out[k][2] = 0;
    }
    return 1;
}

int season_gold_pots(int n, int g, ChainRandom rnd, void *ctx, int *at)
{
    if (g < 2 || g > 8) return 0;
    for (int p = 0; p * g < n; p++) {
        int order[8];
        for (int i = 0; i < g; i++) order[i] = i;
        for (int i = g - 1; p && i > 0; i--) {
            int j = rnd(i + 1, ctx);
            if (j < 0) return 0;
            int t = order[i];
            order[i] = order[j], order[j] = t;
        }
        for (int i = 0; i < g && p * g + i < n; i++) at[p * g + i] = order[i];
    }
    return 1;
}
