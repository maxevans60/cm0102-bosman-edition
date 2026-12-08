# R7: issues 192 and 193, what the game plays and what is still open (0.8.3 research)

Head checked: `claude/release-0.8.2` (ce1eb148d). Research files of this part, all in this folder:

| Part | Items | Files |
|---|---|---|
| usa-aus-finals | P72 MLS Cup play-offs, P73 A-League finals | `r7-usa-aus-finals.tsv`, `.check.tsv`, `.md` |
| aus-cup | O04 Australia Cup | `r7-aus-cup.tsv`, `.check.tsv`, `.md`, `r7-aus-cup-entrants.tsv` |
| afc | C24 AFC Champions League and Elite, C25 ACL Two | `r7-afc.tsv`, `.check.tsv`, `.md`, `r7-afc-ties.tsv` |
| conmebol | C26 Libertadores qualifying, C27 Sudamericana, C28 Recopa | `r7-conmebol.tsv`, `.check.tsv`, `.md`, `r7-conmebol-ties.tsv` |
| intl | C29 to C36, O31 | `r7-intl.tsv`, `.check.tsv`, `.md` |

Each `.md` has the build list ("Where the game differs") and the decisions for Max. The rows keep the ids of
`docs/research/rules-0.6.0/` and replace those rows when the build round merges them.

## Errors in the issue tables

Both issues copy the 0.7.3 audit (items P72, P73, O04, C24 to C36, O31). 0.7.4 and 0.8.0 built nearly all of them.
The column "The game now" is wrong in these rows:

| Issue | Row | Issue says | The game plays (0.8.2) | Where |
|---|---|---|---|---|
| 192 | MLS Cup play-off series | two legs on aggregate | 2002 points series, 2023 to 2026 wild card and best-of-three round one, fixed bracket | `season_mls_plan.c` (0.7.4 slice 19) |
| 192 | A-League finals series | League_Stage of the top six, then a grand final | the real plan of each season: Page four, double chance, elimination finals, two-leg semi-finals | `season_aus_finals.c`, `fin_plan_aus` |
| 192 | Australia Cup | not in the game | the cup from 2014, preliminary rounds, round of 32 by name | `season_new_cups.c` (slices 26, 26b) |
| 193 | AFC Champions League | the original form | the chain of each edition, ACL Elite league stage | `season_club_chain_rows.c`, `season_acl_groups.c` (27b, i1) |
| 193 | ACL Two | knockout of the table count | group stage then knockout | same |
| 193 | Libertadores qualifying | no qualifying | qualifying from 2003 (Pre-Libertadores), 2005 to 2016, three stages from 2017 | `season_club_cups.c` |
| 193 | Copa Sudamericana | knockout of the table count | real rounds by edition, brackets from 2009 | `season_club_chain_rows.c` |
| 193 | Recopa | two legs as a knockout | the points rule, read as aggregate with no away goals and no extra time | flags in `season_club_cups.c` |
| 193 | CONCACAF Champions Cup | one match a round, knockout in group seasons | two legs, groups 2008/09 to 2016/17, real days | `season_con_champ.c` (slice 28) |
| 193 | Oceania, Nations League A, Gold Cup, Asian Cup of 16, Copa América 2020, OFC Nations Cup | original or nearer forms | built in slices 28 to 29c | `2026-12-02-concacaf-ofc.md`, `2026-12-02-nations-finals.md` |
| 193 | Nations League play-outs, play-offs, quarter-finals | not played | played | slice 29 |
| 193 | Calendar moves | each league keeps its class calendar | built (O31, S06, X25; Ireland since 0.7.2) | slice 22 |
| 193 | Africa Cup and Asian Cup qualifying | no qualifying | qualifying built; Asia's joint rounds of 2019, 2023 and 2027 are partial (X98) | slice 29c |

Other errors: `2026-12-01-format-items.tsv` still marks C24 to C27, C36 and O04 as `open`, though 27b, i1 and 26b
built them. P72's season range in the item list stops at 2025/26, the issue says 2026/27.

## What is really open (the build list of 0.8.3)

The detail is in each part's `.md`. In short:
- MLS: the 2002 sudden death is 10 minutes in real life (the engine plays 30). 2027 sprint and 2027-28 hosts not yet known.
- A-League: the 2007/08 grand final was at a neutral ground (Sydney Football Stadium).
- Australia Cup: the draw rules of 2014 to 2019 (fixed pots) and 2021 (zones), the home rule (federation club at
  home against an A-League club, New Zealand clubs always away), the A-League play-off pairs, five dates, the 2026
  Victorian play-off (two random Victorian round 7 winners).
- AFC: the real qualifying brackets and home sides 2014 to 2026-27 (higher-ranked association at home), the
  2026-27 preliminary rule (seed 1 bye, 2 v 5, 3 v 4), the 2010 to 2013 quarter-final protection (only when a nation
  has exactly two clubs; the game bars all), the ACL Elite 2027-28 allocation (now settled: 13 direct and 5
  preliminary a region), the Japanese places of 2026-27.
- CONMEBOL: the fixed brackets of the Sudamericana 2002 to 2008, the Libertadores 2004 (9 groups and two play-offs),
  Recopa away goals (2005 to 2007) and extra time (from 2010).
- International: the 2027 Gold Cup in its new form (2 groups of 8, announced 5 November 2026), the 2026 Nations
  League C/D ties in a 2025 start, the Asian Cup joint qualifying rounds, the 2004 OFC qualifying hosts.
