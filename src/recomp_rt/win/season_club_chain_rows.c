/* The rows of the club cup chains (season_club_chain.h): the form and the dates of every edition, each with the pages
 * that give them. W is en.wikipedia.org (the page of the edition), R is rsssf.org: sudamcup and copa pages at
 * www.rsssf.org/sacups/NAME.html, ascup pages at www.rsssf.org/tablesa/NAME.html. Where a page gives two or three
 * days for a round, the row takes the first. A sourced day of a longer range is taken when the round's days overlap
 * the round before. Year of a row: the object's +0x40 (the AFC Champions League and ACL Two: the start year of the
 * season; the Copa Sudamericana and the Libertadores qualifying: the calendar year). */
#include "season_club_chain.h"

#include <string.h>

#define ACL "asia_club_champ"
#define AC2 "new_acl_two"
#define SUD "new_sudamericana"
#define LQ "new_liber_qual"
#define CC "con_champ"
#define OFC "oceania_club_champ"
#define GQ "new_goldcup_qual"
#define OQ "new_ofc_qual"
#define AQ "new_acn_qual"
#define SQ "new_asian_qual"

const SeasonChainRow season_chain_rows[] = {
    /* The qualifying of the Gold Cup and of the OFC Nations Cup (slice 28c, items C33 and C35): national teams, the year of
     * the first match (season_nat_qual_rules.c has the entrants). A row holds for its own year, the last row of a file also
     * for the editions after it. Ties of 2021 and 2023: no extra time (the pages show penalties after 90 minutes). */
    {GQ, 2003, "G1x3 P neu m1 @23.4,25.4,27.4 <f", "W 2003 CONCACAF Gold Cup qualification"},
    {GQ, 2015, "K1 b @25.3,29.3 <f", "W 2015 CONCACAF Gold Cup qualification (CFU-UNCAF play-off)"},
    {GQ, 2017, "K1 b @24.3,28.3 <f", "W 2017 CONCACAF Gold Cup qualification (CFU-UNCAF play-off)"},
    /* F384: one ground (DRV PNK Stadium), three ties a day. 2021: Haiti, Trinidad and Tobago, Bermuda on 2 July
     * (ties 0, 1, 5), Guatemala, Guadeloupe, Cuba on 3 July (ties 2, 3, 4); 2023: Antigua and Barbuda, Martinique,
     * Curaçao on 16 June (ties 0 to 2), French Guiana, Suriname, Guyana on 17 June (ties 3 to 5). The ties' order is
     * that of the second round's sources. */
    {GQ, 2021, "K6 Y neu pen @t2.7,2.7,3.7,3.7,3.7,2.7 <f | K3 b neu pen @6.7 <w0.0 <w0.5 <w0.1 <w0.4 <w0.2 <w0.3",
     "W 2021 CONCACAF Gold Cup qualification; R www.rsssf.org/tables/2021gc.html"},
    {GQ, 2023, "K6 Y neu pen @t16.6,16.6,16.6,17.6,17.6,17.6 <f | K3 b neu pen @20.6 <w0.0 <w0.5 <w0.1 <w0.4 <w0.2 <w0.3",
     "W 2023 CONCACAF Gold Cup qualification; R www.rsssf.org/tables/2023gc.html"},
    {GQ, 2024, "K4 b @14.11,18.11 <f | K7 Z @21.3+,25.3+ <w0 <f",
     "W 2024-25 CONCACAF Nations League Play-in; W 2025 CONCACAF Gold Cup qualification"},
    {GQ, 2026, "K4 b @12.11,16.11 <f | K7 Z @25.3+,29.3+ <w0 <f",
     "W 2026-27 CONCACAF Nations League Play-in; W 2027 CONCACAF Gold Cup qualification (March 2027, the days: inference)"},
    {OQ, 2002, "G1x5 P neu m1 @9.3,12.3,14.3,16.3,18.3 <f", "W 2002 OFC Nations Cup qualification"},
    {OQ, 2004, "G1x5 P neu m1 @10.5,12.5,15.5,17.5,19.5 <f & G1x5 P neu m1 @10.5,12.5,15.5,17.5,19.5 <f",
     "W 2006 FIFA World Cup qualification - OFC first round"},
    {OQ, 2011, "G1x4 P neu m1 @22.11,24.11,26.11 <f", "W 2014 FIFA World Cup qualification - OFC first round"},
    {OQ, 2015, "G1x4 P neu m1 @31.8,2.9,4.9 <f", "W 2018 FIFA World Cup qualification - OFC first round"},
    {OQ, 2024, "G1x3 P neu m1 @20.3,23.3,26.3 <f", "W 2024 OFC Men's Nations Cup qualification"},
    /* The qualifying of the Africa Cup of Nations and of the Asian Cup (slice 29c, C36), the year of the first match. W is the
     * page "<year> Africa Cup of Nations qualification" or "<year> AFC Asian Cup qualification"; the days are the most common
     * day of each matchday. The level rule of the African ties: away goals, then penalties (W 2013, 2015 and W 2021
     * qualification preliminary round; 2019, 2023 to 2027: inference). Of the Asian ties: away goals, extra time (W 2019 and
     * 2023 play-off round; 2007 and 2011: inference), with no away goals in 2024 (inference). */
    {AQ, 2002, "G13x4 sz3,4,4,4,4,4,4,3,4,3,3,3,3 F @7.9,12.10,29.3+,7.6+,21.6+,5.7+ <f", "W 2004"},
    {AQ, 2006, "G12x4 sz3,4,4,4,4,4,4,4,4,4,4,3 F @2.9,7.10,25.3+,2.6+,16.6+,8.9+ <f", "W 2008"},
    {AQ, 2010, "G10x4 sz4,4,4,4,4,3,4,4,4,4 F @4.9,10.10,26.3+,5.6+,3.9+,8.10+ <f & "
     "G1x5 F @1.7,9.7,11.8,4.9,9.10,17.11,26.3+,5.6+,3.9+,8.10+ <f", "W 2012"},
    {AQ, 2012, "K2 b pen @15.1,22.1 <f | K14 b pen @29.2,16.6 <NAT12 <w0.1 <NAT5 <w0.0 <NAT9 | "
     "K15 D pen @8.9,13.10 <NAT12 <w1.1 <w1.4 <w1.7 <NAT4 <w1.0 <w1.2 <w1.3 <w1.5 <w1.6 <w1.8 <w1.9 <w1.10 <w1.11 <w1.12 <w1.13",
     "W 2013"},
    {AQ, 2014, "K2 b pen @12.4,20.4 <f | K14 b pen @18.5,31.5 <NAT6 <w0.0 <NAT20 <w0.1 | K7 b pen @20.7,2.8 | "
     "G7x4 F @6.9,10.9,11.10,15.10,15.11,19.11 <w <f", "W 2015"},
    {AQ, 2015, "G13x4 sz4,4,4,4,4,4,4,4,3,4,4,4,4 F @13.6,5.9,25.3+,28.3+,4.6+,3.9+ <f", "W 2017"},
    {AQ, 2017, "K3 b pen @22.3,28.3 <f | G12x4 F @10.6,8.9+,12.10+,16.10+,17.11+,24.3++ <w <f", "W 2019"},
    {AQ, 2019, "K4 b pen @9.10,13.10 <f | G12x4 F @14.11,18.11,25.3+,29.3+,5.6+,5.9+ <w <f", "W 2021 (the revised dates)"},
    {AQ, 2022, "K6 b pen @23.3,28.3 <f | G12x4 sz4,4,3,4,4,4,4,4,4,4,3,4 F @4.6,8.6,23.9,27.9,24.3+,28.3+ <w <f",
     "W 2023, revision of 14 June 2022 (the dates)"},
    {AQ, 2024, "K4 b pen @21.3,26.3 <f | G12x4 F @6.9,10.9,11.10,15.10,14.11,18.11 <w <f", "W 2025"},
    {AQ, 2026, "K6 b pen @26.3,30.3 <f | G12x4 F @26.9,3.10,13.11,17.11,25.3+,29.3+ <w <f",
     "W 2027 (the windows of two matchdays; the days inside them: inference)"},
    /* 2004: one calendar for the seven groups, that of group E (the groups of one place had each its own days). */
    {SQ, 2003, "G6x3 F m1 @21.3,23.3,25.3 <f & K1 b @24.3,30.3 <f | G7x4 F @25.9,27.9,29.9,19.10,21.10,24.10 <g0.1 <w <f", "W 2004"},
    {SQ, 2005, "K1 b @22.12,26.12 <f | G6x4 F @22.2+,1.3+,16.8+,6.9+,11.10+,15.11+ <w <l <f", "W 2007"},
    {SQ, 2008, "K1 b @9.4,23.4 <f | G5x4 sz4,4,3,4,4 F @14.1+,28.1+,14.11+,18.11+,6.1++,3.3++ <w <f", "W 2011"},
    {SQ, 2013, "G5x4 F @6.2,22.3,15.10,15.11,19.11,5.3+ <f", "W 2015"},
    {SQ, 2016, "K5 b @2.6,7.6 <f | K3 b @6.9,11.10 <l0.1 <l0.4 <l0.2 <NAT1 <l0.3 <l0.0 | "
     "G6x4 F @28.3+,13.6+,5.9+,10.10+,14.11+,27.3++ <w0 <w1 <f", "W 2019 and its play-off and third round pages"},
    {SQ, 2021, "K2 b @7.10,11.10 <f | G6x4 F m1 @8.6+,11.6+,14.6+ <w <f", "W 2023 and its play-off and third round pages"},
    {SQ, 2024, "K3 b nag @5.9,10.9 <f | G6x4 F @25.3+,10.6+,9.10+,14.10+,18.11+,31.3++ <w <f",
     "W 2027 and its play-off and third round pages"},

    /* CONCACAF Champions Cup (slice 28, item C29): +0x40 is the start year of the season. MEX, USA, ... a nation's clubs,
     * CAM Central America, CAR the Caribbean. From 2024 the Leagues Cup places are MLS places (Q333; in
     * 2027 the real ones are Mexican). CAM and CAR are the clubs of season_con_champ.c entrants. */
    {CC, 2001, "K8 D nag @3.3+,16.3+ <MEX4 <USA4 <CAM6 <CAR2 | K4 nag @10.4+,24.4+ | K2 nag @7.8+,28.8+ | K1 neu "
     "@18.9+",
     "W 2002 CONCACAF Champions' Cup"},
    {CC, 2002, "K8 D nag @12.3+,26.3+ <MEX4 <USA4 <CAM6 <CAR2 | K4 nag @9.4+,16.4+ | K2 nag @30.4+,7.5+ | K1 nag "
     "@17.9+,8.10+",
     "W 2003 CONCACAF Champions' Cup"},
    {CC, 2003, "K4 D nag @17.3+,24.3+ <MEX2 <USA2 <CAM3 <CAR1 | K2 nag @14.4+,21.4+ | K1 nag @5.5+,12.5+",
     "W 2004 CONCACAF Champions' Cup"},
    {CC, 2004, "K4 D nag @9.3+,16.3+ <MEX2 <USA2 <CAM3 <CAR1 | K2 nag @6.4+,13.4+ | K1 nag @4.5+,11.5+",
     "W 2005 CONCACAF Champions' Cup"},
    {CC, 2005, "K4 D nag @22.2+,8.3+ <MEX2 <USA2 <CAM3 <CAR1 | K2 nag @22.3+,29.3+ | K1 nag @12.4+,19.4+",
     "W 2006 CONCACAF Champions' Cup"},
    {CC, 2006, "K4 D nag @21.2+,1.3+ <MEX2 <USA2 <CAM3 <CAR1 | K2 nag @15.3+,5.4+ | K1 nag @18.4+,25.4+",
     "W 2007 CONCACAF Champions' Cup"},
    {CC, 2007, "K4 D nag @12.3+,19.3+ <MEX2 <USA2 <CAM3 <CAR1 | K2 nag @2.4+,9.4+ | K1 nag @23.4+,30.4+",
     "W 2008 CONCACAF Champions' Cup"},
    {CC, 2008, "K8 D @26.8,2.9 <MEX2 <USA2 <CRC1 <HON1 <PAN1 <CAN1 <GUA1 <SLV1 <PAN1 <BLZ1 <NCA1 <JAM1 <TRI1 "
     "<PUR1 | G4x4 P @16.9,23.9,30.9,7.10,21.10,28.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <SLV1 <w0 | K4 s "
     "@24.2+,3.3+ <g1.1 <g1.2 | K2 @17.3+,7.4+ | K1 @22.4+,12.5+",
     "W 2008-09 CONCACAF Champions League (the final's second leg on its played day)"},
    {CC, 2009, "K8 D @28.7,4.8 <MEX2 <USA2 <CRC1 <HON1 <PAN1 <CAN1 <HON1 <SLV1 <GUA1 <PAN1 <CRC1 <TRI2 <PUR1 | "
     "G4x4 P @18.8,25.8,15.9,22.9,29.9,20.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <SLV1 <w0 | K4 s "
     "@9.3+,16.3+ <g1.1 <g1.2 | K2 @30.3+,6.4+ | K1 @21.4+,28.4+",
     "W 2009-10 CONCACAF Champions League"},
    {CC, 2010, "K8 D @27.7,3.8 <MEX2 <USA2 <CRC1 <HON1 <SLV1 <CAN1 <GUA1 <PAN2 <SLV1 <HON1 <PUR1 <TRI2 | G4x4 P "
     "@17.8,24.8,14.9,21.9,28.9,19.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <PAN1 <w0 | K4 s @22.2+,1.3+ <g1.1 "
     "<g1.2 | K2 @15.3+,5.4+ | K1 @20.4+,27.4+",
     "W 2010-11 CONCACAF Champions League"},
    {CC, 2011, "K8 D @26.7,2.8 <MEX2 <USA2 <CRC1 <HON1 <SLV1 <CAN1 <GUA1 <PAN1 <SLV1 <NCA1 <HON1 <PUR1 <HAI1 "
     "<GUY1 | G4x4 P @16.8,23.8,13.9,20.9,27.9,18.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <PAN1 <w0 | K4 s "
     "@6.3+,13.3+ <g1.1 <g1.2 | K2 @28.3+,4.4+ | K1 @18.4+,25.4+",
     "W 2011-12 CONCACAF Champions League"},
    {CC, 2012, "G8x3 U @31.7,21.8,28.8,18.9,25.9,23.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <PAN1 <MEX2 <USA2 <CRC1 "
     "<HON1 <SLV1 <CAN1 <GUA1 <PAN1 <SLV2 <NCA1 <CAR3 | K4 t @5.3+,12.3+ <b0.1x8 | K2 b @2.4+,9.4+ "
     "<w1.3 <w1.0 <w1.2 <w1.1 | K1 b @24.4+,1.5+ <w2.1 <w2.0",
     "W 2012-13 CONCACAF Champions League"},
    {CC, 2013, "G8x3 U @6.8,20.8,27.8,17.9,24.9,22.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <PAN1 <MEX2 <USA2 <CRC1 "
     "<HON1 <SLV1 <CAN1 <GUA1 <PAN1 <SLV1 <NCA1 <CRC1 <CAR3 | K4 t @11.3+,18.3+ <b0.1x8 | K2 b "
     "@1.4+,8.4+ <w1.3 <w1.0 <w1.2 <w1.1 | K1 b @15.4+,23.4+ <w2.1 <w2.0",
     "W 2013-14 CONCACAF Champions League"},
    {CC, 2014, "G8x3 U @5.8,19.8,26.8,16.9,23.9,21.10 <MEX2 <USA2 <CRC1 <HON1 <GUA1 <PAN1 <MEX2 <USA2 <CRC1 "
     "<HON1 <SLV1 <CAN1 <GUA1 <PAN1 <SLV1 <NCA1 <CRC1 <CAR3 | K4 t @24.2+,3.3+ <b0.1x8 | K2 b "
     "@17.3+,7.4+ <w1.3 <w1.0 <w1.2 <w1.1 | K1 b @22.4+,29.4+ <w2.1 <w2.0",
     "W 2014-15 CONCACAF Champions League"},
    {CC, 2015, "G8x3 U @4.8,18.8,25.8,15.9,22.9,20.10 <MEX4 <USA4 <CRC2 <HON2 <GUA2 <PAN2 <CAN1 <SLV2 <NCA1 "
     "<BLZ1 <CAR3 | K4 t @23.2+,1.3+ <b0.1x8 | K2 b @15.3+,5.4+ <w1.3 <w1.0 <w1.2 <w1.1 | K1 b "
     "@20.4+,27.4+ <w2.1 <w2.0",
     "W 2015-16 CONCACAF Champions League"},
    {CC, 2016, "G8x3 U @2.8,16.8,23.8,13.9,27.9,18.10 <MEX4 <USA4 <CRC2 <HON2 <GUA2 <PAN1 <CAN1 <PAN1 <SLV2 "
     "<NCA1 <BLZ1 <CAR3 | K4 t @21.2+,28.2+ <b0.1x8 | K2 b @14.3+,4.4+ <w1.3 <w1.0 <w1.2 <w1.1 | K1 b "
     "@18.4+,26.4+ <w2.1 <w2.0",
     "W 2016-17 CONCACAF Champions League"},
    {CC, 2017, "K8 S pen @20.2+,27.2+ <MEX4 <USA4 <CAN1 <CRC2 <HON2 <PAN1 <SLV1 <CAR1 | K4 B pen @6.3+,13.3+ | K2 h0 "
     "pen @3.4+,10.4+ | K1 h0 pen @17.4+,25.4+",
     "W 2018 CONCACAF Champions League"},
    {CC, 2018, "K8 S pen @19.2+,26.2+ <MEX4 <USA4 <CAN1 <CRC2 <HON1 <PAN1 <SLV1 <GUA1 <CAR1 | K4 B pen @5.3+,12.3+ | "
     "K2 h0 pen @3.4+,10.4+ | K1 h0 pen nag @23.4+,1.5+",
     "W 2019 CONCACAF Champions League"},
    {CC, 2019, "K8 S pen @18.2+,25.2+ <MEX4 <USA4 <CAN1 <CAM6 <CAR1 | K4 B pen @10.3+,17.3+ | K2 h0 pen @7.4+,14.4+ "
     "| K1 h0 @28.4+,5.5+",
     "W 2020 CONCACAF Champions League (the original days and form, Q277)"},
    {CC, 2020, "K8 S pen @6.4+,13.4+ <MEX4 <USA4 <CAN1 <CAM5 <CAR2 | K4 B pen @27.4+,4.5+ | K2 h0 pen @11.8+,24.8+ | "
     "K1 h0 @28.10+",
     "W 2021 CONCACAF Champions League (the second semi-final legs on their original days)"},
    {CC, 2021, "K7 S pen @15.2+,22.2+ <MEX4 <USA3 <CAN2 <CAM5 | K4 B pen @8.3+,15.3+ <w0 <USA1 | K2 h0 pen "
     "@5.4+,12.4+ | K1 h0 nag @27.4+,4.5+",
     "W 2022 CONCACAF Champions League (a club with no opponent went to the quarter-finals)"},
    {CC, 2022, "K8 S pen @7.3+,14.3+ <MEX4 <USA4 <CAN1 <CAM6 <CAR1 | K4 B pen @5.4+,11.4+ | K2 h0 pen @25.4+,2.5+ | "
     "K1 h0 nag @31.5+,4.6+",
     "W 2023 CONCACAF Champions League"},
    {CC, 2023, "K11 R @6.2+,13.2+ <MEX5 <USA7 <CAN3 <CAM5 <CAR2 | K8 c @5.3+,12.3+ <w0.3 <MEX1 <w0.4 <USA1 <w0.5 "
     "<w0.0 <w0.6 <USA1 <w0.7 <CAM1 <w0.8 <w0.2 <w0.9 <w0.1 <w0.10 <CAR1 | K4 h1 @2.4+,9.4+ | K2 h1 "
     "@23.4+,30.4+ | K1 h1 @1.6+",
     "W 2024 CONCACAF Champions Cup"},
    {CC, 2024, "K11 R @4.2+,11.2+ <MEX5 <USA7 <CAN3 <CAM5 <CAR2 | K8 c @4.3+,11.3+ <w0.3 <MEX1 <w0.4 <USA1 <w0.5 "
     "<w0.0 <w0.6 <USA1 <w0.7 <CAM1 <w0.8 <w0.2 <w0.9 <w0.1 <w0.10 <CAR1 | K4 h1 @1.4+,8.4+ | K2 h1 "
     "@23.4+,30.4+ | K1 h1 @1.6+",
     "W 2025 CONCACAF Champions Cup"},
    {CC, 2025, "K11 R @3.2+,10.2+ <MEX5 <USA6 <CAN4 <CAM5 <CAR2 | K8 c @10.3+,17.3+ <w0.3 <MEX1 <w0.4 <USA1 <w0.5 "
     "<w0.0 <w0.6 <USA1 <w0.7 <CAM1 <w0.8 <w0.2 <w0.9 <w0.1 <w0.10 <CAR1 | K4 h1 @7.4+,14.4+ | K2 h1 "
     "@28.4+,5.5+ | K1 h1 @30.5+",
     "W 2026 CONCACAF Champions Cup; W CONCACAF Champions Cup (extra time)"},
    {CC, 2026, "K11 R @2.2+,9.2+ <MEX5 <USA6 <CAN4 <CAM5 <CAR2 | K8 c @9.3+,16.3+ <w0.3 <MEX1 <w0.4 <USA1 <w0.5 "
     "<w0.0 <w0.6 <USA1 <w0.7 <CAM1 <w0.8 <w0.2 <w0.9 <w0.1 <w0.10 <CAR1 | K4 h1 @6.4+,13.4+ | K2 h1 "
     "@27.4+,4.5+ | K1 h1 @5.6+",
     "W 2027 CONCACAF Champions Cup (read on 2 December 2026)"},
    /* The Oceania club competition (slice 28, item C30): +0x40 is the start year of the season. */
    {OFC, 2004, "K5 b @4.3+,6.3+ <ASA1 <NZL1 <COK1 <NCL1 <PNG1 <SAM1 <TGA1 <VAN1 <FIJ1 <SOL1 | G2x4 m1 "
     "@31.5+,2.6+,4.6+ <w0 <AUS1 <TAH2 | K2 neu s @7.6+ <g1.1 <g1.2 | K1 neu b @10.6+ <l2 & K1 neu b "
     "@10.6+ <w2",
     "W 2005 OFC Club Championship (the five ties of February to April on the days of one)"},
    {OFC, 2005, "G1x4 m1 @6.2+,8.2+,10.2+ <COK1 <SAM1 <TGA1 <VAN1 | G2x4 m1 @10.5+,13.5+,16.5+ <g0.1 <NZL2 <FIJ1 "
     "<NCL1 <PNG1 <SOL1 <TAH1 | K2 neu s @19.5+ <g1.1 <g1.2 | K1 neu b @21.5+ <l2 & K1 neu b @21.5+ "
     "<w2",
     "W 2006 OFC Club Championship"},
    {OFC, 2006, "G2x3 @21.1+,24.1+,20.2+,22.2+,31.3+,4.4+ <NZL2 <NCL1 <FIJ1 <SOL1 <TAH1 | K1 @21.4+,29.4+ <g0.1",
     "W 2007 OFC Champions League; R oceacup07"},
    {OFC, 2007, "G1x3 m1 @12.6,14.6,16.6 <VAN1 <NCL1 <PNG1 | G2x3 @27.10,31.10,15.2+,20.2+,28.3+,2.4+ <g0.1 "
     "<NZL2 <FIJ1 <SOL1 <TAH1 | K1 @26.4+,11.5+ <g1.1",
     "W 2007-08 OFC Champions League; R oceacup08 (the Cook Islands withdrew)"},
    {OFC, 2008, "G2x3 @2.11,22.11,13.12,14.2+,7.3+,5.4+ <NZL2 <FIJ1 <PNG1 <SOL1 <VAN1 | K1 @25.4+,3.5+ <g0.1",
     "W 2008-09 OFC Champions League"},
    {OFC, 2009, "G2x4 @17.10,7.11,28.11,13.2+,6.3+,27.3+ <NZL2 <FIJ1 <NCL1 <PNG1 <SOL1 <TAH1 <VAN1 | K1 "
     "@17.4+,2.5+ <g0.1",
     "W 2009-10 OFC Champions League"},
    {OFC, 2010, "G2x4 @23.10,13.11,4.12,5.2+,26.2+,19.3+ <NZL2 <FIJ1 <NCL1 <PNG1 <SOL1 <TAH1 <VAN1 | K1 "
     "@2.4+,17.4+ <g0.1",
     "W 2010-11 OFC Champions League"},
    {OFC, 2011, "G2x4 @29.10,19.11,3.12,18.2+,3.3+,31.3+ <NZL2 <FIJ1 <NCL1 <PNG1 <SOL1 <TAH1 <VAN1 | K1 "
     "@29.4+,12.5+ <g0.1",
     "W 2011-12 OFC Champions League"},
    {OFC, 2012, "G1x4 m1 @23.5,25.5,27.5 <ASA1 <COK1 <SAM1 <TGA1 | K1 b @30.5 <g0.1 <NCL1 | G2x4 "
     "@30.3+,5.4+,13.4+,17.4+,20.4+,27.4+ <w1 <NZL2 <FIJ1 <PNG1 <SOL1 <TAH1 <VAN1 | K2 s @4.5+,11.5+ "
     "<g2.1 <g2.2 | K1 @19.5+",
     "W 2012-13 OFC Champions League (the preliminary stage of 1 to 8 May 2012 moves behind the final of 12 May)"},
    {OFC, 2013, "G1x4 m1 @15.10,17.10,19.10 <ASA1 <COK1 <SAM1 <TGA1 | G3x4 m1 @8.4+,11.4+,14.4+ <g0.1 <FIJ2 "
     "<NZL2 <TAH2 <VAN2 <NCL1 <PNG1 <SOL1 | K2 @26.4+,3.5+ <g1.1 <b1.2x1 | K1 @10.5+,18.5+",
     "W 2013-14 OFC Champions League"},
    {OFC, 2014, "G1x4 m1 @7.10,9.10,11.10 <ASA1 <COK1 <SAM1 <TGA1 | G3x4 m1 @11.4+,14.4+,18.4+ <g0.1 <FIJ2 <NZL2 "
     "<TAH2 <VAN2 <NCL1 <PNG1 <SOL1 | K2 neu @21.4+ <g1.1 <b1.2x1 | K1 neu @26.4+",
     "W 2014-15 OFC Champions League"},
    {OFC, 2015, "G1x4 m1 @26.1+,28.1+,30.1+ <ASA1 <COK1 <SAM1 <TGA1 | G3x4 m1 @9.4+,12.4+,16.4+ <g0.1 <FIJ2 "
     "<NZL2 <NCL2 <PNG2 <SOL1 <TAH1 <VAN1 | K2 neu @20.4+ <g1.1 <b1.2x1 | K1 neu @23.4+",
     "W 2016 OFC Champions League"},
    {OFC, 2016, "G1x4 m1 @28.1+,31.1+,3.2+ <ASA1 <COK1 <SAM1 <TGA1 | G4x4 m1 @11.3+,14.3+,17.3+ <g0.1 <g0.2 "
     "<FIJ2 <NZL2 <NCL2 <PNG2 <SOL2 <TAH2 <VAN2 | K2 @8.4+,16.4+ <g1.1 | K1 @30.4+,7.5+",
     "W 2017 OFC Champions League (the groups on the days of group D)"},
    {OFC, 2017, "G1x4 m1 @20.1+,23.1+,26.1+ <ASA1 <COK1 <SAM1 <TGA1 | G4x4 m1 @10.2+,13.2+,16.2+ <g0.1 <g0.2 "
     "<FIJ2 <NZL2 <NCL2 <PNG2 <SOL2 <TAH2 <VAN2 | K4 s @7.4+ <g1.1 <g1.2 | K2 @22.4+,29.4+ | K1 "
     "@13.5+,20.5+",
     "W 2018 OFC Champions League (the groups on the days of group A)"},
    {OFC, 2018, "G1x4 m1 @26.1+,29.1+,1.2+ <ASA1 <COK1 <SAM1 <TGA1 | G4x4 m1 @10.2+,13.2+,16.2+ <g0.1 <g0.2 "
     "<FIJ2 <NZL2 <NCL2 <PNG2 <SOL2 <TAH2 <VAN2 | K4 s @6.4+ <g1.1 <g1.2 | K2 @28.4+ | K1 @11.5+",
     "W 2019 OFC Champions League (the groups on the days of groups A and B)"},
    {OFC, 2019, "G1x4 m1 @25.1+,28.1+,31.1+ <ASA1 <COK1 <SAM1 <TGA1 | G4x4 m1 @16.2+,19.2+,22.2+ <g0.1 <g0.2 "
     "<FIJ2 <NZL2 <NCL2 <PNG2 <SOL2 <TAH2 <VAN2 | K4 s @4.4+ <g1.1 <g1.2 | K2 @25.4+ | K1 @16.5+",
     "W 2020 OFC Champions League (the knockout on its original days, Q277)"},
    {OFC, 2020, NULL, "club-world-379: not held"},
    {OFC, 2021, "K6 N @11.2+,18.2+ <FIJ2 <NCL2 <PNG2 <SOL2 <TAH2 <VAN2 | G2x4 m1 @14.5+,17.5+,20.5+ <w0 <NZL1 "
     "<COK1 | K2 neu s @24.5+ <g1.1 <g1.2 | K1 neu @27.5+",
     "W 2022 OFC Champions League (on the days of 2023, Q277)"},
    {OFC, 2022, "G1x4 m1 @18.2+,21.2+,24.2+ <ASA1 <COK1 <SAM1 <TGA1 & K7 N @11.2+,18.2+ <FIJ2 <NCL2 <PNG2 <SOL2 "
     "<TAH2 <VAN2 <NZL2 | G2x4 m1 @14.5+,17.5+,20.5+ <g0.1 <w0 | K2 neu s @24.5+ <g1.1 <g1.2 | K1 neu "
     "@27.5+",
     "W 2023 OFC Champions League and its qualifying, group and knockout pages"},
    {OFC, 2023, "G1x4 m1 @17.2+,20.2+,23.2+ <ASA1 <COK1 <SAM1 <TGA1 & K7 N @17.2+,24.2+ <FIJ2 <NCL2 <PNG2 <SOL2 "
     "<TAH2 <VAN2 <NZL2 | G2x4 m1 @12.5+,15.5+,18.5+ <g0.1 <w0 | K2 neu s @22.5+ <g1.1 <g1.2 | K1 neu "
     "@24.5+",
     "W 2024 OFC Men's Champions League and its qualifying page"},
    {OFC, 2024, "G1x3 m1 @8.2+,11.2+,14.2+ <COK1 <SAM1 <TGA1 | G2x4 m1 @30.3+,2.4+,5.4+ <g0.1 <NZL1 <FIJ1 <NCL1 "
     "<PNG1 <SOL1 <TAH1 <VAN1 | K2 neu s @9.4+ <g1.1 <g1.2 | K1 neu @12.4+",
     "W 2025 OFC Men's Champions League"},
    {OFC, 2025, "G1x4 m1 @31.1+,3.2+,6.2+ <ASA1 <COK1 <SAM1 <TGA1 | G2x4 m1 @30.3+,2.4+,5.4+ <g0.1 <NZL1 <FIJ1 "
     "<NCL1 <PNG1 <SOL1 <TAH1 <VAN1 | K2 neu s @9.4+ <g1.1 <g1.2 | K1 neu @12.4+",
     "W 2026 OFC Men's Champions League (the finals on the days of 2025, Q277)"},
    /* AFC Champions League. 2001/02 keeps the original's zones (the last Asian Club Championship). */
    {ACL, 2002, "K3/0 @13.8,28.8 <JOR1 <LIB2 <OMA1 <PLE1 <KGZ1 | K8/2 @11.9,25.9 <w <BHR2 <KUW1 <TKM1 <SYR1 <UAE1 <QAT1 "
     "<TJK1 <UZB1 <YEM1 <JOR1 <PLE1 <SYR1 <IND1 <SRI2 <MDV1 | K8/8 @9.10,23.10 <w <IRN1 <IRQ1 <KSA1 <KUW1 <QAT1 "
     "<TJK1 <TKM1 <UZB1 <CHN1 <JPN1 <KOR1 <THA1 <VIE1 <HKG1 <MDV1 <SIN1 <MAC1 <BRU1 <IDN2 <IND1 <SIN1 | K4/4 "
     "@13.11,27.11 | G2/2x4 m1 @9.3+,12.3+,15.3+ <w <IRN1 <IRQ1 <KSA1 <UAE1 <CHN1 <JPN1 <KOR1 <THA1 | K2 x "
     "@9.4+,23.4+ <g4.1 | K1 @3.10+,11.10+",
     "W 2002-03 AFC Champions League (and its qualification page); R ascup03 (dates)"},
    {ACL, 2003, "G4/3x4 @11.2+,25.2+,6.4+,20.4+,5.5+,19.5+ <BHR2 <IRN2 <IRQ2 <KUW2 <QAT2 <KSA2 <UAE2 <UZB2 <CHN2 <IDN2 <JPN2 "
     "<KOR2 <THA2 <VIE2 | K4 n @14.9+,21.9+ <g0.1 <H1 | K2 @19.10+,26.10+ | K1 @24.11+,1.12+",
     "W 2004 AFC Champions League; R ascup04 (group days)"},
    {ACL, 2004, "G4/3x4 @9.3+,16.3+,6.4+,20.4+,11.5+,25.5+ <IRN2 <IRQ2 <KUW2 <QAT2 <KSA2 <SYR2 <UAE2 <UZB2 <CHN2 <IDN2 <JPN2 "
     "<KOR2 <THA2 <VIE2 | K4 n @14.9+,21.9+ <g0.1 <H1 | K2 @28.9+,12.10+ | K1 @26.10+,5.11+",
     "W 2005 AFC Champions League"},
    {ACL, 2005, "G4/3x4 sz4,4,4,4,4,2,2 @8.3+,22.3+,12.4+,26.4+,3.5+,17.5+ <IRN2 <IRQ2 <KUW2 <QAT2 <KSA2 <SYR2 <UAE2 <UZB2 "
     "<CHN2 <JPN2 <KOR2 <VIE2 | K4 n @13.9+,20.9+ <g0.1 <H1 | K2 @27.9+,18.10+ | K1 @1.11+,8.11+",
     "W 2006 AFC Champions League (groups F and G of two clubs after the disqualifications)"},
    {ACL, 2006, "G4/3x4 sz4,3,4,4,4,4,4 @7.3+,21.3+,11.4+,25.4+,9.5+,23.5+ <IRN1 <IRQ2 <KUW2 <QAT2 <KSA2 <SYR2 <UAE2 <UZB2 "
     "<AUS2 <CHN2 <IDN2 <JPN2 <KOR2 <THA1 <VIE1 | K4 n @19.9+,26.9+ <g0.1 <H1 | K2 @3.10+,24.10+ | K1 "
     "@7.11+,14.11+",
     "W 2007 AFC Champions League (28 entered the groups, group B was reduced to three, and the holder)"},
    {ACL, 2007, "G4/3x4 @12.3+,19.3+,9.4+,23.4+,8.5+,21.5+ <IRN2 <IRQ2 <KUW2 <QAT2 <KSA2 <SYR2 <UAE2 <UZB2 <AUS2 <CHN2 <JPN2 "
     "<KOR2 <THA2 <VIE2 | K4 n @17.9+,24.9+ <g0.1 <H1 | K2 @8.10+,22.10+ | K1 @5.11+,12.11+",
     "W 2008 AFC Champions League"},
    {ACL, 2008, "K0/1 @18.2+ <SIN1 <THA1 | K1/1 @25.2+ <w <UAE1 <IND1 <IDN1 | G4/4x4 @10.3+,17.3+,7.4+,21.4+,5.5+,19.5+ <w "
     "<KSA4 <UAE3 <IRN4 <UZB2 <QAT2 <JPN4 <KOR4 <CHN4 <AUS2 <IDN1 | KW4 s @27.5+ <g2.1 <g2.2 | KE4 s @24.6+ <g2.1 "
     "<g2.2 | K4 @23.9+,30.9+ <w3 <w4 | K2 @21.10+,28.10+ | K1 neu @7.11+",
     "W 2009 AFC Champions League, and its qualifying play-off"},
    {ACL, 2009, "K1/2 @30.1+ <SYR1 <UAE1 <IDN1 <SIN1 <THA1 <VIE1 | K1/1 @6.2+ <w <IND1 | G4/4x4 "
     "@23.2+,9.3+,23.3+,30.3+,13.4+,27.4+ <w <IRN4 <KSA4 <UAE3 <QAT2 <UZB2 <CHN4 <JPN4 <KOR4 <AUS2 <IDN1 | K4/4 s "
     "@11.5+ <g2.1 <g2.2 | K4 p @15.9+,22.9+ | K2 @6.10+,20.10+ | K1 neu @13.11+",
     "W 2010 AFC Champions League"},
    {ACL, 2010, "K1/1 @12.2+ <QAT1 <SYR1 <IDN1 <THA1 | K1/1 @19.2+ <w <IND1 <UAE1 | G4/4x4 @1.3+,15.3+,5.4+,19.4+,3.5+,10.5+ "
     "<w <IRN4 <KSA4 <UAE3 <QAT2 <UZB2 <JPN4 <CHN4 <KOR4 <AUS2 <IDN1 | K4/4 s @24.5+ <g2.1 <g2.2 | K4 p "
     "@14.9+,27.9+ | K2 @19.10+,26.10+ | K1 @5.11+",
     "W 2011 AFC Champions League"},
    {ACL, 2011, "K1/0 @10.2+ <IRN2 | K2/2 @18.2+ <w <KSA1 <UAE1 <UZB1 <KOR1 <AUS1 <THA1 <IDN1 | G4/4x4 "
     "@6.3+,20.3+,3.4+,17.4+,1.5+,15.5+ <w <QAT4 <KSA3 <UAE3 <UZB2 <IRN2 <UZB1 <JPN4 <KOR3 <CHN3 <AUS2 <THA1 | "
     "KW4 s @22.5+ <g2.1 <g2.2 | KE4 s @29.5+ <g2.1 <g2.2 | K4 p @19.9+,2.10+ <w3 <w4 | K2 @24.10+,31.10+ | K1 "
     "@10.11+",
     "W 2012 AFC Champions League"},
    {ACL, 2012, "K2/1 @9.2+ <IRN1 <UAE2 <UZB1 <AUS1 <THA1 | G4/4x4 @26.2+,12.3+,2.4+,9.4+,23.4+,30.4+ <w <KSA4 <QAT4 <IRN3 "
     "<UAE2 <UZB1 <UZB1 <JPN4 <KOR4 <CHN4 <AUS1 <THA1 | K4/4 s @14.5+,21.5+ <g1.1 <g1.2 | K4 p @21.8+,18.9+ | K2 "
     "@25.9+,2.10+ | K1 @26.10+,9.11+",
     "W 2013 AFC Champions League"},
    {ACL, 2013, "K3/2 @2.2+ b <KUW1 <IRQ1 <OMA1 <KUW1 <JOR1 <BHR1 <IND1 <VIE1 <SIN1 <HKG1 | K4/2 @8.2+ b <QAT1 <w0.2 <UAE1 "
     "<w0.1 <UZB1 <w0.0 <QAT1 <UZB1 <THA1 <w0.3 <THA1 <w0.4 | K2/2 @15.2+ b <w1.0 <w1.2 <w1.3 <w1.1 <AUS1 <w1.4 <CHN1 "
     "<w1.5 | G4/4x4 @25.2+,11.3+,18.3+,1.4+,15.4+,22.4+ <w <IRN4 <KSA4 <UAE3 <QAT2 <UZB1 "
     "<JPN4 <KOR4 <CHN3 <AUS2 <THA1 | K4/4 s @6.5+,13.5+ <g3.1 <g3.2 | K2/2 @19.8+,26.8+ | K1/1 @16.9+,30.9+ | K1 "
     "x @25.10+,1.11+",
     "W 2014 AFC Champions League"},
    {ACL, 2014, "K0/2 @4.2+ b <MAS1 <IND1 <MYA1 <SIN1 | K3/4 @10.2+ b <QAT1 <BHR1 <KUW1 <JOR1 <QAT1 <OMA1 <THA1 <w0.0 <THA1 "
     "<HKG1 <CHN1 <w0.1 <VIE1 <IDN1 | K4/4 @17.2+ b <KSA1 <w1.1 <UAE1 <w1.0 <UZB1 <UAE1 <IRN1 <w1.2 <CHN1 <w1.3 <AUS1 "
     "<w1.5 <KOR1 <w1.6 <JPN1 <w1.4 | G4/4x4 "
     "@24.2+,3.3+,17.3+,7.4+,21.4+,5.5+ <w <KSA3 <IRN3 <UZB3 <UAE2 <QAT1 <KOR3 <JPN3 <AUS2 <CHN2 <THA1 <VIE1 | "
     "K4/4 s @19.5+,26.5+ <g3.1 <g3.2 | K2/2 @25.8+,15.9+ | K1/1 @29.9+,20.10+ | K1 x @7.11+,21.11+",
     "W 2015 AFC Champions League, and its qualifying play-off"},
    {ACL, 2015, "K0/1 @27.1+ b <IND1 <SIN1 | K0/4 @2.2+ b <CHN1 <w0.0 <THA1 <MAS1 <THA1 <MYA1 <VIE1 <HKG1 | K4/4 @9.2+ b "
     "<KSA1 <JOR1 <UAE1 <QAT1 <UZB1 <UAE1 <IRN1 <QAT1 <KOR1 <w1.3 <AUS1 <w1.0 <JPN1 <w1.2 <CHN1 <w1.1 | G4/4x4 @23.2+,1.3+,15.3+,5.4+,19.4+,3.5+ <w <KSA3 <IRN3 "
     "<UZB3 <UAE2 <QAT1 <KOR3 <JPN3 <AUS2 <CHN2 <THA1 <VIE1 | K4/4 s @17.5+,24.5+ <g3.1 <g3.2 | K2/2 @23.8+,13.9+ "
     "| K1/1 @27.9+,18.10+ | K1 x @19.11+,26.11+",
     "W 2016 AFC Champions League, and its qualifying play-off"},
    {ACL, 2016, "K0/1 @24.1+ b <PHI1 <SIN1 | K2/4 @31.1+ b <JOR1 <IND1 <UZB1 <BHR1 <HKG1 <VIE1 <THA1 <MYA1 <AUS1 <w0.0 "
     "<THA1 <MAS1 | K4/4 @7.2+ b <KSA1 <w1.1 <UAE1 <w1.0 <QAT1 <UZB1 <IRN1 <QAT1 <JPN1 <w1.5 <CHN1 <w1.3 <KOR1 <w1.2 "
     "<CHN1 <w1.4 | G4/4x4 @20.2+,27.2+,13.3+,10.4+,24.4+,8.5+ <w "
     "<UAE3 <KSA3 <IRN3 <QAT2 <UZB1 <KOR3 <JPN3 <CHN2 <AUS2 <THA1 <HKG1 | K4/4 s @22.5+,29.5+ <g3.1 <g3.2 | K2/2 "
     "@21.8+,11.9+ | K1/1 @26.9+,17.10+ | K1 x @18.11+,25.11+",
     "W 2017 AFC Champions League, and its qualifying play-offs"},
    {ACL, 2017, "K0/2 @16.1+ b <MYA1 <PHI1 <IDN1 <SIN1 | K0/4 @23.1+ b <AUS1 <w0.0 <THA1 <w0.1 <HKG1 <VIE1 <THA1 <MAS1 | "
     "K4/4 @30.1+ b <UZB1 <JOR1 <IRN1 <IND1 <UAE1 <BHR1 <QAT1 <UZB1 <CHN1 <w1.1 <JPN1 <w1.3 <KOR1 <w1.2 <CHN1 <w1.0 | "
     "G4/4x4 @12.2+,19.2+,5.3+,12.3+,2.4+,16.4+ <w <UAE3 "
     "<KSA2 <IRN3 <QAT3 <UZB1 <KOR3 <JPN3 <CHN2 <AUS2 <THA1 <HKG1 | K4/4 s @7.5+,14.5+ <g3.1 <g3.2 | K2/2 "
     "@27.8+,17.9+ | K1/1 @2.10+,23.10+ | K1 x @3.11+,10.11+",
     "W 2018 AFC Champions League, and its qualifying play-offs"},
    {ACL, 2018, "K1/2 @5.2+ b <JOR1 <KUW1 <PHI1 <MYA1 <SIN1 <IDN1 | K4/4 @12.2+ b <UZB1 <TJK1 <UZB1 <IRQ1 <IRN1 <w0.0 <IRN1 "
     "<IND1 <AUS1 <w0.2 <THA1 <w0.1 <THA1 <VIE1 <MAS1 <HKG1 | K4/4 @19.2+ b <QAT1 <w1.3 <KSA1 <w1.0 <QAT1 <w1.2 <UAE1 "
     "<w1.1 <CHN1 <w1.6 <JPN1 <w1.5 <JPN1 <w1.4 <KOR1 <w1.7 | G4/4x4 "
     "@4.3+,11.3+,8.4+,22.4+,6.5+,20.5+ <w <UAE3 <KSA3 <QAT2 <IRN2 <UZB1 <IRQ1 <KOR3 <CHN3 <JPN2 <AUS2 <THA1 "
     "<MAS1 | KE4 s @18.6+,25.6+ <g3.1 <g3.2 | KW4 s @5.8+,12.8+ <g3.1 <g3.2 | K2/2 @26.8+,16.9+ <w4 <w5 | K1/1 "
     "@1.10+,22.10+ | K1 x @9.11+,24.11+",
     "W 2019 AFC Champions League, and its qualifying play-offs"},
    /* Q277: the original schedule of 2020, the single matches of the real knockout. */
    {ACL, 2019, "K2/2 @14.1+ b <IND1 <BHR1 <JOR1 <KUW1 <PHI1 <MYA1 <SIN1 <IDN1 | K4/4 @21.1+ b <UZB1 <TJK1 <UZB1 <IRQ1 <IRN1 "
     "<w0.1 <IRN1 <w0.0 <AUS1 <w0.3 <THA1 <w0.2 <THA1 <VIE1 <MAS1 <HKG1 | K4/4 @28.1+ b <UAE1 <w1.1 <QAT1 <w1.3 <QAT1 "
     "<w1.2 <KSA1 <w1.0 <CHN1 <w1.6 <KOR1 <w1.7 <JPN1 <w1.5 <JPN1 <w1.4 | G4/4x4 "
     "@10.2+,17.2+,2.3+,6.4+,20.4+,4.5+ <w <UAE3 <KSA3 <QAT2 <IRN2 <UZB1 <IRQ1 <KOR3 <CHN3 <JPN2 <AUS2 <THA1 "
     "<MAS1 | KW4 s @18.5+ <g3.1 <g3.2 | KE4 s @26.5+ <g3.1 <g3.2 | K2/2 @24.8+ <w4 <w5 | K1/1 @29.9+ | K1 x neu "
     "@19.12+",
     "W 2020 AFC Champions League (the original schedule and the knockout), and its qualifying play-offs"},
    {ACL, 2020, "KW4 @7.4+ b <QAT1 <UZB1 <UAE1 <IRQ1 <KSA1 <IRQ1 <IRN1 <UAE1 | GW5x4 @14.4+,17.4+,20.4+,23.4+,26.4+,29.4+ <w <QAT3 <KSA3 "
     "<IRN3 <UAE2 <IRQ1 <UZB1 <JOR1 <IND1 <TJK1 | KE2 @20.6+ b <AUS1 <MYA1 <AUS1 <PHI1 | KE4 @23.6+ b <JPN1 <w2.0 "
     "<KOR1 <THA1 <KOR1 <THA1 <CHN1 <w2.1 | GE5x4 @26.6+,29.6+,2.7+,5.7+,8.7+,11.7+ <w <CHN3 <JPN3 <KOR2 <THA2 <AUS1 <PHI1 <VIE1 <MAS1 <SIN1 "
     "<HKG1 | K4/4 s @14.9+ <g1.1 <g4.1 <b1.2x3 <b4.2x3 | K2/2 @16.10+ | K1/1 @19.10+ | K1 x @23.11+",
     "W 2021 AFC Champions League, its qualifying play-offs and its group stage"},
    {ACL, 2021, "KE2 @8.3+ b <AUS1 <PHI1 <AUS1 <MYA1 | K3/4 @15.3+ b <KSA1 <SYR1 <UAE1 <UZB1 <UAE1 <IRQ1 <CHN1 <w0.0 <KOR1 "
     "<THA1 <JPN1 <w0.1 <KOR1 <THA1 | G5/5x4 "
     "@7.4+,10.4+,14.4+,18.4+,22.4+,26.4+ @E:15.4+,18.4+,21.4+,24.4+,27.4+,30.4+ <w <QAT4 <KSA3 <IRN2 <UAE2 <IRQ1 "
     "<UZB1 <JOR1 <IND1 <TJK1 <TKM1 <CHN3 <JPN3 <KOR2 <THA2 <AUS1 <PHI1 <VIE1 <MAS1 <SIN1 <HKG1 | KE4 s @18.8+ "
     "<g2.1 <b2.2x3 | KE2 @22.8+ | KE1 @25.8+ | KW4 s @19.2++ <g2.1 <b2.2x3 | KW2 @23.2++ | KW1 @26.2++ | K1 x "
     "@29.4++,6.5++ <w5 <w8",
     "W 2022 AFC Champions League, its qualifying play-offs and its group stage"},
    {ACL, 2022, NULL, "no edition starts in 2022/23"},
    {ACL, 2023, "K3/2 @15.8 b <UAE1 <BAN1 <UAE1 <JOR1 <UZB1 <OMA1 <HKG1 <IDN1 <HKG1 <VIE1 | K4/4 @22.8 b <KSA1 <w0.1 <IRN1 "
     "<w0.0 <QAT1 <w0.2 <QAT1 <UZB1 <KOR1 <w0.4 <JPN1 <w0.3 <CHN1 <THA1 <CHN1 <THA1 | G5/5x4 @18.9,2.10,23.10,6.11,27.11,4.12 <w <KSA3 <IRN3 <QAT2 <UZB2 <UAE1 <JOR1 <TJK1 "
     "<IRQ1 <TKM1 <IND1 <KOR3 <JPN3 <CHN2 <THA2 <HKG1 <VIE1 <PHI1 <MAS1 <AUS1 <SIN1 | K4/4 s @13.2+,20.2+ <g2.1 "
     "<b2.2x3 | K2/2 @4.3+,11.3+ | K1/1 @17.4+,24.4+ | K1 x @11.5+,25.5+",
     "W 2023-24 AFC Champions League, its qualifying play-offs and its group stage"},
    {ACL, 2024, "KW1 @6.8 b <IRN1 <UAE1 | K1/1 @13.8 b <QAT1 <w <CHN1 <THA1 | L3x4 @16.9,30.9,21.10,4.11,25.11,2.12,3.2+,17.2+ "
     "@E:17.9,1.10,22.10,5.11,26.11,3.12,11.2+,18.2+ <w <UAE2 <KSA3 <QAT2 <IRN2 <UZB1 <IRQ1 <JPN3 <KOR3 <CHN2 "
     "<THA1 <AUS1 <MAS1 | K4/4 t @3.3+,10.3+ <t2.8 | K4 x neu @25.4+ | K2 neu @29.4+ | K1 neu @3.5+",
     "W 2024-25 AFC Champions League Elite, its league stage and its knockout stage"},
    {ACL, 2025, "K1/1 @12.8 b <QAT1 <IRN1 <CHN1 <THA1 | L3x4 @15.9,29.9,20.10,3.11,24.11,22.12,9.2+,16.2+ "
     "@E:16.9,30.9,21.10,4.11,25.11,9.12,10.2+,17.2+ <w <KSA3 <UAE3 <QAT2 <IRN1 <UZB1 <IRQ1 <JPN3 <KOR3 <CHN2 "
     "<THA1 <AUS1 <MAS1 | KE4 t @3.3+,10.3+ <t1.8 | KW4 t @13.4+ <t1.8 | K4 x neu @16.4+ <w2 <w3 | K2 neu @20.4+ "
     "| K1 neu @25.4+",
     "W 2025-26 AFC Champions League Elite, its league stage"},
    /* The page gives 23 to 30 April for the quarter-finals and semi-finals. */
    {ACL, 2026, "K2/2 @11.8 b <UAE1 <KSA1 <UZB1 <JOR1 <KOR1 <JPN1 <AUS1 <VIE1 | L4x4 "
     "@14.9,12.10,26.10,2.11,23.11,7.12,8.2+,15.2+ @E:15.9,13.10,27.10,3.11,24.11,1.12,9.2+,16.2+ <w <KSA4 <UAE3 "
     "<QAT3 <IRN2 <UZB1 <IRQ1 <JPN4 <KOR3 <THA3 <CHN2 <AUS1 <MAS1 | K4/4 t @9.3+,16.3+ <t1.8 | K4 x neu @23.4+ | "
     "K2 neu @27.4+ | K1 neu @1.5+",
     "W 2026-27 AFC Champions League Elite, its league stage"},

    /* 2027-28 (0.8.3, r7-afc.md): the AFC slot allocation of 2027-28 and the entry regulations (edition 2026) give 13 direct
     * and 5 preliminary clubs in each region (West KSA 3+2, UAE 3+1, IRN 3, QAT 2, UZB 1+1, JOR 1, IRQ 0+1; East JPN 3+2,
     * KOR 3+1, THA 3, CHN 2, AUS 1+1, MAS 1, SGP 0+1). Seed 1 of each region (the first indirect club of the highest
     * association: KSA's fourth, JPN's fourth) has a bye to the league stage, so the row has 14 places in the league and
     * 4 in the preliminary stage; seed 2 hosts seed 5, seed 3 hosts seed 4 (art. 7.1 of 2026-27, inference for 2027-28).
     * The first and the last day are the page's; the other days are those of 2026-27 a day earlier (inference). */
    {ACL, 2027, "K2/2 @10.8 b <UAE1 <KSA1 <UZB1 <IRQ1 <KOR1 <JPN1 <AUS1 <SIN1 | L4x4 "
     "@13.9,11.10,25.10,1.11,22.11,6.12,7.2+,14.2+ @E:14.9,12.10,26.10,2.11,23.11,30.11,8.2+,15.2+ <w <KSA4 <UAE3 "
     "<IRN3 <QAT2 <UZB1 <JOR1 <JPN4 <KOR3 <THA3 <CHN2 <AUS1 <MAS1 | K4/4 t @7.3+,14.3+ <t1.8 | K4 x neu @21.4+ | "
     "K2 neu @25.4+ | K1 neu @29.4+",
     "W 2027-28 AFC Champions League Elite; AFC slot allocation 2027-28; AFC entry regulations (edition 2026)"},

    /* AFC Champions League Two. 2024-25 to 2026-27: the preliminary ties of the pages (no draw, the higher seed at home). */
    {AC2, 2024, "KW2 @14.8 b <IND1 <TKM1 <BHR1 <KUW1 | G4/4x4 @17.9,1.10,22.10,5.11,26.11,3.12 "
     "@E:18.9,2.10,23.10,6.11,27.11,4.12 <w <A2/1 <KSA1 <QAT1 <IRN1 <UAE1 <UZB1 <IRQ1 <JOR2 <TJK2 <IND1 <BHR1 "
     "<JPN1 <KOR1 <CHN1 <THA2 <AUS1 <MAS1 <VIE1 <HKG2 <PHI2 <SIN2 <IDN1 | K4/4 s @11.2+,18.2+ <g1.1 <g1.2 | K2/2 "
     "@4.3+,11.3+ | K1/1 @8.4+,15.4+ | K1 x neu @18.5+",
     "W 2024-25 AFC Champions League Two; the three losers of the Elite qualifying: W 2024-25 AFC Champions League Elite"},
    {AC2, 2025, "K2/1 @13.8 b <IND1 <OMA1 <TJK1 <TKM1 <IDN1 <PHI1 | G4/4x4 @16.9,30.9,21.10,4.11,25.11,23.12 "
     "@E:17.9,1.10,22.10,5.11,26.11,10.12 <w <A1/1 <KSA1 <UAE1 <QAT1 <IRN1 <UZB1 <IRQ1 <JOR2 <BHR2 <IND1 <TJK1 "
     "<TKM1 <JPN1 <KOR1 <CHN1 <THA2 <AUS1 <MAS1 <VIE2 <HKG2 <SIN2 <PHI1 | K4/4 s @10.2+,17.2+ <g1.1 <g1.2 | KE2 "
     "@4.3+,11.3+ | KE1 @8.4+,15.4+ | KW2 @19.4+ <w2 | KW1 @22.4+ | K1 x neu @16.5+ <w4 <w6",
     "W 2025-26 AFC Champions League Two"},
    {AC2, 2026, "KW2 @12.8 b <IND1 <KUW1 <TKM1 <IND1 | KE1 @31.8 b <IDN1 <PHI1 | G4/4x4 @15.9,13.10,27.10,3.11,24.11,8.12 "
     "@E:16.9,14.10,28.10,4.11,25.11,2.12 <w0 <w1 <A2/2 <KSA1 <UAE1 <QAT1 <IRN1 <UZB1 <IRQ1 <JOR1 <BHR2 <OMA2 "
     "<KUW1 <JPN1 <KOR1 <THA1 <CHN1 <AUS1 <MAS1 <VIE1 <SIN2 <HKG2 <CAM2 | K4/4 s @9.2+,16.2+ <g2.1 <g2.2 | KW2 "
     "@2.3+,16.3+ & KE2 @10.3+,17.3+ | K1/1 @6.4+,13.4+ | K1 x neu @15.5+",
     "W 2026-27 AFC Champions League Two"},
    /* 2027-28 (0.8.3, r7-afc.md decision 3, an inference to check when the AFC publishes the regulations of 2027-28): 16
     * clubs in each region. Direct places: one for each of the ten top associations of a region (West KSA UAE IRN QAT UZB
     * JOR IRQ BHR OMA KUW, East JPN KOR THA CHN AUS MAS SGP VIE CAM IDN) and 2 Elite losers. Preliminary clubs: West BHR
     * OMA KUW TKM TJK, East VIE CAM IDN HKG PHI; the top three seeds of each region have byes, seed 4 hosts seed 5. The
     * Challenge League's places are not in the game. The days are those of 2026-27 a year on (the same weekday). */
    {AC2, 2027, "KW1 @11.8 b <TKM1 <TJK1 | KE1 @30.8 b <HKG1 <PHI1 | G4/4x4 @14.9,12.10,26.10,2.11,23.11,7.12 "
     "@E:15.9,13.10,27.10,3.11,24.11,1.12 <w0 <w1 <A2/2 <KSA1 <UAE1 <IRN1 <QAT1 <UZB1 <JOR1 <IRQ1 <BHR2 <OMA2 <KUW2 "
     "<JPN1 <KOR1 <THA1 <CHN1 <AUS1 <MAS1 <SIN1 <VIE2 <CAM2 <IDN2 | K4/4 s @8.2+,15.2+ <g2.1 <g2.2 | KW2 @29.2+,14.3+ "
     "& KE2 @8.3+,15.3+ | K1/1 @4.4+,11.4+ | K1 x neu @13.5+",
     "AFC slot allocation 2027-28; AFC entry regulations (edition 2026); W AFC Champions League Two"},

    /* Copa Sudamericana (edition year). 0.8.3 (F421, docs/research/rules-0.8.3/r7-conmebol.md S1 to S3, the real ties in
     * r7-conmebol-ties.tsv): 2002 to 2008 play the fixed bracket from the first round after the sections, each tie with
     * its real first-leg host. 2002 and 2004: quarter-final seeds by section, 1 v 2, 3 v 4, 5 v 6, 7 v 8, the higher number
     * at home first. 2003 and 2007: the brackets of the regulations, the first named at home first. 2005 to 2007: four
     * round of 16 ties Argentina v Brazil, two with each at home first, and the others among themselves; the labels were
     * drawn, so the pairs inside each group are drawn too (decision D2). 2008: first-stage winners and the holder's tie
     * against Argentina and Brazil, the quarter-final labels drawn. 2007 and 2008: two clubs of one nation (2008: or of
     * CONCACAF) in the semi-finals meet there. */
    {SUD, 2002, "K5 b @28.8,6.9 <VEN2 <ECU2 <PER2 <BOL2 <PAR2 | "
     "K8 b @11.9,18.9 <ARG4 <URU2 <CHI2 <COL2 <w0.1 <w0.2 <w0.3 <w0.4 <w0.0 <ARG1 | "
     "K4 b @1.10,22.10 <w1.1 <w1.0 <w1.6 <w1.7 <w1.5 <w1.2 <w1.4 <w1.3 | K2 b @5.11,13.11 <w2.1 <w2.0 <w2.3 <w2.2 | "
     "K1 b @27.11,11.12 <w3.1 <w3.0", "W 2002 Copa Sudamericana; R sudamcup02 (dates)"},
    {SUD, 2003, "K1 b @31.7,5.8 <VEN2 | G4x3 m1 @13.8,27.8,3.9 <BRA12 & "
     "K10 b @12.8,28.8 <ARG4 <CHI2 <PER2 <COL2 <ECU2 <PAR2 <URU2 <BOL2 <w0.0 <ARG1 | "
     "K8 b @17.9,1.10 <w1.0 <ARG1 <w1.1 <ARG1 <g1.1 <w1.9 <w1.8 <w1.2 <w1.3 <w1.4 <w1.5 <w1.6 <w1.7 | "
     "K4 b @22.10,5.11 <w2.0 <w2.7 <w2.1 <w2.6 <w2.2 <w2.5 <w2.4 <w2.3 | K2 b @26.11,3.12 <w3.0 <w3.3 <w3.1 <w3.2 | "
     "K1 b @10.12,19.12 <w4.0 <w4.1", "W 2003 Copa Sudamericana; R sudamcup03 (dates)"},
    {SUD, 2004, "K1 b @12.8,17.8 <VEN2 | "
     "K14 b @25.8,4.9 <ARG4 <BRA8 <w0.0 <PER1 <ECU2 <CHI2 <BOL2 <COL2 <PER2 <PAR2 <URU2 | "
     "K6 b @15.9,22.9 <w1.0 <ARG1 <w1.1 <ARG1 <w1.2 <BRA1 <w1.3 <BRA1 <w1.4 <BRA1 <w1.5 <BRA1 | "
     "K6 b @10.10,20.10 <w2.2 <w2.3 <w2.4 <w2.5 <w1.6 <w1.7 <w1.8 <w1.9 <w1.10 <w1.11 <w1.12 <w1.13 | "
     "K4 b @3.11,10.11 <w3.0 <w3.4 <w2.0 <w3.5 <w2.1 <w3.3 <w3.2 <w3.1 | K2 b @24.11,1.12 <w4.1 <w4.0 <w4.3 <w4.2 | "
     "K1 b @8.12,17.12 <w5.1 <w5.0",
     "W 2004 Copa Sudamericana; R sudamcup04 (dates)"},
    {SUD, 2005, "K8 b @11.8,25.8 <CHI2 <PER2 <BOL2 <ECU2 <PAR2 <URU2 <COL2 <VEN2 & K6 b @10.8,25.8 <ARG4 <BRA8 | "
     "K4 b @30.8,7.9 <w0.0 <w0.1 <w0.2 <w0.3 <w0.4 <w0.5 <w0.6 <w0.7 | "
     "K2 s @14.9,28.9 <w0.8 <ARG1 <w0.10 <w0.11 & K2 s @14.9,28.9 <w0.12 <w0.13 <w0.9 <ARG1 & "
     "K4 @14.9,28.9 <w1 <H1 <MEX2 <USA1 | K4 b @19.10,9.11 <w2.0 <w2.4 <w2.1 <w2.5 <w2.2 <w2.6 <w2.7 <w2.3 | "
     "K2 b @24.11,1.12 <w3.3 <w3.1 <w3.2 <w3.0 | K1 b @6.12,18.12 <w4.0 <w4.1", "W 2005 Copa Sudamericana; R sudamcup05 (dates and the second phase)"},
    {SUD, 2006, "K8 b @24.8,31.8 <CHI2 <PER2 <BOL2 <ECU2 <PAR2 <URU2 <COL2 <VEN2 | "
     "K4 b @12.9,19.9 <w0 & K6 b @7.9,14.9 <ARG4 <BRA8 | K2 s @26.9,10.10 <w1.6 <w1.7 <w1.4 <ARG1 & "
     "K2 s @26.9,10.10 <w1.5 <ARG1 <w1.8 <w1.9 & K4 @26.9,10.10 <w1.0 <w1.1 <w1.2 <w1.3 <H1 <MEX2 <CRC1 | "
     "K4 b @19.10,26.10 <w2.4 <w2.0 <w2.2 <w2.5 <w2.6 <w2.3 <w2.1 <w2.7 | K2 b @15.11,22.11 <w3.0 <w3.1 <w3.2 <w3.3 | "
     "K1 b @30.11,13.12 <w4.0 <w4.1", "W 2006 Copa Sudamericana; R sudamcup06 (dates)"},
    {SUD, 2007, "K8 b @2.8,9.8 <CHI1 <BOL2 <CHI1 <ECU1 <VEN2 <ECU1 <COL1 <PER2 <COL1 <URU1 <PAR2 <URU1 | "
     "K4 b @4.9,11.9 <w0 & K6 b @16.8,22.8 <ARG4 <BRA8 | K2 s @19.9,26.9 <w1.6 <w1.7 <w1.4 <ARG1 & "
     "K2 s @19.9,26.9 <w1.5 <ARG1 <w1.8 <w1.9 & K4 @19.9,26.9 <w1.0 <w1.1 <w1.2 <w1.3 <MEX3 <USA1 | "
     "K4 b @10.10,24.10 <w2.7 <w2.0 <w2.1 <w2.6 <w2.5 <w2.2 <w2.3 <w2.4 | K2 b own @7.11,13.11 <w3.0 <w3.3 <w3.1 <w3.2 | "
     "K1 b @30.11,5.12 <w4.0 <w4.1", "W 2007 Copa Sudamericana; R sudamcup07 (dates)"},
    {SUD, 2008, "K4 b @31.7,7.8 <URU1 <CHI1 <VEN1 <COL1 <PER1 <ECU1 <PAR1 <BOL1 | "
     "K7 b @13.8,28.8 <ARG4 <H1 <HON1 <BRA8 & K7 n @13.8,28.8 <w0 <URU1 <PAR1 <ECU1 <BOL1 <COL1 <CHI1 <PER1 <VEN1 <MEX2 | "
     "K8 D @24.9,1.10 <w1.2 <w1.7 <w1.8 <w1.9 <w1.10 <w1.11 <w1.12 <w1.13 <w1.0 <w1.1 <ARG2 <w1.3 <w1.4 <w1.5 <w1.6 | "
     "K4 mix @22.10,5.11 | K2 b ownc @12.11,19.11 <w3.0 <w3.3 <w3.1 <w3.2 | K1 @26.11,3.12",
     "W 2008 Copa Sudamericana; R sudamcup08 (dates)"},
    {SUD, 2009, "K7 b @12.8,26.8 <ARG6 <BRA8 & K8 n @12.8,26.8 <BOL2 <CHI2 <COL2 <ECU2 <PAR2 <PER2 <URU2 <VEN2 | K8 v "
     "@23.9,30.9 <H1 <w0 | K4 T1 @21.10,4.11 | K2 T1 @11.11,18.11 | K1 T1 @25.11,2.12",
     "W 2009 Copa Sudamericana; R sudamcup09 (dates)"},
    {SUD, 2010, "K4 n @4.8,10.8 <CHI2 <BOL2 <URU2 <PAR2 & K4 n @4.8,10.8 <ECU2 <PER2 <VEN2 <COL2 | K7 b @26.8,9.9 <ARG6 "
     "<BRA8 & K8 n @26.8,9.9 <w0 <BOL1 <CHI1 <COL1 <ECU1 <PAR1 <PER1 <URU1 <VEN1 | K8 v @29.9,12.10 <H1 <w1 | K4 "
     "T2 @27.10,11.11 | K2 T2 own @17.11,25.11 | K1 T2 @1.12,8.12",
     "W 2010 Copa Sudamericana; R sudamcup2010 (dates)"},
    {SUD, 2011, "K4 n @10.8,17.8 <CHI2 <BOL2 <URU2 <PAR2 & K4 n @10.8,17.8 <ECU2 <PER2 <VEN2 <COL2 | K7 b @31.8,14.9 <ARG6 "
     "<BRA8 & K8 n @31.8,14.9 <w0 <BOL1 <CHI1 <COL1 <ECU1 <PAR1 <PER1 <URU1 <VEN1 | K8 v @28.9,12.10 <H1 <w1 | K4 "
     "T2 @2.11,9.11 | K2 T2 own @23.11,30.11 | K1 T2 @8.12,14.12", "W 2011 Copa Sudamericana"},
    {SUD, 2012, "K8 n @25.7,8.8 <CHI4 <BOL4 <URU4 <PAR4 & K8 n @25.7,8.8 <ECU4 <PER4 <VEN4 <COL4 | K7 b @15.8,29.8 <ARG6 "
     "<BRA8 & K8 n @15.8,29.8 <w0 | K8 V @26.9,24.10 <H1 <w1 | K4 T2 @31.10,7.11 | K2 T2 own @21.11,28.11 | K1 T2 "
     "@5.12,12.12", "W 2012 Copa Sudamericana"},
    {SUD, 2013, "K8 n @31.7,7.8 <CHI4 <BOL4 <URU4 <PAR4 & K8 n @31.7,7.8 <ECU4 <PER4 <VEN4 <COL4 | K7 b @14.8,28.8 <ARG6 "
     "<BRA8 & K8 n @14.8,28.8 <w0 | K8 V @18.9,25.9 <H1 <w1 | K4 T2 @30.10,6.11 | K2 T2 own @20.11,27.11 | K1 T2 "
     "@4.12,11.12", "W 2013 Copa Sudamericana"},
    {SUD, 2014, "K8 n @20.8,27.8 <CHI4 <BOL4 <URU4 <PAR4 & K8 n @20.8,27.8 <ECU4 <PER4 <VEN4 <COL4 | K7 b @3.9,17.9 <ARG6 "
     "<BRA8 & K8 n @3.9,17.9 <w0 | K8 V @1.10,15.10 <w1.7 <w1.8 <w1.9 <w1.10 <w1.11 <w1.12 <w1.13 <w1.14 <H1 "
     "<w1.0 <w1.1 <w1.2 <w1.3 <w1.4 <w1.5 <w1.6 | K4 T2 @29.10,5.11 | K2 T2 own @19.11,26.11 | K1 T2 @3.12,10.12", "W 2014 Copa Sudamericana"},
    {SUD, 2015, "K8 n @12.8,19.8 <CHI4 <BOL4 <URU4 <PAR4 & K8 n @12.8,19.8 <ECU4 <PER4 <VEN4 <COL4 | K7 b @26.8,16.9 <ARG6 "
     "<BRA8 & K8 n @26.8,16.9 <w0 | K8 e @23.9,30.9 <w1 <H1 | K4 T2 @21.10,28.10 | K2 T2 own @4.11,25.11 | K1 T2 "
     "@2.12,9.12", "W 2015 Copa Sudamericana"},
    {SUD, 2016, "K8 n @10.8,17.8 <CHI4 <BOL4 <URU4 <PAR4 & K8 n @10.8,17.8 <ECU4 <PER4 <VEN4 <COL4 | K7 b @24.8,14.9 <ARG6 "
     "<BRA8 & K8 n @24.8,14.9 <w0 | K8 e @21.9,28.9 <w1 <H1 | K4 T2 @19.10,26.10 | K2 T2 @2.11,23.11 | K1 T2 "
     "@30.11,7.12", "W 2016 Copa Sudamericana (the final's planned days)"},
    {SUD, 2017, "K22 n @28.2,9.5 <ARG6 <BRA6 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | K16 s res mix @27.6,25.7 <X8 "
     "<Q2 <w0 | K8 t @22.8,12.9 | K4 T2 @24.10,31.10 | K2 T2 @21.11,28.11 | K1 T2 @6.12,13.12",
     "W 2017 Copa Sudamericana"},
    {SUD, 2018, "K22 n @13.2,6.3 <ARG6 <BRA6 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | K16 s res mix @17.7,31.7 <X8 "
     "<Q2 <w0 | K8 t @21.8,18.9 | K4 T2 @23.10,30.10 | K2 T2 @7.11,28.11 | K1 T2 @5.12,12.12",
     "W 2018 Copa Sudamericana"},
    {SUD, 2019, "K22 n @5.2,19.2 <ARG6 <BRA6 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | K16 s res mix @21.5,28.5 <X8 "
     "<Q2 <w0 | K8 t @23.7,30.7 | K4 T2 @20.8,27.8 | K2 T2 @18.9,25.9 | K1 T2 neu @9.11",
     "W 2019 Copa Sudamericana"},
    {SUD, 2020, "K22 n @4.2,18.2 <ARG6 <BRA6 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | K16 s res mix @19.5,26.5 <X8 "
     "<Q2 <w0 | K8 t @21.7,28.7 | K4 T2 @18.8,25.8 | K2 T2 @22.9,29.9 | K1 T2 neu @7.11",
     "W 2020 Copa Sudamericana (the original days, Q277)"},
    {SUD, 2021, "K16 N @16.3,6.4 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @20.4,27.4,4.5,11.5,18.5,25.5 <w0 "
     "<ARG6 <BRA6 <Q4 | K8 s res mix @13.7,20.7 <g1.1 <X8 | K4 T2 @10.8,17.8 | K2 T2 @22.9,29.9 | K1 T2 neu "
     "@20.11", "W 2021 Copa Sudamericana"},
    {SUD, 2022, "K16 N @8.3,15.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @5.4,12.4,26.4,3.5,17.5,24.5 <w0 "
     "<ARG6 <BRA6 <Q4 | K8 s res mix @28.6,5.7 <g1.1 <X8 | K4 T2 @2.8,9.8 | K2 T2 @31.8,7.9 | K1 T2 neu @1.10", "W 2022 Copa Sudamericana"},
    {SUD, 2023, "K16 N @7.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @4.4,18.4,2.5,23.5,6.6,27.6 <w0 <ARG6 "
     "<BRA6 <Q4 | K8 d @11.7,18.7 <g1.2 <X8 | K8 s res mix @1.8,8.8 <g1.1 <w2 | K4 T3 @22.8,29.8 | K2 T3 "
     "@26.9,3.10 | K1 T3 neu @28.10", "W 2023 Copa Sudamericana"},
    {SUD, 2024, "K16 N @5.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @2.4,9.4,23.4,7.5,14.5,28.5 <w0 <ARG6 "
     "<BRA6 <Q4 | K8 d @16.7,23.7 <g1.2 <X8 | K8 s res mix @13.8,20.8 <g1.1 <w2 | K4 T3 @17.9,24.9 | K2 T3 "
     "@23.10,30.10 | K1 T3 neu @23.11", "W 2024 Copa Sudamericana"},
    {SUD, 2025, "K16 N @4.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @1.4,8.4,22.4,6.5,13.5,27.5 <w0 <ARG6 "
     "<BRA6 <Q4 | K8 d @15.7,22.7 <g1.2 <X8 | K8 s res mix @12.8,19.8 <g1.1 <w2 | K4 T3 @16.9,23.9 | K2 T3 "
     "@21.10,28.10 | K1 T3 neu @22.11", "W 2025 Copa Sudamericana"},
    {SUD, 2026, "K16 N @3.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @7.4,14.4,28.4,5.5,19.5,26.5 <w0 <ARG6 "
     "<BRA6 <Q4 | K8 d @21.7,28.7 <g1.2 <X8 | K8 s res mix @11.8,18.8 <g1.1 <w2 | K4 T3 @8.9,15.9 | K2 T3 "
     "@13.10,20.10 | K1 T3 neu @21.11", "W 2026 Copa Sudamericana"},
    {SUD, 2027, "K16 N @2.3,9.3 <BOL4 <CHI4 <COL4 <ECU4 <PAR4 <PER4 <URU4 <VEN4 | G8x4 @6.4,13.4,27.4,4.5,18.5,25.5 <w0 "
     "<ARG6 <BRA6 <Q4 | K8 d @20.7,27.7 <g1.2 <X8 | K8 s res mix @10.8,17.8 <g1.1 <w2 | K4 T3 @7.9,14.9 | K2 T3 "
     "@12.10,19.10 | K1 T3 neu @20.11", "W 2027 Copa Sudamericana"},

    /* Copa Libertadores qualifying (C26). The row of 2002 is the Pre-Libertadores of October and November 2002, whose
     * first two clubs play the 2003 edition (seven seasons of other clubs enter the groups directly). */
    {LQ, 2002, "G1x4 @22.10,29.10,6.11,12.11,19.11,28.11 <MEX2 <VEN2", "W 2003 Copa Libertadores (Pre-Libertadores)"},
    {LQ, 2003, NULL, "no qualifying in 2004 (W 2004 Copa Libertadores)"},
    {LQ, 2005, "K6 n @1.2,8.2 <f", "R copa05"},
    {LQ, 2006, "K6 n @25.1,1.2 <f", "W 2006 Copa Libertadores; R copa06"},
    {LQ, 2007, "K6 n @30.1,6.2 <f", "R copa07"},
    {LQ, 2008, "K6 n @30.1,6.2 <f", "W 2008 Copa Libertadores; R copa08"},
    {LQ, 2009, "K6 n @28.1,4.2 <f", "W 2009 Copa Libertadores; R copa09"},
    {LQ, 2010, "K6 n @26.1,2.2 <f", "W 2010 Copa Libertadores"},
    {LQ, 2011, "K6 n @26.1,2.2 <f", "W 2011 Copa Libertadores"},
    {LQ, 2012, "K6 n @25.1,1.2 <f", "W 2012 Copa Libertadores"},
    {LQ, 2013, "K6 n @23.1,30.1 <f", "W 2013 Copa Libertadores"},
    {LQ, 2014, "K6 n @29.1,5.2 <f", "W 2014 Copa Libertadores"},
    {LQ, 2015, "K6 n @4.2,11.2 <f", "W 2015 Copa Libertadores"},
    {LQ, 2016, "K6 n @3.2,10.2 <f", "W 2016 Copa Libertadores"},
#define STAGES(a, b, c, d, e, f)                                                                                      \
    "K3 n @" a "," b " <BOL1 <ECU1 <PAR1 <PER1 <URU1 <VEN1 | K8 n @" c "," d " <w0 <f | K4 @" e "," f
    {LQ, 2017, STAGES("23.1", "27.1", "31.1", "7.2", "14.2", "21.2"), "W 2017 Copa Libertadores"},
    {LQ, 2018, STAGES("22.1", "26.1", "30.1", "6.2", "13.2", "20.2"), "W 2018 Copa Libertadores"},
    {LQ, 2019, STAGES("22.1", "29.1", "5.2", "12.2", "19.2", "26.2"), "W 2019 Copa Libertadores"},
    {LQ, 2020, STAGES("21.1", "28.1", "4.2", "11.2", "18.2", "25.2"), "W 2020 Copa Libertadores"},
    {LQ, 2021, STAGES("23.2", "2.3", "9.3", "16.3", "6.4", "13.4"), "W 2021 Copa Libertadores"},
    {LQ, 2022, STAGES("8.2", "15.2", "22.2", "1.3", "8.3", "15.3"), "W 2022 Copa Libertadores"},
    {LQ, 2023, STAGES("7.2", "14.2", "21.2", "28.2", "8.3", "15.3"), "W 2023 Copa Libertadores"},
    {LQ, 2024, STAGES("6.2", "13.2", "20.2", "27.2", "5.3", "12.3"), "W 2024 Copa Libertadores"},
    {LQ, 2025, STAGES("4.2", "11.2", "18.2", "25.2", "4.3", "11.3"), "W 2025 Copa Libertadores"},
    {LQ, 2026, STAGES("3.2", "10.2", "17.2", "24.2", "3.3", "10.3"), "W 2026 Copa Libertadores"},
    {LQ, 2027, STAGES("2.2", "9.2", "16.2", "23.2", "2.3", "9.3"), "W 2027 Copa Libertadores"},
};
const int season_chain_row_count = (int)(sizeof season_chain_rows / sizeof season_chain_rows[0]);

