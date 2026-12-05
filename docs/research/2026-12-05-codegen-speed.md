# Cost of the generated code (speed track F, 5 December 2026, issue 76)

The question: is a large part of a game day spent in the way the recompiler writes every function (the register syncs
around calls, the flag records, the unwinding check, the lookup of indirect calls), so that a change in code
generation with the same x86 semantics makes every function faster?

Answer: no single cost of the generated code is large. The sync of the registers at calls is the largest, at about
9 % of the cycles for one set of syncs. Four changes with exact semantics gave the same end save and no gain above
the noise of about 1 %. None is kept. The time goes to the game's own work and to waits on memory.

Evidence: `run-logs/speed-codegen/` (outside the repository).

## Method

- Benchmark: `run-logs/speed-bench/bench.py` with `run-logs/0.8.0-joint/s2001-leg0.sav` and 60 game days. Each
  variant ran at the same time as the base binary, under `/usr/bin/time -l` for the instructions retired and the
  cycles of the whole process. Seconds alone vary by 10 % with the load of the Mac; cycles of runs at the same time
  vary by about 1 %. The instruction count of one binary also varies by up to 3 % between runs at different times.
- Base: branch `claude/speed-bench` db6c1f2f (origin/main 7d36a364 and the RECOMP_OPT cache variable), -O1 and
  ThinLTO. End save md5 of all runs in this note: 7d9536e212632ceac5358437278011e7. The md5 244cbd02... in
  `lead-notes/speed-plan-2026-12-05.md` came from other runs; all binaries of this track agree with each other.
- Profile: `RECOMP_PCPROF=<file>` (new, `src/recomp_rt/win/pcprof.c`): a 1 ms CPU timer records the program
  counter of the main thread. A build with `-gline-tables-only`, linked with `-object_path_lto` and put through
  dsymutil, maps each address to a line of the generated C. 251,252 samples over the 60 days. `xctrace` did not
  record (it stopped with an empty trace), and `sample` merges the addresses inside a function.
- Counts: a build with a counter in SYNC and in each indirect call (since removed).

## Where the cycles go

By line of the generated C (share of the main thread's samples):

| Kind of line | Share |
|---|---|
| Lines with a memory access of the game (R32, W32 and others) | 29.1 % |
| Register arithmetic and moves | 17.0 % |
| Direct call lines (push of the return address, SYNC, call, LOAD, RT_AFTER_CALL), with callees that ThinLTO inlined into the line | 16.6 % |
| Function entry (LOAD of cpu into locals) | 5.4 % |
| Function exit (ret SYNC and the host epilogue) | 5.7 % |
| Flag reads (conditions of jcc, setcc, adc) | 3.9 % |
| Flag records (SETF lines) | 0.7 % |
| Indirect calls (rt_call and its lines) | 0.5 % |
| x87 | 1.0 % |
| Runtime C and system calls | 23.6 % |

By the host instruction where the sample stopped (on arm64 the sample stops at the oldest instruction not yet done,
so samples pile up on instructions that wait):

| Instruction | Share |
|---|---|
| Loads from game memory (`ldr w, [x, w, uxtw]` and the byte and half-word forms) | about 20 % |
| Other loads in generated code (cpu fields, host stack, globals) | 25.3 % |
| Stores in generated code | 18.6 % |
| Integer arithmetic | 13.9 % |
| Saves and restores of host registers in function entries and exits (`stp`/`ldp` on sp) | 8.2 % |
| Sync of cpu (`stp`/`ldp` of register pairs) | about 6 % |
| Outside the program: system calls `stat`, `open`, `gettimeofday`, `mach_absolute_time` | 9.3 % |

The whole run retires about 1.7 instructions a cycle. Track C found the same: the shortlist loop waits on cache
misses of staff and contract records, and a prefetch there cut 36 % of the cycles.

Counts over the 60 days: 35.6 billion SYNC (one at each call and each ret, also where ThinLTO inlined the callee),
so about 17.8 billion calls. 676 million indirect calls, about 1 % of the cycles at most.

## Changes tried

Each change kept the x86 semantics. Each gave the end save md5 of the base.

| Change | Instructions | Cycles | Kept |
|---|---|---|---|
| A cache of the last target at each indirect call site (RT_ICALL), in place of the lookup in rt_call | -0.3 % | +1.1 % | no |
| Sync only the registers that a closed callee reads, and load only those it writes (1,135 closed functions, 22,099 call sites) | -1.0 % | 0.0 % | no |
| Calling convention preserve_none for all generated functions, replacements, imports and host functions | +1.4 % | +0.3 to +0.5 % | no |

Measurement builds only (not for use):

| Variant | Instructions | Cycles |
|---|---|---|
| No RT_AFTER_CALL check after calls | -2.6 % | +0.3 % |
| Each SYNC and LOAD done twice, with a compiler barrier between | +4.8 % | +9.2 % |

Why they gave nothing:

- Indirect calls. 30 % of the calls miss a cache of one target per site: the sites are virtual calls with many
  targets. The global cache in rt_call already hits for most of the rest.
- Narrow syncs. A closed function (one that touches cpu only at its entry, its rets and calls of other closed
  functions) pushes and pops ebx, esi, edi and ebp, so it reads and writes them. The pushed values reach stack
  memory, so the caller must still give them. Only the loads of unchanged registers went away, and loads are cheap.
- preserve_none. The callee saves no host register, but the caller then keeps its live values (the g_mem pointer,
  the address of cpu, esp0) in memory around each call. The saves moved; they did not go away.
- The flag records are local variables, so the compiler already drops each record that no condition reads. The
  unwinding check is one load and one branch that the CPU predicts.

## Proposals

- No change of code generation is worth building now. The one large cost, the sync of all registers at each call,
  goes away only with a register allocation across functions (registers as arguments and results, with an analysis
  of what each callee keeps). That is a new calling model for 11,900 functions and the runtime, with a large risk.
- A general prefetch in the generator: not proposed. The generator does not know which load misses or what the
  next address is. Track C's prefetch at the shortlist loop head works because that loop's next record is known.
- Most of the 9 % outside the program is file work during the day: imp_CreateFileA and its folder lookup (`stat`,
  then `open`). In a 10 s `sample` the stack was 0x6e6340 (function map: match_man_score_player_for_selection),
  0x62ed70 (Injury::get_player_injury), 0x62c680, 0x62e700, 0x58e340 (FILE_LLIST::add_node), 0x945b00, 0x945ae0,
  0x94b070, 0x94fe81, imp_CreateFileA. The names are function map hints: this track did not read these functions.
  Why an injury query opens a file is a question for track D, and a cache of the folder lookup is runtime work, not
  code generation. I don't know where `gettimeofday` and `mach_absolute_time` come from.
