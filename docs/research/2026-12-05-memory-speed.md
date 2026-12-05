# Waits on memory (speed track H9, 5 December 2026, issue 76)

The question: the game runs at about 1.7 instructions per cycle and waits on memory much of the time. Can a change
of how memory is mapped, laid out or loaded make a season faster with the same game (the same end save)?

Answer: one new prefetch site pays, 3.7 % of the cycles of 60 game days, with the same end save. Large pages are not
possible on the Mac and gave nothing in a Linux VM. A load-time layout of the game's records cannot keep the same
game. Evidence: `run-logs/speed-memory/` (outside the repository).

## Method

- Benchmark: `run-logs/speed-bench/bench.py` (a copy that writes to `run-logs/speed-memory/`) with
  `run-logs/0.8.0-joint/s2001-leg0.sav` and 60 game days, under `/usr/bin/time -l` for the cycles. Variants ran at
  the same time. A prefetch site has a switch, so most steps compare one program with itself (site on and off).
- Base: branch `claude/speed-all` b529e67f, -O1 and ThinLTO. End save md5 of every Mac run in this note:
  244cbd02e9dc5c510c902d23a28ed8d7.
- Cache and TLB misses per function: Instruments, CPU Counters template, mode "L1D Miss Sampling". `xctrace` records
  it without root. The mode is not a command-line option: a copy of the template with the mode changed in its
  configuration blob does it (`run-logs/speed-memory/micro/mk_tmpl.py`). Each sample is a program counter for one of
  three events (every 10,000th): L1D load miss (id 5), L1D store miss (id 6), L1D TLB miss (id 7). Two test
  programs fixed the ids. `pmi_funcs.py` counts the samples per function, `pmi_pcs.py` per instruction of one
  function. Record 15 s at most: 120 s gave a 16 GB trace that did not save.

## Where the misses are

15 s in late July 2002 (`run-logs/speed-memory/prof2-funcs.txt`), share of the L1D load miss samples:

| Function | Load misses | TLB misses | Note |
|---|---|---|---|
| rt_shortlist_prefetch (track C) | 34.0 % | 43.0 % | the prefetches themselves count |
| get_offers_for_player 0x8c5cf0 | 16.6 % | 0.4 % | the offer loop 0x8c5d23..0x8c5d34, read of offer + 0xc |
| fill_shortlist_slot 0x83f3a0 | 7.8 % | 12.7 % | candidate loop |
| try_add_player_to_club_shortlist 0x842e10 | 6.6 % | 1.5 % | the 40 slots loop 0x843063..0x8436de |
| get_future_transfer 0x8cca10 | 6.2 % | 3.8 % | almost all at one load, the flag byte of 0x8cca4c |
| add_player_to_club_shortlists 0x842c00 | 2.9 % | 3.8 % | |

All other functions are under 1.5 % each.

## Steps

Cycles of 60 days, runs at the same time. Every run gave the base md5.

| Step | Cycles (x 10^12), on / off | Change | Kept |
|---|---|---|---|
| Offer loop of 0x8c5cf0 (offer 16 on) and future flag, together | 0.946 / 0.977 | -3.1 % | see below |
| The same two, second run | 0.996 / 1.027 | -3.0 % | |
| The same two, third run | 0.941 / 0.958 | -1.7 % | |
| Offer loop alone | 1.052 / 1.058 | -0.6 % | no, under the noise |
| Future flag alone | 1.026 / 1.058 | -3.0 % | yes |
| 40 shortlist slots of 0x842e10, all 24 lines at 0x84305f | 0.995 / 0.996 | -0.2 % | no |
| Pointers of the candidate's staff record that track C does not load (+0x1a, +0x39 then +0x53, then +0x75) | 0.944 / 0.941 | +0.3 % | no |
| Kept program against the base (distance 8) | 0.970 / 1.007 | -3.7 % (440 s / 458 s) | |
| The same with distance 16 | 0.975 / 1.007 | -3.2 % | |

The kept site: `tools/recomp/memory_prefetch.py` calls `rt_future_flag_prefetch` (`src/recomp_rt/win/hot_memory.c`)
at 0x83fa28, in the candidate loop of fill_shortlist_slot 0x83f3a0, next to track C's site at 0x83fa25. For each
candidate the loop calls get_future_transfer 0x8cca10 at 0x83fecb with ecx = [0xde1f54]. That function tests bit 0x10
of [[this + 0x86e] + id * 8] at 0x8cca4c. The byte is one of 8 per staff member, so for a random candidate it misses.
The site loads it for the row 8 on. `RECOMP_MEMPF=off` turns it off in the same program, `RECOMP_MEMPF=<rows>` sets
the distance. The offer loop site was measured alone and gave no gain above the noise of about 1 %, although its read
has the most miss samples. Its reads have few TLB misses. A likely cause is that the offers sit close together and
come from the L2 cache, but I did not measure that.

## Large pages (not kept)

- macOS on Apple silicon has no large pages for a program. `mmap` with `VM_FLAGS_SUPERPAGE_SIZE_2MB` or
  `VM_FLAGS_SUPERPAGE_SIZE_ANY` and `mach_vm_allocate` with the same flags return "invalid argument" (micro-test
  `run-logs/speed-memory/micro/sp.c`). The Mac keeps its 16 KB pages.
- The samples show L1D TLB misses at about 0.7 times the L1D load misses. The samples do not show how many of them
  also miss the second-level TLB.
- Linux: a test build mapped the flat memory on a 2 MB boundary with `madvise(MADV_HUGEPAGE)`. In the Colima VM
  (arm64, 4 KB pages, transparent huge pages on "madvise"), 176 MB of the 240 MB were in huge pages. 60 days took
  520 s with huge pages and 516 s without, at the same time. A second pair took 609 s and 619 s. Both pairs gave the
  same end save. The two pairs disagree in sign and are inside the noise, so the change is not kept. The switch was
  `RECOMP_HUGEPAGE=off`; the code is in `run-logs/speed-memory/linux/hugepage.diff`. A rented x86 server is not the VM. I don't know
  the effect there.

## Layout of the records (not possible)

The heap of the original lives inside the flat memory, and the game reads every address it allocates. The address
of a record is its layout: to put hot records together, their addresses must change. `src/recomp_rt/heap.c` keeps
every address of a game the same (Q152, its header comment). A load-time layout change moves addresses, so it breaks
that rule. Nothing was built.
