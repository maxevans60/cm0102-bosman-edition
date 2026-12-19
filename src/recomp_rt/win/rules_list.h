/* The rule options (0.8.0 slice 5): one line for each, in the order of the Rules tab.
 *
 * X(NAME, id, heading, key, values, first, label, desc)
 *   NAME     RULE_<NAME> (rules.h) and OPT_RULE_<NAME> (options.h)
 *   id       the byte of the save part (rules.c), 0 to 127. Fixed for ever: never change or use an id again.
 *            24 is reserved: the row of a loan protection, which the original does not have.
 *            126 is reserved: a mark with no row (RULE_MARK_STYLE_REFILL, rules.h).
 *   heading  an index into the headings of rules.c
 *   key      the line of settings.txt, the default of a new game
 *   values   "off|on", or the words of a rule option with levels, the default (off) first
 *   first    the saved value of the second word; the next words follow on (0 is always off)
 *   label    the text of the Rules tab and of the comment in settings.txt
 *   desc     what the rule option does, in one or two sentences: the line under the Options box when the mouse is over
 *            its row (option_help.c), its comment in settings.txt and its line on the site (options_doc, ctest
 *            options_doc). It must fit two lines of the box in classic mode (help_font_wrap), in plain ASCII.
 *
 * The headings of the Rules tab, in the order of the heading numbers. */
#define RULE_HEADING_NAMES "Contracts and transfers", "Loans", "Players and regens", "Manager", "Match engine", "Money", "Holiday"

