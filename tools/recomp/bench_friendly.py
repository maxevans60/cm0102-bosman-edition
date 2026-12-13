"""The rule options bench_size and substitutes_used in friendlies and in the MLS regular season (season_kind_subs.c,
docs/specs/2026-12-13-bench-15-spec.md).

A competition's fixture gets its named substitutes and substitutes used from the competition's
set_fixture_substitutes (vtable +0x7c: Comp 0x48f2d0, AusNsl 0x4124e0, FraCup 0x5bb100, GreCup 0x5ea3d0), and
the wraps of season_kind_subs.c apply the options there. A friendly does not call it: every friendly fixture is
made by Friendly::process_friendly_reply 0x5c5f40, when the invited club accepts. That is so for the friendlies
the game arranges (Friendly::update_for_date 0x5c2460 answers the requests of its list +0x34d4 at 0x5c25fa: the
planned pre-season friendlies, 0x5c2c7d/0x5c2c89, and the tour matches, 0x5c4292/0x5c42a2), the international
friendlies (0x5cc233/0x5cc241), a friendly the human arranges (the dates screen 0x470fe0 adds the match at
0x47180e, the club screen action 0x482d10 sends the request at 0x482e64/0x482e74, and the reply comes at
0x5c25fa) and an invitation the human accepts (0x4746fc).

process_friendly_reply builds the fixture on its stack (base [esp+0x14] after the push of ebx at 0x5c5f80) and
writes the word +0x4d itself: 0x5c61a6 clears bits 8 to 10, and 0x5c625e..0x5c6272 sets the low byte to 0x99
(9 named substitutes in bits 0 to 3, 9 used in bits 4 to 7). The fixture goes to FIXTURE_MANAGER::add_fixture
0x5aa680 at 0x5c628b (pointer in edx since 0x5c6262; `push 1; push edx` at 0x5c626c/0x5c6271). ebp holds the
Friendly object there (0x5c5f65, restored at 0x5c6151).

After the write of the word at 0x5c6272 the hook rt_friendly_fixture_subs (win/season_kind_subs.c) applies the
same counts as the four wraps. With both rule options off it writes nothing.

UsaMls::create_season_fixtures 0x9086e0 packs the word itself from +0x49/+0x4a and never calls a
setter, and the game plays its fixtures (the MLS regular season). rt_fixture_subs (win/season_kind_subs.c) runs the
same counts at the `push 1` before each of its calls of add_fixture 0x5aa680, with the competition in esi (set
from ecx at 0x9086fe and not written before the call) and the fixture in the register that the next push puts:
0x908c1e (ecx = [esp+0x34], 0x908c1a), add 0x908c27; 0x908d77 (eax = [esp+0x34], 0x908d73), add 0x908d7a. The
prototype's word is written at 0x908822 and 0x90886e and not after; the loop sets the clubs and the date of the
prototype before each add. With both rule options off it writes nothing.

Two other fixture makers that call no setter need no hook: WcEuropeLeague::add_fixed_result 0x91db60 and
WcSouthAmericanLeague::add_fixed_fixture 0x922350 run only from load_2002_campaign (0x91b760, 0x9216d0), which no
game calls: in a 2001 game the constructor sets the campaign to 2004 at least (0x9182db..0x9182e6), so the cmp at
0x91846f skips it, and seasons.py (0x918473, 0x9204b8) skips it in any other start year. A run with wraps on the
two loaders and 0x91db60 saw no call.
"""

PATCHES = {}
INSNS = {}

INSNS[0x5C6272] = ("mov word ptr [esp + 0x69], cx",
                   "ad = (uint32_t)(esp + 0x69u); W16(ad, (ecx & 0xffffu)); "
                   "rt_friendly_fixture_subs(ebp, edx);")

_ADD = "rt_fixture_subs(esi, %s); esp -= 4; W32(esp, 1u);"
INSNS[0x908C1E] = ("push 1", _ADD % "ecx")     # UsaMls, before the add at 0x908c27
INSNS[0x908D77] = ("push 1", _ADD % "eax")     # UsaMls, before the add at 0x908d7a

assert not set(PATCHES) & set(INSNS)
