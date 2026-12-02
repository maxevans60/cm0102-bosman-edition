# The window while the game works (0.8.0 slice 22, issue 84)

The game is one thread. It takes messages only in its pump 0x68d520 (14 callers; 2026-10-14-import-inventory.md), which calls PeekMessageA, GetMessageA and DispatchMessageA to the window procedure 0x68d630. Between two calls of the pump the system sees a window that takes no events.

## Long work and where it ticks

Each row names original functions that the runtime already replaces or wraps. No wrap is new.

| Work | Tick |
|---|---|
| Day loop 0x5cccd0, daily updates, matches 0x6b4360, holiday | random 0x90cfc0, `_ftol` 0x945640, qsort 0x945333, HeapAlloc |
| New game: Player Initialisation 0x535a80 | 0x53a610 |
| New game: Player histories 0x7bfd50 | qsort 0x945333, file calls |
| New game: Initialising game data, vacancies 0x69ba50 | 0x7ae350 |
| New game: Creating Shortlists 0x83f3a0 | 0x69fc60, 0x600a50 |
| Load 0x528540 and a save's load, save 0x52dad0 | CreateFileA, ReadFile, WriteFile, FindFirstFileA, the merge of the save's parts (save_parts.c) |

The long functions come from the profiles in 2026-10-29-new-game-speed.md and 2026-11-06-new-game-speed-151.md. A long loop that calls none of these is not covered. `RECOMP_WORK_PUMP=log` prints each gap over 1 s.

## Why the game stays the same

- A tick adds to a counter of the host. After 64 ticks, or at each file call, `win_work_pump` reads the host clock. It does nothing until 50 ms after the last take of events.
- The pump handles window events only. Their code in `handle_event` changes the host's window, scaling, notes for window.txt, display report and mute flag. The one write to game memory there was the Screen Mode row (`sync_screen_mode_row`: 0xae319c and the preference word of [0xae3138]). During work it waits for the next poll.
- Input, quit and links go to a list. `win_poll_events`, called from the game's own pump, handles them first and in order, where they were handled before. The list merges pointer moves in a row and leaves out key repeats and their text.
- The paint (`present_now`) reads the primary surface, the display's widget rows (`names_draw`) and writes none.
- The pump uses no `cpu`, `fpu`, rt_callback or random function. The game's 100 ms and 2000 ms timers read the wall clock, as before.
- With the dummy and offscreen drivers it is off.