#define RULE_LIST(X) \
    X(NO_UNPROTECTED,       1, 0, "no_unprotected_contracts", "off|on", 1, "No unprotected contracts", \
      "No contract becomes unprotected, and the game shows no news, information screen or player screen line about the new contract regulations. Transfer windows and young player compensation stay.") \
    X(HIDE_BIDS,            2, 0, "hide_private_bids",        "off|on", 1, "Hide private bids", \
      "A computer club's bid for a player on your shortlist stays private, so it can sign him with no news to you. News of big completed deals stays.") \
    X(NO_FOREIGN_LIMITS,    3, 0, "no_foreign_limits",        "off|on", 1, "No foreign player limits", \
      "Takes away the squad, match-day and non-EU limits in every nation and in the European cups. Work permits, age rules, the Basque club rules and the loan rules stay.") \
    X(NO_WORK_PERMITS,      4, 0, "no_work_permits",          "off|on", 1, "No work permits", \
      "No player needs a work permit. The list of permits is still kept, and the news of the post-Brexit rule is not sent.") \
    X(YOUNG_ACCEPT,         5, 0, "young_players_accept",     "off|on", 1, "Under-18s consider offers", \
      "A player under 18 weighs an offer from a club on another continent as a player of 18 or over does.") \
    X(FEWER_REJECTIONS,     6, 0, "fewer_rejections",         "off|on", 1, "Fewer rejected offers", \
      "The board no longer stops a purchase far above a player's value or a sale far below it, and a new signing does not refuse a move at once. A fee above 1.1 times the budget is still refused.") \
    X(WAGE_ASKED,           7, 0, "players_ask_wanted_wage",  "off|on", 1, "Players ask for the wage they want", \
      "The contract screen always names the wage a player wants, except for contract type 1. The original names it only when he is interested and the wage is under 175,000.") \
    X(HALF_SIGNING_FEES,    8, 0, "half_signing_fees",        "off|on", 1, "Half signing-on fees", \
      "The signing-on fee that a player asks for is halved. Offers of computer clubs and the contract judgement use the same value.") \
    X(NO_NATION_BIAS,       9, 0, "no_budget_nation_bias",    "off|on", 1, "No nation bias in transfer budgets", \
      "Transfer budgets lose the extra reserve for Germany, the caps for nine nations and the cuts for 16 nations. The forecast of income by nation stays.") \
    X(FAR_FUTURE_TRANSFERS, 10, 0, "far_future_transfers",    "off|on", 1, "Future transfers further ahead", \
      "A FUTURE_TRANSFER line of player_setup.cfg can take a year after 2010.") \
    X(JANUARY_CL,           11, 0, "january_transfers_cl",    "off|on", 1, "January signings in Champions League", \
      "A player who joined in January counts as registered in the Champions League.") \
    X(SHORT_FA_APPEAL,      12, 0, "short_fa_appeals",        "off|on", 1, "Shorter time limit for FA appeals", \
      "The hearing of an FA appeal comes 2 days ahead. In the original it comes 2 to 21 days ahead.") \
    X(SCOUT_ROLE,           13, 0, "scout_role_offers",       "off|on", 1, "Scout role for all staff but physios", \
      "When you offer a contract, you can offer the Scout role to any member of staff but a physio.") \
    X(REJECT_LOW_BIDS,      14, 0, "reject_low_bids",         "off|on", 1, "Reject bids below the asking price", \
      "A bid for your player below his asking price is rejected without a question. Set the price on the Transfer Status screen.") \
    X(NON_EU_LOANS,         20, 1, "non_eu_loans",            "off|on", 1, "Loans of non-EU players", \
      "The Loan action accepts a player who needs a work permit, and he gets the permit when he needs one. Computer clubs loan such players too.") \
    X(NO_EU_LOAN_RULE,      21, 1, "no_eu_loan_rule",         "off|on", 1, "No EU-only rule for loans", \
      "A player on loan at your club needs no permit to play. Computer clubs take such loans too.") \
    X(MORE_LOANS,           22, 1, "more_loans",              "off|2|3|4|5|6|7|8|9", 2, "More loans per club", \
      "England, Ireland and Italy allow at least this number of loans for each club, from 2 to 9. The English message names the new number.") \
    X(NO_LOAN_4_MONTHS,     23, 1, "no_loan_4_month_limit",   "off|on", 1, "No 4-month limit for loans", \
      "A loan in England or Scotland can run to the end of the season.") \
    X(LOANS_IN_EUROPE,      25, 1, "loans_in_europe",         "off|on", 1, "Loan players in European cups", \
      "A player on loan can be registered for a European cup. A computer club does it only when the loan contract has the cup clause.") \
    X(LOAD_ALL_PLAYERS,     30, 2, "load_all_players",        "off|on", 1, "Load every player", \
      "A new game loads every player of the database, also when you choose few nations. The new game takes longer and the saves are bigger.") \
    X(REGEN_FIXES,          31, 2, "regen_fixes",             "off|on", 1, "Regen fixes", \
      "A new player no longer joins a club of 45 players or more, and older ones of a nation not loaded get young ages. His Positioning comes from the 2001 spread, so it no longer grows each generation.") \
    X(NO_MASKING,           32, 2, "no_attribute_masking",    "off|on", 1, "No attribute masking", \
      "Your screens show the attributes that the original hides from your manager. No computer decision changes.") \
    X(ANY_AGE,              33, 2, "players_of_any_age",      "off|on", 1, "Very young and older players", \
      "Players aged 10 to 60 and other staff aged 16 to 90 keep their birth dates at a new game. A player of 46 to 60 is not put on the retirement list.") \
    X(RETIREMENTS,          34, 2, "retirements",             "off|fewer|none", 1, "Retirements", \
      "Fewer: no player retires before 34, or 37 for goalkeepers. None: no player retires, so almost no new players come through. Retirements by injury stay.") \
    X(MANAGERS_RETIRE_LATER, 35, 2, "managers_retire_later",  "off|on", 1, "Managers retire later", \
      "Staff who do not play, coaches too, retire at 65 plus 0 to 9 years without a club, and at 70 plus 0 to 4 years with one.") \
    X(REGEN_STRONG_NATIONS, 36, 2, "regens_strong_nations",   "off|on", 1, "Older regens in stronger nations", \
      "An older new player with a potential of 120 or more goes to a random nation of reputation 7,500 or more. The nation of the retired player no longer decides.") \
    X(MORE_REGENS,          37, 2, "more_regens",             "off|1.3|1.5|1.9", 1, "More regens at a new game", \
      "A new game makes 1.3, 1.5 or 1.9 times as many made-up players as the original, as far as the tables have room.") \
    X(BRAZIL_COMMON_NAMES,  38, 2, "brazil_common_names",     "off|on", 1, "Common names for Brazilian regens", \
      "A new Brazilian player gets a common name from the Brazilian rows of the name table.") \
    X(B_TEAM_50,            39, 2, "b_team_clubs_50",         "off|on", 1, "Clubs with B teams load 50 players", \
      "A club with a B team loads 50 players at a new game.") \
    X(NO_POSITION_COMPLAINTS, 40, 2, "no_position_complaints", "off|on", 1, "No complaints about a new position", \
      "A player does not complain when you train him in a new position.") \
    X(REAL_PLAYERS,         41, 2, "real_new_players",        "off|on", 1, "Real new players", \
      "When an old player retires, a real player takes the place of the new player that the game makes, and joins his real first club, or a club of his nation if that one has 50 players.") \
    X(LONG_GAME_REPAIR,     42, 2, "long_game_repair",        "off|on", 1, "Long game repair (Positioning)", \
      "In an offline game, Repair resets all Positioning to a new game's range, and with the manager style fix, computer managers' styles. Save a copy first. A new game never starts with it on.") \
    X(REGEN_FRESH_SKILLS,   43, 2, "regen_fresh_skills",      "off|on", 1, "Fresh skills for regens", \
      "A new player gets Anticipation and Decisions from the range of a new game for his age, and a goalkeeper also Reflexes and Handling. Without it these drift each generation.") \
    X(ATTRIBUTES_ABOVE_20,  44, 2, "attributes_above_20",     "off|on", 1, "Attributes above 20", \
      "Player attributes that the game works out from ability are not held at 20, on your screens and in the computer's judgements.") \
    X(FILL_SMALL_SQUADS,    45, 2, "fill_small_squads",       "off|on", 1, "Fill small computer squads", \
      "A computer club with fewer than 16 players signs players with no club until it has 16. In the original, clubs of nations you did not choose can run down to a few players.") \
    X(JOBS_ABROAD,          50, 3, "easier_jobs_abroad",      "off|on", 1, "Easier jobs abroad", \
      "For a club of another nation, a human manager gets the higher of his score and his score as a manager of that nation. Not for national teams or the sack test.") \
    X(POTENTIAL_GROWS,      51, 3, "manager_potential_grows", "off|on", 1, "Manager potential grows", \
      "Your manager starts with ability and potential 10. A competitive win raises each by 1 with a chance of 1 in 3, a draw or defeat with a chance of 1 in 10, up to 200.") \
    X(MANAGE_ANY_TEAM,      52, 3, "manage_any_team",         "off|on", 1, "Manage any team", \
      "Apply for Job, Take Control and Job Information cover every club of every loaded league, background leagues too. A club must be vacant, and no computer club offers you a job unasked.") \
    X(MANAGER_STYLE_FIX,    90, 3, "manager_style_fix",       "off|on", 1, "Managers keep a style that fits their club", \
      "A new computer club manager takes the Attacking, Directness and Pressing of a first-day manager of a club of the same standing, unless the database gives them. Not for your club or national teams.") \
    X(CREATIVITY_MARKING,   60, 4, "creativity_marking_fix",  "off|on", 1, "Creativity and marking fixes", \
      "The match engine uses the Creativity of a player with a CA of 125 or more, where the original read a stale Reflexes value. A Positioning or Marking sum above 127 stays at 127.") \
    X(FITNESS,              61, 4, "fitness_fix",             "off|on", 1, "More real fitness", \
      "Players do not lose condition in the close season, and in nations that are not selected not in their own spring. Contracts, transfers and injuries keep the original's seasons.") \
    X(KEEPERS,              62, 4, "goalkeeper_fix",          "off|on", 1, "Handling and reflexes less linked", \
      "A goalkeeper keeps the Handling and Reflexes he has. The original takes half of the two from both, which ties them together.") \
    X(MOTM_WINNERS,         63, 4, "motm_winning_side",       "off|on", 1, "Man of the match on the winning side", \
      "The award goes to the best player of the side that wins, unless a losing player is rated a full point higher. A draw keeps the original choice.") \
    X(INFLATION,            70, 5, "inflation",               "off|on", 1, "Inflation", \
      "Wages, transfer fees and club income grow each 1 July by a table of the real growth from 2001/02 to 2026/27. After 2026/27 the last level stays.") \
    X(FIRST_SEASON_TICKETS, 71, 5, "first_season_tickets",    "off|on", 1, "First-season ticket money", \
      "Clubs get season ticket money in the first season, week by week as in later seasons. In the original the money of the first season does not come.") \
    X(NO_DIVIDENDS,         72, 5, "no_dividends",            "off|on", 1, "No dividend payments", \
      "No club pays a dividend to its shareholders at the end of a season. The money stays in the club.") \
    X(HOLIDAY_RETURN_DATE,  80, 6, "holiday_return_date",     "off|on", 1, "Holiday: come back on a set date", \
      "The Go on holiday box gets a row to pick a date. The holiday ends on that date, before the games of the day. Not in a network game.") \
    X(HOLIDAY_SELL_LISTED,  81, 6, "holiday_sell_listed_only", "off|on", 1, "Holiday: sell only listed players", \
      "With the holiday setting Reject all offers below asking price, a bid for a player who is not transfer-listed is rejected too.") \
    X(HOLIDAY_KEEP_SQUAD,   82, 6, "holiday_keep_squad",      "off|on", 1, "Holiday: assistant keeps squad places", \
      "On holiday the assistant does not move your players between the first team and the reserves, in the squad check or after a match.") \
    X(HOLIDAY_NATIONAL,     83, 6, "holiday_stop_national",   "off|on", 1, "Holiday: stop for a national squad", \
      "The holiday ends when a national squad is due, so the assistant does not pick your national squad. Not in a network game.") \
    X(HOLIDAY_LOAN_LISTED,  84, 6, "holiday_loan_listed",     "off|on", 1, "Holiday: loan out loan-listed players", \
      "While you are on holiday, a loan request for a player on your loan list is accepted, whatever the other holiday settings are.") \
    X(HOLIDAY_JOB_LEVEL,    85, 6, "holiday_job_level",       "off|8|12|16", 1, "Holiday: job league level", \
      "The holiday setting Apply for manager position applies only to leagues of this reputation or more, out of 20. The English Second Division has 8.") \
    X(HOLIDAY_JOB_REGION,   86, 6, "holiday_job_region", \
      "off|british-isles|central-europe|southern-europe|eastern-europe|scandinavia|europe|south-america|north-america|central-america|africa|north-africa|middle-east|asia|oceania", \
      1, "Holiday: job region", \
      "The holiday setting Apply for manager position applies only to clubs of this part of the world.")
