"""The fixed years of the player set-up of a new game, database_player_initialisation 0x535a80 (state audit H6b,
src/recomp_rt/win/season_dates.c has the rule). The original's years suit a game that starts in 2001. In a game of a
later season each one moves by the years of that season, so the set-up gives the ages, contract ends and dates
joined that it gives in a 2001 start. Nothing moves in a 2001 start, so the base game is the original's.

rt_setup_year adds the start year less 2001 (the ages and the contract ends):
    0x536877 push 1967, 0x53687e push 1980: the year of a new date of birth of a player without a year of birth +0x18
        (the age from +0x10 under 14 or over 50, 0x53684b to 0x536853; 1967 when +0x69 is set)
    0x537c83 cmp ax, 1967: the non-player pass (ages 29 to 75, 0x537c71) keeps a year of birth +0x18 before 1967...
    0x537c9f add eax, 1940: ...else the year is 1940 + random(26) (0x537c92 to 0x537c9f)
    0x535d81 cmp ax, 1999 and 0x535d87 cmp ax, 2010: a contract end +0x48 outside 1999 to 2010 becomes empty
        (31, 1900 at 0x535d8d), which the contract set-up 0x4c7560 replaces with a random end
    0x535df0 cmp ax, 1999 and 0x535df6 cmp ax, 2010: the same for the national contract end +0x33
rt_setup_joined_year adds the shift of the data's dates joined (season_dates.c; the dates joined of a database are
data, so its marker year moves with them):
    0x535c58 cmp ax, 1970: a date joined +0x40 before 1970 is set to 1 January 1996 (0x535c63 to 0x535c70, with a club)
    0x535c65 push 1996
    0x535c96 cmp ax, 1996: a date joined 1 January 1996 becomes a random day of the last two years (0x535cd1 to 0x535cfc)
The years 1900 at 0x53685d and 0x537c7d mark no year of birth and stay.
"""

PATCHES = {
    0x536877: (0x7AF, "rt_setup_year(0x7afu)"),
    0x53687E: (0x7BC, "rt_setup_year(0x7bcu)"),
    0x537C83: (0x7AF, "rt_setup_year(0x7afu)"),
    0x537C9F: (0x794, "rt_setup_year(0x794u)"),
    0x535D81: (0x7CF, "rt_setup_year(0x7cfu)"),
    0x535D87: (0x7DA, "rt_setup_year(0x7dau)"),
    0x535DF0: (0x7CF, "rt_setup_year(0x7cfu)"),
    0x535DF6: (0x7DA, "rt_setup_year(0x7dau)"),
    0x535C58: (0x7B2, "rt_setup_joined_year(0x7b2u)"),
    0x535C65: (0x7CC, "rt_setup_joined_year(0x7ccu)"),
    0x535C96: (0x7CC, "rt_setup_joined_year(0x7ccu)"),
}
