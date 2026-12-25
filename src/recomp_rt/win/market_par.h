/* The AI transfer market on several cores (market_par.c). */
#ifndef MARKET_PAR_H
#define MARKET_PAR_H

#include "win.h"

#include <setjmp.h>
#include <stdint.h>

#ifdef _WIN32                          /* no signal masks there, and no workers: the code only has to compile */
#define sigjmp_buf jmp_buf
#define sigsetjmp(env, mask) setjmp(env)
#endif

extern int mp_worker;                  /* 1 in a worker process */
extern sigjmp_buf mp_jb;               /* where a worker goes when an item cannot be decided there */
void mp_bail(void) __attribute__((noreturn));
extern int mp_dirty;                   /* pages of the game that the worker wrote to since the last mp_settle */
int mp_settle(void);                   /* puts them back. 1: the code had left them as they were */

/* The records whose sums an inflation frame holds, in a worker: the frame writes the 2001 sums into a private copy, and
 * the getters of contracts and finances give the copy while the frame is open. */
extern int mp_alias_n;                                 /* 0 outside a worker's frame */
uint32_t mp_alias(uint32_t addr, uint32_t size);       /* the copy of the record at addr, made at the first call */
uint32_t mp_held_slow(uint32_t addr);
static inline uint32_t mp_held(uint32_t addr) { return __builtin_expect(mp_alias_n != 0, 0) ? mp_held_slow(addr) : addr; }
void mp_recover(void);                 /* first thing after a jump to mp_jb */

int market_par_asked(void);            /* 1 when this run was started with market workers; needs no game memory */
int market_par_on(void);               /* 1 when this moment of the game may use them */
void market_par_forget(void);          /* the game's data are freed */

/* A list of player addresses whose daily fitness update a worker left to the game process. */
#define MP_NOTES 256u
typedef struct { uint32_t n, id[MP_NOTES]; } MpNotes;
extern MpNotes *mp_notes;
void mp_note_refresh(uint32_t staff);
void mp_refresh(const MpNotes *n);

typedef struct { uint32_t ptr, off, seed; } MpStream;
MpStream mp_stream(void);
void mp_stream_set(MpStream s);
uint32_t mp_seed(uint32_t salt);              /* one draw of the main stream, mixed with salt */
void mp_stream_item(uint32_t seed, uint32_t item);

/* Runs item(arg, i, result i) for i below n in the workers and waits. arg is copied. lo..hi: stack bytes of the
 * game that the items read. 0: not done (no worker), the caller takes the original path; nothing changed. */
typedef void (*MpItem)(const void *arg, uint32_t i, void *res);
int mp_run(MpItem item, const void *arg, uint32_t arg_size, uint32_t n, uint32_t res_size, uint32_t lo, uint32_t hi);
void *mp_res(uint32_t i);

int market_clubs(uint32_t this_, uint32_t staff, uint32_t force);     /* market_clubs.c */

enum { MP_FILL, MP_CLUBS, MP_KINDS };
double mp_now(void);

/* 0x84b6f0 for one contract at many clubs and slots (native_bids.c). kind: COMP_YES, COMP_NO, or COMP_NO + the band of
 * the time left, for which the slot decides (5: every slot) if the club's fee allows it. */
enum { COMP_YES, COMP_NO };
typedef struct { uint32_t contract, kind; } CompensationLook;
CompensationLook compensation_look(uint32_t sp, uint32_t contract, uint32_t some_club);
int compensation_never(const CompensationLook *l, uint32_t slot);      /* 1: 0x84b6f0 gives 0 for this slot of any club */
void compensation_use(const CompensationLook *l);                      /* from here on for this contract; NULL: no more */
void mp_count(int kind, uint32_t items, uint32_t serial, uint32_t notes, double par_s, double all_s);

#endif