/* The days of the Copa Libertadores: the six group days, then the two legs of the round of 16, quarter-finals,
 * semi-finals and final (one leg from 2019). Before 2005 the original's days stay. */
const SeasonLiberDates season_liber_rows[] = {
    {2005, "16.2,23.2,16.3,13.4,20.4,11.5 18.5,25.5 1.6,15.6 22.6,29.6 6.7,14.7", "R copa05"},
    {2006, "15.2,22.2,15.3,22.3,11.4,19.4 26.4,3.5 10.5,19.7 26.7,2.8 9.8,16.8", "R copa06"},
    {2007, "14.2,21.2,14.3,21.3,11.4,25.4 2.5,9.5 16.5,23.5 30.5,6.6 13.6,20.6", "R copa07"},
    {2008, "13.2,20.2,27.2,12.3,26.3,16.4 30.4,7.5 14.5,21.5 27.5,3.6 25.6,2.7", "R copa08"},
    {2009, "11.2,18.2,11.3,18.3,15.4,22.4 6.5,13.5 27.5,17.6 24.6,2.7 8.7,15.7", "R copa09"},
    {2010, "10.2,24.2,10.3,17.3,31.3,21.4 27.4,4.5 12.5,20.5 28.7,4.8 11.8,18.8", "W 2010 Copa Libertadores; R copa2010"},
    {2011, "9.2,23.2,9.3,23.3,6.4,20.4 27.4,4.5 11.5,18.5 25.5,1.6 15.6,22.6", "W 2011 Copa Libertadores"},
    {2012, "8.2,22.2,14.3,28.3,11.4,18.4 2.5,9.5 16.5,23.5 13.6,20.6 27.6,4.7", "W 2012 Copa Libertadores"},
    {2013, "13.2,27.2,13.3,3.4,10.4,17.4 1.5,15.5 22.5,29.5 3.7,10.7 17.7,24.7", "W 2013 Copa Libertadores"},
    {2014, "12.2,26.2,12.3,26.3,2.4,9.4 16.4,23.4 7.5,14.5 23.7,30.7 6.8,13.8", "W 2014 Copa Libertadores"},
    {2015, "18.2,4.3,18.3,1.4,15.4,22.4 6.5,13.5 20.5,27.5 15.7,22.7 29.7,5.8", "W 2015 Copa Libertadores"},
    {2016, "17.2,2.3,16.3,6.4,13.4,20.4 27.4,4.5 11.5,18.5 6.7,13.7 20.7,27.7", "W 2016 Copa Libertadores"},
    {2017, "7.3,14.3,11.4,18.4,25.4,2.5 4.7,8.8 12.9,19.9 24.10,31.10 22.11,29.11", "W 2017 Copa Libertadores"},
    {2018, "27.2,13.3,3.4,17.4,24.4,1.5 7.8,28.8 18.9,2.10 23.10,30.10 11.11,9.12", "W 2018 Copa Libertadores"},
    {2019, "5.3,12.3,2.4,9.4,23.4,7.5 23.7,30.7 20.8,27.8 1.10,22.10 23.11", "W 2019 Copa Libertadores"},
    {2020, "3.3,10.3,17.3,7.4,21.4,5.5 21.7,28.7 18.8,25.8 22.9,29.9 21.11",
     "W 2020 Copa Libertadores (the original days, Q277)"},
    {2021, "20.4,27.4,4.5,11.5,18.5,25.5 13.7,20.7 10.8,17.8 21.9,28.9 27.11", "W 2021 Copa Libertadores"},
    {2022, "5.4,12.4,26.4,3.5,17.5,24.5 28.6,5.7 2.8,9.8 30.8,6.9 29.10", "W 2022 Copa Libertadores"},
    {2023, "4.4,18.4,2.5,23.5,6.6,27.6 1.8,8.8 22.8,29.8 27.9,4.10 4.11", "W 2023 Copa Libertadores"},
    {2024, "2.4,9.4,23.4,7.5,14.5,28.5 13.8,20.8 17.9,24.9 22.10,29.10 30.11", "W 2024 Copa Libertadores"},
    {2025, "1.4,8.4,22.4,6.5,13.5,27.5 12.8,19.8 16.9,23.9 21.10,28.10 29.11", "W 2025 Copa Libertadores"},
    {2026, "7.4,14.4,28.4,5.5,19.5,26.5 11.8,18.8 8.9,15.9 14.10,21.10 28.11", "W 2026 Copa Libertadores"},
    {2027, "6.4,13.4,27.4,4.5,18.5,25.5 10.8,17.8 7.9,14.9 12.10,19.10 27.11", "W 2027 Copa Libertadores"},
};
const int season_liber_row_count = (int)(sizeof season_liber_rows / sizeof season_liber_rows[0]);

