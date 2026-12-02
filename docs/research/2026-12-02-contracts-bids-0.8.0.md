# Unprotected contracts and private bids (0.8.0 slice 6)

Read in the 3.9.68 executable.

## No unprotected contracts (`no_unprotected.c`)

| Address | What it does | What we change |
|---|---|---|
| 0x868210 | The one test of contract protection. 1 is protected. Protected: regulations not in force (0xae233c), contract signed before 0xae2330 (31 July 2001, 0x524cd2), or less than 3 years old (signed under 28) or 2 years. Its second argument becomes 1 on the day the protection ends | With the option on: 1, and 0 in the second argument |
| 0x8e5d60, 0x84b6f0, 0x4c7ac0, 0x4de5d0, 0x807450 | Bid, AI shortlist, daily contract update with the news, contract offer, search filter | None, they take the protected path |
| 0x8d0780 | Compensation, half of the asked price for an unprotected contract | None, not reached for that case |
| 0x58a890, 0x77b850 | News and information screen of the new regulations | None. The text still explains the rule |

Other readers of 0xae233c (contract length, wages, compensation, disputes) keep the regulations.

## Hide private bids (`private_bids.c`)

| Address | What it does | What we change |
|---|---|---|
| 0x8d1130 | Recipients of the news of an offer. Flags: 1 bidder, 2 selling club, 4 the loan club and the other bidders whose offers are open (0x8d12f5), 8 the player's club and the human clubs with the player on the shortlist, 0x10 press, with 0x20 only for a public offer (+0x2d not 0) | None |
| 0x842180 | Collects the clubs interested in a player. Argument 3 (humans) = 3 takes no human manager (0x8421a0). Argument 4 = 1 takes no club shortlist | In the call at 0x8d1479, with the option on, +0x2d = 0 and a computer bidder (+8), argument 3 becomes 3 |
| 0x8cde70 | The under-offer mark. The human's view also marks a shortlisted player with a private bid (0x8ce050) | At 0x8ce052 a hidden bid does not count (`tools/recomp/private_bids.py`) |
| 0x8c0080 | Accepts a bid. It makes the offer public only with its last argument; the calls of the computer clubs (0x8c8090, 0x8c63a0) pass 0 | None |
| 0x8c1290 | Makes the bid of a club of high reputation public at random | None |

The offer's public mark: 0 private, 1 public, 2 set by a human ("Make transfer bid public", 0x8ec420). The choice covers
transfer and loan offers at every step up to the completed deal. The news of contract agreements at the end of a
contract (0x4d49a0) is not the news of a bid and stays.