/* The level rules. AFC Champions League: two legs with away goals, extra time and penalties (W 2005, 2006 and 2007 AFC
 * Champions League), no away goals from 2023/24 (W 2023-24 AFC Champions League knockout stage); a single match with
 * extra time and penalties (W 2021 and 2022 knockout stages). ACL Two: as the Champions League from 2023/24.
 * Copa Sudamericana: two legs straight to penalties; no away goals to 2004 (R sudamcup03 and sudamcup04, ties of 2-2
 * and 1-1 in which the away goals differ went to penalties), away goals from 2005 to 2021 and none from 2022 (W 2022
 * Copa Sudamericana). The final of two legs: as the ties to 2007 (R sudamcup07, won on away goals), extra time and no
 * away goals from 2008 (R sudamcup08; W 2010 to 2015); the final of one match with extra time (W 2021 final stages).
 * A first-stage tie of one match (2023 to 2026): penalties, as the two-legged ties (the page does not say).
 * Libertadores qualifying: away goals and penalties (W 2017 Copa Libertadores qualifying stages), no away goals from
 * 2022 (W 2022 Copa Libertadores qualifying stages). */
int season_chain_level(const char *file, int from, int legs, int final)
{
    int south = !strcmp(file, SUD) || !strcmp(file, LQ);
    /* Slice 28: extra time, and away goals over two legs, but for the steps with pen and nag (the pages of the rows). */
    if (!strcmp(file, CC) || !strcmp(file, OFC) || !strcmp(file, GQ) || !strcmp(file, OQ) || !strcmp(file, AQ) || !strcmp(file, SQ))
        return 1 | 2;
    if (!south) return legs == 2 ? 1 | 2 | (from >= 2023 ? 4 : 0) : 1 | 2;
    if (legs == 1) return final ? 1 | 2 : 1;
    if (final && from >= 2008) return 1 | 2 | 4;
    return 1 | (from <= 2004 || from >= 2022 ? 4 : 0);
}
