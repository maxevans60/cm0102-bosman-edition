/* Native shortlist fill (issue 76, slice N-fill, docs/research/2026-12-06-native-fill.md): host C versions of
 * Shortlist_Manager::fill_shortlist_slot 0x83f3a0, shortlist_position_mask_to_index 0x83bd00 and
 * shortlist_manager_max_fee_for_squad_status 0x84b230 (native.h has the calling rule and the rules).
 *
 * 0x83bd00 shortlist_position_mask_to_index, stdcall (word mask), ret 4. Reads its jump tables 0x83be1c, 0x83be3c,
 * 0x83be7c, 0x83be9c. Writes nothing. eax: the index in al, the upper bytes as the original's arithmetic leaves them.
 *
 * 0x84b230 shortlist_manager_max_fee_for_squad_status, stdcall (club, unused, status byte), ret 0xc. Reads the jump
 * table 0x84b30c, the club +0x53 (its nation), the nation's word +0, the nations [0x9cf360], [0x9cf2e4], [0x9cf488],
 * [0x9cf314], [0x9cf300], the club's reputation word +0x80. Writes nothing. The wrapper of inflation.c scales eax.
 *
 * 0x83f3a0 fill_shortlist_slot, thiscall (slot, club, excluded staff), ret 0xc. The frame: ebp = sp - 4,
 * E = ((sp - 4) & ~7) - 0x114 is the esp of the body ([esp + n] below is E + n). Locals are C variables (vNN for
 * [esp + 0xNN]); g_mem gets only what a callee or a runtime hook reads: E + 0x10 (this, read by the turbo wrapper
 * of 0x669340), E + 0x8c (the row count, read by the prefetch hooks), the bsearch keys E + 0x18 and E + 0x4c, and
 * the out pointers E + 0x2c (0x840d80), E + 0x7c (0x84b6f0), E + 0x5c, E + 0x98, E + 0xb0 (Date::sub_days) and the
 * object E + 0xb8 (0x85e410, 0x864550). The SEH frame (fs:[0], 0x83f3ad..0x83f3b4, put back at each return) is not
 * made: fs:[0] ends as it began, and an unwinding through native code stops the program (nx_call).
 * Reads: the slot (+0 type, +1 position mask word, +3 minimum score, +7 budget, +0xb, +0xf, +0x13, +0x17, +0x24
 * flags), the club (+0, +0x53 nation, +0x57, +0x80 reputation, +0xcf, +0x1b3 seven staff pointers), the manager
 * (this +0, +0x10, the position lists +0x18 and +0x58, the counts +0x98), the rows (12 bytes: staff id, -, key +8),
 * the staff records [0xae23bc] + id * 0x6e (+0, +0x18, +0x1a, +0x22, +0x24, +0x28, +0x39, +0x3d, +0x3e, +0x40,
 * +0x52, +0x61, +0x69), the links [0xae2d0c] + id * 0x4f + 0xb, the contracts (+4, +0xc, +0x35, +0x45, +0x4e, +0x4f),
 * the clubs [0xae23b4] + i * 0x245, the dates 0xae2c90, 0xae2c92, the constants 0x967880..0x96f8b8, 0x9cf244..0x9cf4a8,
 * 0xadadfc, 0xae2364, 0xae2a38, 0xb63c98, 0xb63d28, 0xb67a44, 0xb6b7c8, 0xb7431c, 0xb74448, 0xde1f54.
 * Writes: [0xae1080] (the contract of get_contract, where the original stores it), slot +0xf (the chosen staff id
 * or -1), slot +0x24 bit 0 (the retry as a loan, 0x840d43), and all that the callees write.
 * Random calls: 0x83fff4, 0x840049, 0x840610, 0x8406a4, 0x8406ef, 0x840704, 0x840760, 0x84095e, 0x840980,
 * 0x840a11, 0x840b0e, 0x840b23, 0x840cea, 0x840d1c, 0x840d28, all through c_0090cfc0 with the original's sp. */
#include "native.h"
#include "market_par.h"

/* g_mem in a local: g_mem never changes, and the compiler would load it again after each store (no strict
 * aliasing in this build). Each function below starts with M. */
#undef NR8
#undef NR16
#undef NR32
#undef NW8
#undef NW16
#undef NW32
#undef NRF32
#undef NRF64
#undef NWF32
#undef NWF64
#define NR8(a) rd8(M, (a))
#define NR16(a) rd16(M, (a))
#define NR32(a) rd32(M, (a))
#define NW8(a, v) wr8(M, (a), (v))
#define NW16(a, v) wr16(M, (a), (v))
#define NW32(a, v) wr32(M, (a), (v))
#define NRF32(a) rdf32(M, (a))
#define NRF64(a) rdf64(M, (a))
#define NWF32(a, v) wrf32(M, (a), (v))
#define NWF64(a, v) wrf64(M, (a), (v))

NATIVE_IMPL(0083bd00);
NATIVE_IMPL(0084b230);
NATIVE_IMPL(0083f3a0);

/* The recompiled callees outside the set. */
void f_0085e410(void), f_00669340(void), f_0085fa00(void), f_00946464(void), f_008d0040(void), f_004d0c60(void);
void f_004d42d0(void), f_004d1600(void), f_008ce990(void), f_00754740(void), f_00864550(void), f_005968d0(void);
void f_007875e0(void), f_00587220(void);

/* ---- 0x83bd00 ---- */
uint32_t n_0083bd00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{
    uint8_t *const M = g_mem;
    (void)sp, (void)ra, (void)ecx;
    uint32_t eax = (uint32_t)(int32_t)(int16_t)a1, t;   /* 0x83bd00 movsx eax, word [esp+4] */
    int32_t v = (int32_t)eax;
#define AL(k) return (eax & 0xffffff00u) | (k)
    if (v > 0x140) goto l8a;                             /* 0x83bd05..0x83bd0a */
    if (v == 0x140) AL(0xe);                             /* 0x83bd0c je 0x83be0b */
    if (v > 0x84) goto l5c;                              /* 0x83bd12..0x83bd17 */
    if (v == 0x84) AL(2);                                /* 0x83bd19 je 0x83bd57 */
    eax -= 1;                                            /* 0x83bd1b dec eax */
    if (eax > 0x3f) AL(0xe);                             /* 0x83bd1c..0x83bd1f ja */
    t = NR32(NR8(eax + 0x83be3cu) * 4u + 0x83be1cu);     /* 0x83bd25..0x83bd2d */
    switch (t) {
    case 0x83bd34u: AL(0);
    case 0x83bd39u: AL(1);
    case 0x83bd3eu: AL(0x11);
    case 0x83bd43u: AL(0x13);
    case 0x83bd48u: AL(0x12);
    case 0x83bd4du: AL(0x15);
    case 0x83bd52u: AL(0x14);
    case 0x83be0bu: AL(0xe);
    default: native_fatal(0x83bd2du, "bad jump");
    }
l5c:
    eax += 0xffffff78u;                                  /* 0x83bd5c */
    if (eax > 0x98) AL(0xe);                             /* 0x83bd61..0x83bd66 */
    t = NR32(NR8(eax + 0x83be9cu) * 4u + 0x83be7cu);     /* 0x83bd6c..0x83bd74 */
    switch (t) {
    case 0x83bd7bu: AL(5);
    case 0x83bd80u: AL(8);
    case 0x83bd85u: AL(0xb);
    case 0x83bdc5u: AL(6);
    case 0x83bdcau: AL(4);
    case 0x83bdcfu: AL(9);
    case 0x83bdf5u: AL(0xc);
    case 0x83be0bu: AL(0xe);
    default: native_fatal(0x83bd74u, "bad jump");
    }
l8a:
    if (v > 0x410) goto ld4;                             /* 0x83bd8a..0x83bd8f */
    if (v == 0x410) AL(9);                               /* 0x83bd91 */
    if (v > 0x220) goto lb2;                             /* 0x83bd93..0x83bd98 */
    if (v == 0x220) AL(0xc);                             /* 0x83bd9a */
    eax -= 0x204; if (!eax) AL(4);                       /* 0x83bd9c..0x83bda1 */
    eax -= 4; if (!eax) AL(6);                           /* 0x83bda3..0x83bda6 */
    eax -= 8; if (!eax) AL(9);                           /* 0x83bda8..0x83bdab */
    AL(0xe);                                             /* 0x83bdad */
lb2:
    eax -= 0x240; if (!eax) AL(0xe);                     /* 0x83bdb2..0x83bdb7 */
    eax -= 0x1c4; if (!eax) AL(4);                       /* 0x83bdb9..0x83bdbe */
    eax -= 4; if (eax) AL(0xe);                          /* 0x83bdc0..0x83bdc3 */
    AL(6);
ld4:
    if (v > 0x808) goto lff;                             /* 0x83bdd4..0x83bdd9 */
    if (v == 0x808) AL(7);                               /* 0x83bddb */
    eax -= 0x420; if (!eax) AL(0xc);                     /* 0x83bddd..0x83bde2 */
    eax -= 0x20; if (!eax) AL(0xe);                      /* 0x83bde4..0x83bde7 */
    eax -= 0x3c4; if (eax) AL(0xe);                      /* 0x83bde9..0x83bdee */
    AL(3);
lff:
    eax -= 0x810; if (!eax) AL(0xa);                     /* 0x83bdff..0x83be04 */
    eax -= 0x10; if (!eax) AL(0xd);                      /* 0x83be06..0x83be09 */
    AL(0xe);
#undef AL
}

/* ---- 0x84b230 ---- */
uint32_t n_0084b230(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t club, uint32_t a2, uint32_t status)
{
    uint8_t *const M = g_mem;
    (void)sp, (void)ra, (void)ecx, (void)a2;             /* a2 is not read */
    uint32_t i = (uint32_t)(int32_t)(int8_t)status - 1u; /* 0x84b230..0x84b235 */
    if (i > 5) return 0xffffffffu;                       /* 0x84b237..0x84b23a, 0x84b303 */
    int32_t rep = (int16_t)NR16(club + 0x80);
    switch (NR32(0x84b30cu + i * 4u)) {                  /* 0x84b240 */
    case 0x84b247u: {
        uint32_t nat = NR32(club + 0x53);                /* 0x84b247..0x84b250 */
        if (nat) {
            uint32_t n = NR32(nat);
            if (n == NR32(0x9cf360u) || n == NR32(0x9cf2e4u) || n == NR32(0x9cf488u))   /* 0x84b252..0x84b26c */
                return (uint32_t)(rep * 550);            /* 0x84b26e..0x84b284 */
            if (n == NR32(0x9cf314u) || n == NR32(0x9cf300u))                          /* 0x84b287..0x84b29d */
                return (uint32_t)(rep * 475);            /* 0x84b29f..0x84b2b2 */
        }
        return (uint32_t)(rep * 330);                    /* 0x84b2b5..0x84b2c9 */
    }
    case 0x84b2ccu: return (uint32_t)(rep * 550);        /* 0x84b2cc..0x84b2e6 */
    case 0x84b2e9u: return (uint32_t)(rep * 110);        /* 0x84b2e9..0x84b300 */
    case 0x84b303u: return 0xffffffffu;
    default: native_fatal(0x84b240u, "bad jump");
    }
}

/* ---- 0x83f3a0 ---- */

/* The x87 compare tests: C0 is set when st0 < src or unordered, C0 | C3 when st0 <= src or unordered. */
#define C0(a, b) (!((a) >= (b)))
#define C03(a, b) (!((a) > (b)))

static inline double cst(uint32_t a) { uint8_t *const M = g_mem; return NRF64(a); }

/* The club of a contract: [0xae23b4] + [c + 4] * 0x245 (0x83fc79..0x83fc8c and the copies). */
static inline uint32_t club_of(uint32_t c) { uint8_t *const M = g_mem; return NR32(0xae23b4u) + NR32(c + 4u) * 0x245u; }

/* The link byte of a staff member: [0xae2d0c] + [staff] * 0x4f + 0xb (0x83fb44..0x83fb53 and the copies). */
static inline uint8_t link_b(uint32_t staff) { uint8_t *const M = g_mem; return NR8(NR32(0xae2d0cu) + NR32(staff) * 0x4fu + 0xbu); }

/* The stack image (native_leaves.c): before each call the native code writes the return address and the arguments
 * where the original pushes them, and sets ebx, esi and edi as the original has them, so that the callee pushes the
 * same words. The game reads such leftover stack bytes later. */
static inline void stk(uint32_t sp, uint32_t ra, int k, const uint32_t *a)
{
    uint8_t *const M = g_mem;
    NW32(sp, ra);
    for (int i = 0; i < k; i++) NW32(sp + 4u + 4u * (uint32_t)i, a[i]);
}
static inline void K(uint32_t b, uint32_t s, uint32_t d) { cpu.ebx = b; cpu.esi = s; cpu.edi = d; }

/* A call of a set function with the stack words written first. */
#define CC(fn, sp, ra, ecx, ...)                                                                               \
    ({ const uint32_t a_[] = {__VA_ARGS__}; stk((sp), (ra), (int)(sizeof a_ / 4), a_);                         \
       c_##fn((sp), (ra), (ecx), __VA_ARGS__); })

/* _ftol 0x945640 called at esp S (crt.c ftol_host): push ebp, the control word, the truncating word, fistp qword. */
static inline int64_t ftol_s(uint32_t S, uint32_t ra, double v)
{
    uint8_t *const M = g_mem;
    int64_t r = n_ftol64(v);
    NW32(S, ra);
    NW32(S - 4u, cpu.ebp);
    NW16(S - 6u, fpu.cw);
    NW16(S - 8u, (uint16_t)(fpu.cw | 0x0c00u));
    wr64(M, S - 0x10u, (uint64_t)r);
    return r;
}

/* CONTRACT_MANAGER::get_contract 0x4cf5a0 (ecx = [0xae1050], one push at E): sp = E - 8. */
static inline uint32_t gc(uint32_t E, uint32_t ra, uint32_t staff)
{
    uint8_t *const M = g_mem;
    return CC(004cf5a0, E - 8u, ra, NR32(0xae1050u), staff);
}

/* human_manager_is_human_club 0x600a50 (cdecl, 5 pushes at E): sp = E - 0x18. */
static inline uint32_t human(uint32_t E, uint32_t ra, uint32_t club, uint32_t a2, uint32_t a3)
{
    uint8_t *const M = g_mem; (void)M;
    return CC(00600a50, E - 0x18u, ra, cpu.ecx, club, a2, a3, 0, 0);
}

/* utils_random with the caller's ecx (it pushes ecx). Gives the ecx of its return in *ecx_out: the word it pops. */
static inline uint32_t rnd(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t n, uint32_t *ecx_out)
{
    uint8_t *const M = g_mem;
    uint32_t r = CC(0090cfc0, sp, ra, ecx, n);
    if (ecx_out) *ecx_out = n ? NR32(sp - 4u) : ecx;
    return r;
}

/* The signed divisions by a constant of MSVC: (x * m >> 32) [+ x] >> s, plus the sign bit. */
static inline int32_t mdiv(int32_t x, int32_t m, int add, int s)
{
    uint8_t *const M = g_mem; (void)M;
    int32_t h = (int32_t)(((int64_t)m * x) >> 32);
    if (add) h += x;
    h >>= s;
    return h + (int32_t)((uint32_t)h >> 31);
}

/* ---- the candidate loop on several cores (market_par.h) ----
 *
 * The rows of all lists of one call are cut into pieces of FILL_PIECE rows. A worker runs the loop of n_0083f3a0 over a
 * piece, from the best value that the call starts with, and writes down what the loop would do to the game. The game
 * process then goes through these notes in the order of the rows and keeps the best value of all, so a note counts
 * only when it also beats the pieces before it. */
#define FILL_PIECE 256u
#define FILL_MIN 192u                  /* fewer rows than this stay in the game process */
#define FILL_LISTS 16u
#define FILL_NOTES 60u
enum { FN_PICK, FN_NEWS, FN_ROLL, FN_SERIAL };
typedef struct { uint32_t kind, staff, value, x; uint64_t bits; } FillNote;
typedef struct { uint32_t n; FillNote note[FILL_NOTES]; MpNotes updates; } FillRes;
typedef struct {
    uint32_t sp, ecx, slot, club, excl, seed, nlist;
    uint32_t v14, v20, v28, v2c, v44, v48, v58, v68, v78, v7c, v84, v88, v94;
    double v6c;
    uint8_t v0e, v0f, v33;
    struct { uint32_t rows, n; } list[FILL_LISTS];
    uint32_t cur, row, end;            /* the list and its rows of this run */
} FillJob;
static FillRes *fill_res;              /* a worker: the notes of the piece */
static uint32_t fill_row, fill_row_n;  /* a worker: the row that runs, the notes before it */

static void fill_note(uint32_t kind, uint32_t staff, uint32_t value, uint32_t x, double d)
{
    FillNote *n = &fill_res->note[fill_res->n];
    if (fill_res->n >= FILL_NOTES - 1u) mp_bail();         /* the last one is for the bail itself */
    n->kind = kind; n->staff = staff; n->value = value; n->x = x;
    memcpy(&n->bits, &d, 8);
    fill_res->n++;
}
static int fill_parallel(FillJob *j);

/* ---- the rows that the loop gives up for certain ----
 * The original makes its dear tests (contract, work permits, future transfer) before cheap ones that turn most of the
 * same players away: of 22.5 million player rows in three days, 3 million come to their value. All of these tests only
 * read, and a row that fails one of them changes nothing, so a job looks at the cheap ones first and the loop gets the
 * rows that are left. It makes all its tests again, so a row that passes here is still the loop's to decide. The idea
 * (reject before the dear tests) is from the Rust port of the game, cm0102-rust (MIT). */
typedef struct {
    int on;
    uint32_t E, club, cn, mgr, home;
    double price;
    int32_t dv, div, base;             /* 0x83fef1, 0x8400b4 or 0x8400c6, 0x84000e or 0x840059 */
    int16_t rep, floor;
    uint8_t player, loan, young, region, middling;
} Gate;

static void gate_make(Gate *g, const FillJob *j, uint32_t E)
{
    uint8_t *const M = g_mem;
    const uint8_t b = NR8(j->slot + 0x24u), t = b & 0x1e;
    const uint32_t cn = NR32(j->club + 0x53u), mgr = NR32(j->club + 0xcfu), q = mgr ? NR32(mgr + 0x69u) : 0;
    const int low = t == 0xa || t == 0xc;
    *g = (Gate){.E = E, .club = j->club, .cn = cn, .mgr = mgr, .home = NR32(0x9cf458u),
                .price = (double)(int32_t)NR32(j->slot + 7u), .dv = (int16_t)j->v28,
                .div = q ? 0x19 - (int8_t)NR8(q + 0x22u) : 15, .base = low ? 0xabe : 0xcb2,
                .rep = (int16_t)NR16(j->club + 0x80u), .floor = low ? 0x6d6 : 0xabe,
                .player = j->v14 != 0, .loan = b & 1, .young = t == 0xa, .region = cn ? NR8(cn + 0x75u) : 0};
    g->middling = cn && g->rep < 0x109a && (int8_t)NR8(cn + 0x85u) < 0xc;
    /* A human's club on holiday looks at the scouts' list (0x83faaa..0x83fb14): the loop does all of it. */
    g->on = g->dv && g->div && !j->v84 && !(j->v14 && human(E, 0x83fab8u, j->club, 1, 1));
}

static inline int32_t most3(int32_t a, int32_t b, int32_t c) { a = a > b ? a : b; return a > c ? a : c; }

/* Puts the rows from..to-1 of a list that the loop must decide in out, and gives their number. Each step takes the
 * rows that the last one left, so that a row's records are on their way to the cache when the next step reads them. */
static uint32_t gate_rows(const Gate *g, const FillJob *j, uint32_t rows, uint32_t from, uint32_t to, uint32_t *out)
{
    uint8_t *const M = g_mem;
    const uint32_t people = NR32(0xae23bcu), links = NR32(0xae2d0cu), id0 = NR32(g->club);
    const double part = cst(0x968de8u);
    const int priced = g->player && !g->loan;
    uint32_t n = 0, k = 0;
    for (uint32_t row = from; row < to; row++) {
        const uint32_t rowp = rows + row * 12u, id = NR32(rowp), staff = people + id * 0x6eu;
        if (priced && C0(g->price, (double)(int32_t)NR32(rowp + 8u) * part)) continue;           /* 0x83fb93 */
        __builtin_prefetch(M + staff);
        __builtin_prefetch(M + (uint32_t)(staff + 0x6du));
        __builtin_prefetch(M + (uint32_t)(links + id * 0x4fu + 0xbu));
        out[n++] = row;
    }
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t row = out[i], staff = people + NR32(rows + row * 12u) * 0x6eu, at = NR32(staff + 0x39u),
                       sn = NR32(staff + 0x1au), pl = NR32(staff + 0x61u), np = NR32(staff + 0x69u);
        const uint8_t link = link_b(staff), work = NR8(staff + 0x3du);
        if (work == 5 || NR8(staff + 0x28u) == 5 || at == g->club || (link & 0xf) >= 0xa) continue;
        if (!g->player) { if (!np) continue; }
        else if (work != 0xb || !pl || (link & 0x30) == 0x10 || (g->young && (int8_t)NR8(staff + 0x18u) > 0x17)) continue;
        if (sn) __builtin_prefetch(M + sn), __builtin_prefetch(M + (uint32_t)(sn + 0x75u));
        if (at) __builtin_prefetch(M + (uint32_t)(at + 0x53u)), __builtin_prefetch(M + (uint32_t)(at + 0x81u));
        __builtin_prefetch(M + (uint32_t)((g->player ? pl : np) + 9u));
        out[k++] = row;
    }
    n = k;
    k = 0;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t row = out[i], staff = people + NR32(rows + row * 12u) * 0x6eu, at = NR32(staff + 0x39u),
                       sn = NR32(staff + 0x1au), pl = NR32(staff + 0x61u), an = at ? NR32(at + 0x53u) : 0;
        const int8_t age = (int8_t)NR8(staff + 0x18u);
        const int32_t sum = (int32_t)(NR32(staff) + id0);                                        /* 0x83fee7 */
        if (g->player && sn && NR32(sn) == g->home) continue;                                    /* 0x83fb5d */
        if (sum % g->dv == 0) goto left;
        if (g->cn == sn || NR8(staff + 0x22u) || (at && an == g->cn)) {                          /* 0x840060 */
            if (!g->player || g->loan || age >= 0x14 || (int16_t)NR16(pl + 9u) >= 0xcb2 ||
                (at && (int16_t)NR16(at + 0x80u) >= 0xcb2) || sum % g->div == 0) goto left;
            continue;
        }
        if (g->player && (int16_t)NR16(pl + 0xdu) < g->floor) continue;                          /* 0x83ffb9, 0x84000e */
        if (g->cn && sn && NR8(sn + 0x75u) != g->region) {                                       /* 0x83ff55 */
            if (g->rep < 0xabe) continue;
            if (g->middling && (!at || (an && NR8(an + 0x75u) != g->region))) continue;
        }
        /* 0x5407e0 gives one of these three or the mean of two of them, and the number it must reach is base or more. */
        const uint32_t f = g->player ? pl + 9u : NR32(staff + 0x69u) + 8u;
        if (most3((int16_t)NR16(f), (int16_t)NR16(f + 2u), (int16_t)NR16(f + 4u)) < g->base) continue;
        if (age < 0x17 && pl && (int16_t)NR16(pl + 0xdu) < 0xcb2 && CC(0053d980, g->E - 0x10u, 0x83ff3bu, 0, staff, g->cn, 1))
            continue;                                                                            /* 0x83ff2c */
        {
            const uint32_t ra = g->base == 0xcb2 ? 0x83ffecu : 0x840041u;
            const int32_t rp = (int16_t)CC(005407e0, g->E - 0x10u, ra, g->mgr, staff, g->mgr, !g->player);
            if (rp < g->base) continue;
            mp_stream_item(j->seed, j->cur << 24 | row);  /* the loop sets it again for this row */
            if (rp < (int32_t)rnd(g->E - 0x14u, ra + 0xdu, 0, 0x7d0, NULL) + g->base) continue;
        }
    left:
        out[k++] = row;
        {                                                /* the contract, and the flags that 0x8cca10 reads */
            const uint32_t id = NR32(staff);
            const int32_t link = (int32_t)NR32(links + id * 0x4fu);
            __builtin_prefetch(M + (uint32_t)(NR32(NR32(0xde1f54u) + 0x86eu) + id * 8u));
            if (link >= 0) __builtin_prefetch(M + (uint32_t)(NR32(NR32(0xae1050u)) + (uint32_t)link * 0x50u));
        }
    }
    return k;
}

static uint32_t fill_core(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t slot, uint32_t club, uint32_t excl,
                          FillJob *job)
{
    uint8_t *const M = g_mem;
    (void)ra;
    const uint32_t this_ = ecx;
    const uint32_t A = (sp - 4u) & ~7u, E = A - 0x114u, SEH = A - 12u;
    const uint32_t B0 = cpu.ebx, S0 = cpu.esi, D0 = cpu.edi, P0 = cpu.ebp;
#define FW32(o, v) NW32(E + (o), (v))
#define FW8(o, v) NW8(E + (o), (v))
#define FWD(o, v) NWF64(E + (o), (v))
#define KK() K(rb, rs, rd)
    /* 0x83f3a0..0x83f3c3: push ebp, the SEH record (fs:[0] = esp), push ebx, esi, edi. */
    const uint32_t fs0 = job ? 0 : NR32(RT_FS_BASE);
    if (!job) {
        NW32(sp - 4u, P0);
        cpu.ebp = sp - 4u;                               /* the turbo wrappers read [ebp + 8] */
        NW32(A - 4u, 0xffffffffu);
        NW32(A - 8u, 0x9624a3u);
        NW32(SEH, fs0);
        NW32(RT_FS_BASE, SEH);
        FW32(8, B0);
        FW32(4, S0);
        FW32(0, D0);
    }
    /* rb, rs, rd, rc: ebx, esi, edi and ecx as the original has them (ecx where it is known). */
    uint32_t rb = B0, rs = S0, rd = D0, rc = ecx;
    uint32_t ret;
    /* The locals that a path may read before this call writes them start as the frame holds them. */
    uint32_t v2c = NR32(E + 0x2cu), v44 = NR32(E + 0x44u), v7c = NR32(E + 0x7cu);
    uint32_t v14, v18 = 0, v1c = 0, v20, v24 = 0, v28, v40, v48, v58, v68, v78, v80, v84, v88, v8c, v90, v94;
    uint32_t v34 = 0;
    double v34d = 0, v5c = 0, v6c;
    uint8_t v0e, v0f, v33;
    uint32_t row0 = 0;
    Gate gate = {0};
    uint32_t left[FILL_PIECE], left_n = 0, left_i = 0;   /* a job: the rows that the gate left */

    if (job) {                                           /* a part of the rows; the frame is the one of the call */
        v14 = job->v14; v20 = job->v20; v28 = job->v28; v2c = job->v2c; v44 = job->v44; v48 = job->v48; v58 = job->v58;
        v68 = job->v68; v78 = job->v78; v7c = job->v7c; v84 = job->v84; v88 = job->v88; v94 = job->v94; v6c = job->v6c;
        v0e = job->v0e; v0f = job->v0f; v33 = job->v33;
        v90 = job->list[job->cur].rows;
        v8c = job->end; FW32(0x8c, v8c);
        row0 = job->row;
        gate_make(&gate, job, E);
        if (gate.on) {
            left_n = gate_rows(&gate, job, v90, row0, v8c, left);
            if (mp_dirty && !mp_settle()) mp_bail();
            if (!left_n) return 0;
            row0 = left[left_i++];
        }
        goto rows;
    }
    FW32(0x10, this_);                                   /* 0x83f3c4 */
    rd = 0;                                              /* 0x83f3c8..0x83f3d8 */
    v84 = 0; FW32(0x84, 0);
    v48 = 0; FW32(0x48, 0);
    KK();
    nx_call(f_0085e410, E - 4u, 0x83f3e1u, E + 0xb8u, 0, NULL);   /* 0x83f3ca..0x83f3dc the object at E + 0xb8 */
    rb = club;                                           /* 0x83f3e1 */
    FW32(0x110, 0);                                      /* 0x83f3e4..0x83f3f6 */
    v80 = 1; FW32(0x80, 1);
    v28 = 0x64; FW32(0x28, 0x64);
    uint32_t nat = NR32(club + 0x53u);                   /* 0x83f3fe */
    if (!nat) { ret = 0; goto out; }                     /* 0x83f401..0x83f403 */
    {
        KK();
        uint32_t k = nx_call(f_00669340, E - 8u, 0x83f40fu, cpu.ecx, 1, &nat);   /* 0x83f409..0x83f40a */
        uint8_t al = (uint8_t)k;
        rc = slot;                                       /* 0x83f40f */
        if (NR8(slot) != 0xb) { v80 = 0; FW32(0x80, 0); }   /* 0x83f415..0x83f418, 0x83f4d8 */
        else if ((int8_t)al >= 0 && (int8_t)al < 0x23) { /* 0x83f41e..0x83f428 */
            rs = (uint32_t)(int32_t)(int8_t)al * 72u;    /* 0x83f42e..0x83f43b */
            KK();
            uint32_t d = CC(0054c8e0, E - 0xcu, 0x83f449u, rs + 0xb63d8au, E + 0x5cu, 0x1c);   /* ..0x83f444 */
            uint32_t lo = NR32(d);                       /* 0x83f449..0x83f459 */
            FW32(0x4c, lo); FW32(0x50, NR32(d + 4u));
            rc = lo;
            FW8(0x110, 1);                               /* 0x83f465 */
            uint16_t ax = (uint16_t)(lo >> 16), dx = NR16(0xae2c92u);
            int earlier;                                 /* 0x83f45d..0x83f47f: the date before today */
            if (ax != dx) earlier = ax < dx;
            else earlier = (int16_t)lo < (int16_t)NR16(0xae2c90u);
            al = 1;
            if (earlier) {                               /* 0x83f481..0x83f4c8 */
                KK();
                d = CC(0054c8e0, E - 0xcu, 0x83f496u, rs + 0xb63d99u, E + 0x98u, 0x1c);
                lo = NR32(d);
                FW32(0x4c, lo); FW32(0x50, NR32(d + 4u));
                rc = lo;
                ax = (uint16_t)(lo >> 16); dx = NR16(0xae2c92u);
                int later;
                if (ax != dx) later = ax > dx;
                else later = (int16_t)lo > (int16_t)NR16(0xae2c90u);
                al = later ? 0 : 1;
            }
            FW8(0x110, 0);                               /* 0x83f4ce */
            if (al) { v80 = 0; FW32(0x80, 0); }          /* 0x83f4cc..0x83f4d8 */
        }
    }
    {                                                    /* 0x83f4df..0x83f534: the base of the divisor */
        uint16_t rep = NR16(club + 0x80u);
        rc = (rc & 0xffff0000u) | rep;
        if ((int16_t)rep < 0xdac) { v28 = (0x1789u - rc) << 2; FW32(0x28, v28); }
        else {
            uint32_t n = NR32(NR32(club + 0x53u));
            rc = NR32(0x9cf244u);
            if (n == rc || n == NR32(0x9cf338u) || n == NR32(0x9cf4a8u) || n == NR32(0x9cf2c0u) || n == NR32(0x9cf408u)) {
                v28 = 0x32; FW32(0x28, 0x32);
            }
        }
        rd = club + 0x1b3u;                              /* 0x83f534..0x83f53a */
        FW32(0x40, 7);
        for (uint32_t i = 7; i; i--) {                   /* 0x83f542..0x83f5b6 */
            uint32_t p = NR32(rd);
            if (p) {
                uint32_t s = NR32(p + 0x69u);
                if (s) {
                    KK();
                    uint32_t a = CC(00544410, E - 0xcu, 0x83f557u, rc, s, 6);   /* 0x83f54f..0x83f552 */
                    rc = NR32(rd);                                              /* 0x83f557 */
                    rs = (((rs & 0xffff0000u) | (uint16_t)(int16_t)(int8_t)a) << 1);   /* 0x83f55b, 0x83f563 */
                    uint32_t s2 = NR32(rc + 0x69u);
                    KK();
                    uint32_t b = CC(00544410, E - 0x14u, 0x83f56au, rc, s2, 5); /* 0x83f559..0x83f565 */
                    uint32_t eax = (b & 0xffff0000u) | (uint16_t)(int16_t)(int8_t)b;   /* 0x83f56a */
                    rc = 0x1eu - rs - eax;                                      /* 0x83f56e..0x83f578 */
                    v28 += rc; FW32(0x28, v28);
                }
            } else {
                uint32_t m = NR32(club + 0x57u);         /* 0x83f582..0x83f5a3 */
                v28 += (m && NR32(NR32(0xadadfcu) + NR32(m) * 4u)) ? 10u : 5u;
                FW32(0x28, v28);
            }
            rd += 4u;                                    /* 0x83f5aa..0x83f5b2 */
            FW32(0x40, i - 1u);
        }
        int32_t x = (int16_t)v28;                        /* 0x83f5b8..0x83f5cc */
        int32_t h = (int32_t)(((int64_t)0x66666667 * x) >> 32) >> 2;
        rc = (uint32_t)h >> 31;
        int32_t q = h + (int32_t)rc;
        v28 = (uint32_t)q; FW32(0x28, v28);
        if ((int16_t)q < 2) { v28 = 2; FW32(0x28, 2); } /* 0x83f5ce..0x83f5d8 */
    }
    {
        KK();
        uint32_t h = human(E, 0x83f5eeu, club, 0, 1);    /* 0x83f5e0..0x83f5f3 */
        if (h) { ret = h; goto out; }
        KK();
        uint32_t e = human(E, 0x83f605u, club, 1, 1);    /* 0x83f5f9..0x83f60a */
        if (e) {
            KK();
            v48 = CC(00600e90, E - 8u, 0x83f612u, rc, club);                  /* 0x83f60c..0x83f613 */
            FW32(0x48, v48);
            KK();
            uint32_t m = CC(0053ca90, E - 0xcu, 0x83f61cu, rc, club);          /* 0x83f612..0x83f617 */
            rc = NR32(0xb63c98u);
            KK();
            e = CC(005fd210, E - 8u, 0x83f62bu, rc, m);                        /* 0x83f61c..0x83f626 */
            if (e) {
                KK();
                m = CC(0053ca90, E - 8u, 0x83f635u, rc, club);                 /* 0x83f62f..0x83f630 */
                rc = NR32(0xb63c98u);
                KK();
                e = CC(005fea50, E - 0xcu, 0x83f646u, rc, 4, m);               /* 0x83f635..0x83f641 */
                if ((uint8_t)e == 1) { ret = e; goto out; }                     /* 0x83f646..0x83f648 */
            }
        }
        rs = slot;                                                              /* 0x83f64e */
        if (NR32(slot + 0x17u) != 0xffffffffu) { ret = e; goto out; }          /* 0x83f651..0x83f655 */
        KK();
        uint32_t nt = CC(0053b900, E - 8u, 0x83f661u, rc, club);               /* 0x83f65b..0x83f666 */
        if (nt) { ret = nt; goto out; }
        rc = cpu.ecx;
    }
    v88 = 0; FW32(0x88, 0);                              /* 0x83f670 */
    v68 = NR32(slot + 3u); FW32(0x68, v68);              /* 0x83f67a..0x83f681 */
    rc = (rc & 0xffff0000u) | NR16(slot + 1u);           /* 0x83f66c */
    KK();
    v94 = CC(0084b230, E - 0x10u, 0x83f691u, this_, club, rc, (NR8(slot + 0x24u) >> 1) & 0xf);   /* ..0x83f68c */
    FW32(0x94, v94);
    {                                                    /* 0x83f691..0x83f7b0: the reputation factor */
        uint32_t fin = NR32(0xae2a38u);
        rc = fin;
        double x, rep = (double)(int16_t)NR16(club + 0x80u);
        int mul = 1;
        x = rep;
        if (fin) {
            uint32_t n2 = NR32(club + 0x53u);
            if (n2) {
                uint32_t n = NR32(n2);
                if (n == NR32(0x9cf360u) || n == NR32(0x9cf2e4u) || n == NR32(0x9cf314u) || n == NR32(0x9cf300u) ||
                    n == NR32(0x9cf488u)) {
                    KK();
                    uint32_t f = CC(005a0590, E - 8u, 0x83f6e7u, fin, club);   /* 0x83f6e1..0x83f6e2 */
                    rc = f;
                    KK();
                    NW32(E - 4u, 0x83f6eeu);
                    int32_t band = (int8_t)c_005986b0(E - 4u, 0x83f6eeu, f);     /* 0x83f6e7..0x83f6ee */
                    int16_t r = (int16_t)NR16(club + 0x80u);
                    if (band == 1) {                     /* 0x83f73e..0x83f76f */
                        x = r > 0x186a ? rep * cst(0x96f8b0u) : rep * cst(0x96f8a8u);
                        mul = 0;
                    } else if (band == 2) {              /* 0x83f70b..0x83f73c */
                        x = r > 0x128e ? rep * cst(0x96f8b8u) : rep * cst(0x96f8b0u);
                        mul = 0;
                    }
                }
            }
        }
        FW32(0x20, (uint32_t)(int32_t)(int16_t)NR16(club + 0x80u));   /* the fild word of every path */
        if (mul) x = x * cst(0x96a618u);                 /* 0x83f791 */
        v6c = x;                                         /* 0x83f797 */
        if (C03(x, cst(0x967890u))) v6c = 1.0;           /* 0x83f79b..0x83f7b0 */
        FWD(0x6c, v6c);
    }
    {
        int32_t id = (int32_t)NR32(slot + 0x13u);        /* 0x83f7b8..0x83f7be */
        if (id > -1) {
            uint32_t staff = NR32(0xae23bcu) + (uint32_t)id * 0x6eu;   /* 0x83f7c4..0x83f7d2 */
            rs = staff;
            if (NR8(slot) != 0xb) { ret = slot; goto out; }            /* 0x83f7d5..0x83f7db */
            uint8_t b = (NR8(slot + 0x24u) >> 1) & 0xf;  /* 0x83f7e1..0x83f7e6 */
            uint32_t eax = (slot & 0xffffff00u) | b;
            if (b < 2) rd = 0x1902;                      /* 0x83f7e8..0x83f7ea, 0x83f81c */
            else if (b <= 3) {                           /* 0x83f7fb..0x83f815 */
                rd = 0x18c2;
                KK();
                eax = human(E, 0x83f80eu, club, 1, 1);
                if (eax) rd = 0x8118c2;
            } else if (b == 4) rd = 0x19c2;              /* 0x83f7f0..0x83f7f4 */
            else rd = 0x1902;
            rc = v48;                                    /* 0x83f821 */
            eax = (eax & 0xffff0000u) | NR16(slot + 1u); /* 0x83f82b */
            KK();
            uint32_t sel = CC(006e6340, E - 0x1cu, 0x83f838u, rc, staff, eax, rd, club, 0xffffffffu, v48);   /* ..0x83f833 */
            rd = sel;                                    /* 0x83f841 */
            v40 = sel; FW32(0x40, sel);                  /* 0x83f845 */
            rc = NR32(0xae1050u);
            KK();
            uint32_t c = CC(004cf5f0, E - 0xcu, 0x83f84eu, rc, staff, club);   /* 0x83f838..0x83f849 */
            int keep = 0;                                /* 1: skip to 0x83f87c */
            if (c) {                                     /* 0x83f84e..0x83f86e */
                uint32_t f = NR32(c + 0x45u);
                rc = f;
                if (!f) keep = 1;
                else if (!(f & 0x100) && !(f & 1)) {
                    rc = c;
                    KK();
                    uint32_t days = nx_call(f_0085fa00, E - 4u, 0x83f86au, c, 0, NULL);
                    rc = cpu.ecx;
                    if ((int16_t)days >= 0x16d) keep = 1;
                }
            }
            if (!keep && (int32_t)sel >= (int32_t)v68) { v40 = v68; FW32(0x40, v68); }   /* 0x83f870..0x83f878 */
            double a = (double)(int32_t)v68, m = (double)(int32_t)v40 * cst(0x9689b8u);   /* 0x83f87c..0x83f88a */
            FWD(0x4c, m);
            double st = C03(a, m) ? m : a;               /* 0x83f88e..0x83f89b */
            v68 = (uint32_t)ftol_s(E - 4u, 0x83f8a4u, st);   /* 0x83f89f..0x83f8a7 */
            FW32(0x68, v68);
            rs = slot;
        }
    }
    v58 = v68; FW32(0x58, v58);                          /* 0x83f8ab..0x83f8b3 */
    rc = v68;
    if (NR8(slot) == 0xb) {                              /* 0x83f8b7..0x83f8c9 */
        KK();
        v0f = (uint8_t)CC(0083bd00, E - 8u, 0x83f8c7u, this_, NR16(slot + 1u));
        rc = (rc & 0xffffff00u) | v0f;
    } else {
        v0f = 0xf;                                       /* 0x83f8cf */
        rc = (rc & 0xffffff00u) | 0xf;
    }
    FW8(0xf, v0f);
    v20 = NR32(slot + 7u);                               /* 0x83f8d8..0x83f8e4 */
    if ((int32_t)v20 <= 1) v20 = 1;
    FW32(0x20, v20);
    v14 = NR8(slot) == 0xb;                              /* 0x83f8ec..0x83f8fd */
    rd = v14;
    FW32(0x14, v14);
    v33 = (NR8(slot + 0x24u) & 1) && v14;                /* 0x83f8f7..0x83f90c */
    FW8(0x33, v33);
    if (excl) {                                          /* 0x83f911..0x83f96d */
        rs = this_;
        uint32_t list = NR32(this_);
        if (list) {
            FW32(0x18, NR32(excl));
            FW32(0x1c, club ? NR32(club) : 0xffffffffu);
            uint32_t args[5] = {E + 0x18u, list, NR32(this_ + 0x10u), 8, 0x757ea0u};
            KK();
            uint32_t r = nx_call(f_00946464, E - 0x18u, 0x83f952u, args[2], 5, args);   /* ecx = [esi + 0x10] */
            if (r) {
                KK();
                CC(00843e10, E - 0x14u, 0x83f96du, this_, excl, club, 3, (r & 0xffffff00u) | (v14 == 0));
            }
            rc = (cpu.ecx & 0xffffff00u) | v0f;          /* 0x83f96d */
        }
    }
    {                                                    /* 0x83f971..0x83f9b6: the positions to look at */
        uint8_t cl = v0f, al;
        switch (cl) {
        case 0x11: al = 1; v0e = 4; break;
        case 0x12: al = 8; v0e = 0xd; break;
        case 0x13: al = 5; v0e = 7; break;
        case 0x15: al = 0xb; v0e = 0xd; break;
        case 0x14: al = 0xe; v0e = 0xe; break;
        default: al = cl; v0e = cl; break;
        }
        FW8(0xe, v0e);
        rc = (rc & 0xffffff00u) | v0e;                   /* 0x83f9bc */
        rb = (rb & 0xffffff00u) | al;                    /* 0x83f9c0 */
        v0f = al; FW8(0xf, al);                          /* 0x83f9bc..0x83f9c8 */
        if ((int8_t)al > (int8_t)v0e) goto after_lists;
    }
    v78 = (uint32_t)(int32_t)(int8_t)v33 << 4;           /* 0x83f9ce..0x83f9d6 */
    rs = v78;
    FW32(0x78, v78);
    if (market_par_on()) {
        FillJob j = {.sp = sp, .ecx = ecx, .slot = slot, .club = club, .excl = excl, .v14 = v14, .v20 = v20, .v28 = v28,
                     .v2c = v2c, .v44 = v44, .v48 = v48, .v58 = v58, .v68 = v68, .v78 = v78, .v7c = v7c, .v84 = v84,
                     .v88 = v88, .v94 = v94, .v6c = v6c, .v0e = v0e, .v0f = v0f, .v33 = v33};
        if (fill_parallel(&j)) {
            v88 = j.v88; FW32(0x88, v88);
            v58 = j.v58; FW32(0x58, v58);
            v0f = v0e;
            goto pick;
        }
    }
    for (;;) {                                           /* 0x83f9da: each position */
        int32_t p = (int8_t)v0f;
        uint32_t list = NR32(this_ + (uint32_t)(p + (int32_t)v78) * 4u + 0x18u);
        v90 = list; FW32(0x90, list);
        rc = this_;
        if (NR32(list) == 0xffffffffu) goto pick;        /* 0x83f9ef..0x83f9f2 */
        v8c = NR32(this_ + (uint32_t)p * 4u + 0x98u);    /* 0x83f9f8..0x83fa07 */
        FW32(0x8c, v8c);                                 /* the prefetch hooks read it */
        v40 = 0; FW32(0x40, 0);
        rc = 0;
    rows:
        if ((int32_t)v8c > 0) for (uint32_t row = row0;;) { /* 0x83fa25: each row */
            if (mp_worker) fill_row = row, fill_row_n = fill_res->n;
            if (!gate.on) rt_shortlist_prefetch(v90, row, E), rt_future_flag_prefetch(v90, row, E);
            v34 = 0; FW32(0x34, 0);                      /* 0x83fa28 */
            const uint32_t rowp = v90 + row * 12u;       /* 0x83fa25..0x83fa33 */
            rb = rowp;
            v24 = rowp; FW32(0x24, rowp);
            const uint32_t staff = NR32(0xae23bcu) + NR32(rowp) * 0x6eu;   /* 0x83fa37..0x83fa47 */
            rs = staff;
            uint32_t c, r;
            rc = NR32(staff) * 11u;                      /* 0x83fa39..0x83fa3c */
            if (staff == excl) goto next;                /* 0x83fa4a..0x83fa4f */
            rc = NR32(0xae2364u) - 0x10u;
            if ((int32_t)NR32(staff) >= (int32_t)rc) goto next;   /* 0x83fa55..0x83fa62 */
            if (NR8(staff + 0x3du) == 5 || NR8(staff + 0x28u) == 5) goto next;          /* 0x83fa68..0x83fa76 */
            if (NR32(staff + 0x69u)) {                   /* 0x83fa7c..0x83fa95 */
                rc = NR32(0xb67a44u);
                if (rc) {
                    KK();
                    if ((uint8_t)CC(0069fc60, E - 8u, 0x83fa93u, rc, staff)) goto next;
                    rc = cpu.ecx;
                }
            }
            if (v14) {                                   /* 0x83fa9b..0x83faa1 */
                rd = club;                               /* 0x83faa7 */
                KK();
                if (human(E, 0x83fab8u, club, 1, 1)) {   /* 0x83faaa..0x83fabd */
                    KK();
                    uint32_t m = CC(0053ca90, E - 8u, 0x83fac5u, rc, club);
                    rc = NR32(0xb63c98u);
                    KK();
                    if (CC(005fd210, E - 8u, 0x83fad4u, rc, m)) {   /* 0x83fac5..0x83fad6 */
                        KK();
                        m = CC(0053ca90, E - 8u, 0x83fadeu, rc, club);
                        rc = NR32(0xb74448u);
                        KK();
                        uint32_t sh = CC(007f7490, E - 0xcu, 0x83faeeu, rc, staff, m);   /* ..0x83faee */
                        rb = sh;
                        v84 = sh; FW32(0x84, sh);        /* 0x83faf1 */
                        KK();
                        m = CC(0053ca90, E - 8u, 0x83fafdu, rc, club);
                        rc = NR32(0xb63c98u);
                        KK();
                        uint32_t o = CC(005fea50, E - 0xcu, 0x83fb0eu, rc, 4, m);   /* ..0x83fb09 */
                        if ((uint8_t)o == 2 && !sh) goto next;                       /* 0x83fb0e..0x83fb14 */
                        rb = rowp;                       /* 0x83fb1a */
                    }
                }
                if (NR8(staff + 0x3du) != 0xb) goto next;                                       /* 0x83fb1e..0x83fb22 */
                if (NR32(staff + 0x24u) && NR8(staff + 0x28u) == 5) goto next;                  /* 0x83fb28..0x83fb33 */
                if (!NR32(staff + 0x61u)) goto next;                                            /* 0x83fb39..0x83fb3e */
                rc = (rc & 0xffffff00u) | (link_b(staff) & 0x30);                               /* 0x83fb53..0x83fb57 */
                if ((link_b(staff) & 0x30) == 0x10) goto next;                                  /* 0x83fb44..0x83fb5d */
                if (NR32(staff + 0x1au) && NR32(NR32(staff + 0x1au)) == NR32(0x9cf458u)) goto next;   /* ..0x83fb73 */
                uint8_t b = NR8(slot + 0x24u);                                                  /* 0x83fb79..0x83fb7c */
                rc = (rc & 0xffffff00u) | (b & 0x1e);
                if ((b & 0x1e) == 0xa && (int8_t)NR8(staff + 0x18u) > 0x17) goto next;          /* 0x83fb7f..0x83fb8d */
                if (!(b & 1)) {                                                                 /* 0x83fb93..0x83fbad */
                    double key = (double)(int32_t)NR32(rowp + 8u) * cst(0x968de8u);
                    if (C0((double)(int32_t)NR32(slot + 7u), key)) goto next;
                } else if (!NR32(staff + 0x39u) || (int32_t)NR32(rowp + 8u) > 0) {             /* 0x83fbb8..0x83fbd7 */
                    KK();
                    if (!CC(00544590, E - 0xcu, 0x83fbd2u, rc, staff, 0)) goto next;
                    rc = cpu.ecx;
                }
            } else {                                     /* 0x83fbdf: a staff slot */
                if (!NR32(staff + 0x69u)) goto next;
                rc = NR32(0xae1050u);
                KK();
                c = gc(E, 0x83fbf6u, staff);             /* 0x83fbea..0x83fbfa */
                rd = c;
                v34 = c; FW32(0x34, c);
                int32_t owed = 0;
                if (c && (NR8(c + 0x35u) & 0x3f) == 2) { /* 0x83fbfe..0x83fc2a: days left x the weekly wage / 7 */
                    KK();
                    uint32_t days = nx_call(f_0085fa00, E - 4u, 0x83fc10u, c, 0, NULL);
                    int32_t t = (int32_t)rt_infl_days_pay((uint32_t)(int32_t)(int16_t)days, NR32(c + 0xcu));
                    int32_t h = (int32_t)(((int64_t)(int32_t)0x92492493u * t) >> 32) + t;
                    h >>= 2;
                    rc = (uint32_t)h >> 31;
                    owed = h + (int32_t)rc;
                }
                if (owed >= (int32_t)NR32(slot + 7u)) goto next;                                /* 0x83fc2e..0x83fc34 */
                rc = club;
                uint32_t lim = rt_infl_pay((uint32_t)(((int32_t)(int16_t)NR16(club + 0x80u) + 0x1f4) * 10));   /* ..0x83fc4c */
                if (owed > (int32_t)lim) goto next;                                             /* 0x83fc4e..0x83fc50 */
            }
            /* 0x83fc56 */
            rc = club;
            if (NR32(staff + 0x39u) == club) goto next;
            rc = NR32(0xae1050u);
            KK();
            c = gc(E, 0x83fc70u, staff);                 /* 0x83fc64..0x83fc96 */
            NW32(0xae1080u, c);
            if (c) rc = NR32(0xae23b4u) + NR32(c + 4u);
            if ((c ? club_of(c) : 0) == club) goto next;
            rc = (rc & 0xffffff00u) | (link_b(staff) & 0xf);
            if ((link_b(staff) & 0xf) >= 0xa) goto next; /* 0x83fc9c..0x83fcb5 */
            if (v14 && NR32(staff + 0x39u)) {            /* 0x83fcbb..0x83fccc */
                KK();
                uint32_t d = CC(0054c8e0, E - 0xcu, 0x83fce9u, 0xae2c90u, E + 0xb0u, 0xc8);   /* 0x83fcd2..0x83fce4 */
                uint32_t lo = NR32(d);                   /* 0x83fce9..0x83fcfd */
                FW32(0xa8, lo); FW32(0xac, NR32(d + 4u));
                rc = lo;
                uint16_t dx = (uint16_t)(lo >> 16), ax = NR16(staff + 0x40u);
                int before;                              /* 0x83fd04..0x83fd1a */
                if (dx != ax) before = dx < ax;
                else before = (int16_t)lo < (int16_t)NR16(staff + 0x3eu);
                if (before) {                            /* 0x83fd1c..0x83fd51 */
                    rc = NR32(0xae1050u);
                    KK();
                    c = gc(E, 0x83fd28u, staff);
                    v34 = c; FW32(0x34, c);
                    if (c) {
                        rc = c;
                        if ((NR8(c + 0x4fu) & 0xf0) != 0x70) {
                            rc = NR32(c + 0x45u);
                            if (!rc) {
                                KK();
                                if (!CC(00544520, E - 0xcu, 0x83fd4cu, rc, staff, 0)) goto next;
                                rc = cpu.ecx;
                            }
                        }
                    }
                }
            }
            if (link_b(staff) & 0xf) {                   /* 0x83fd57..0x83fd6c */
                uint32_t list = NR32(this_);             /* 0x83fd6e..0x83fd76 */
                rc = list;
                if (list) {                              /* 0x83fd78..0x83fdae */
                    FW32(0x4c, NR32(staff));
                    FW32(0x50, club ? NR32(club) : 0xffffffffu);
                    uint32_t args[5] = {E + 0x4cu, list, NR32(this_ + 0x10u), 8, 0x757ea0u};
                    KK();
                    if (nx_call(f_00946464, E - 0x18u, 0x83fda9u, list, 5, args)) goto next;
                }
            }
            KK();
            r = CC(0084b180, E - 0x10u, 0x83fdc8u, this_, staff, NR32(staff + 0x39u), club);   /* 0x83fdb4..0x83fdc3 */
            if (!(uint8_t)r && !rt_ai_loan_permit(NR8(slot + 0x24u))) goto next;             /* 0x83fdc8..0x83fdca */
            rc = NR32(0xde1f54u);
            KK();
            r = CC(008c7560, E - 0x10u, 0x83fde2u, rc, staff, club, 1);                      /* 0x83fdd0..0x83fddd */
            rc = cpu.ecx;
            if (!(!r || rt_ai_loan_type(NR8(slot + 0x24u)))) {                               /* 0x83fde2..0x83fde4 */
                uint8_t t = NR8(slot + 0x24u) & 0x1e;    /* 0x83fde6..0x83fdf8 */
                if (t != 2 && t != 4 && t != 6) goto next;
            }
            if (NR8(slot + 0x24u) & 1) {                 /* 0x83fdfe..0x83fe26 */
                if (!NR32(staff + 0x39u)) goto next;
                uint32_t args[3] = {club, staff, 0};
                KK();
                if (!nx_call(f_008d0040, E - 0x10u, 0x83fe24u, NR32(0xde1f54u), 3, args)) goto next;
                rc = cpu.ecx;
            }
            if (NR8(slot + 0x24u) & 1) {                 /* 0x83fe2c..0x83febc */
                rc = NR32(0xae1050u);
                KK();
                c = gc(E, 0x83fe45u, staff);
                NW32(0xae1080u, c);
                if (c && club_of(c)) {
                    rc = NR32(0xae1050u);
                    KK();
                    c = gc(E, 0x83fe74u, staff);
                    NW32(0xae1080u, c);
                    if (c) rc = NR32(c + 4u) * 145u;
                    KK();
                    if (human(E, 0x83fea5u, c ? club_of(c) : 0, 0, 1)) {
                        rc = NR32(0xae1050u);
                        KK();
                        c = gc(E, 0x83feb8u, staff);
                        if (!(NR8(c + 0x4eu) & 2)) goto next;
                    }
                }
            }
            rc = NR32(0xde1f54u);
            KK();
            if (CC(008cca10, E - 0xcu, 0x83fed0u, rc, staff, 0)) goto next;   /* 0x83fec2..0x83fed2 */
            if (job) mp_stream_item(job->seed, job->cur << 24 | row);
            if (!v84) {                                  /* 0x83fed8..0x83fee1 */
                rb = club;                               /* 0x83fee7 */
                const int32_t sum = (int32_t)(NR32(staff) + NR32(club));   /* 0x83feea..0x83feee, edi */
                rd = (uint32_t)sum;
                int32_t dv = (int16_t)v28;               /* 0x83fef1..0x83fefd */
                rc = (uint32_t)dv;
                if (!dv) native_fatal(0x83fef9u, "divide error");
                if (sum % dv == 0) goto valued;
                uint32_t cn = NR32(club + 0x53u);        /* 0x83ff03..0x83ff26 */
                rc = cn;
                uint32_t e39 = NR32(staff + 0x39u);
                if (cn == NR32(staff + 0x1au) || NR8(staff + 0x22u) || (e39 && NR32(e39 + 0x53u) == cn)) {
                    /* 0x840060 */
                    if (!v14) goto staff_score;
                    if (NR8(slot + 0x24u) & 1) goto valued;                  /* 0x84006c..0x840073 */
                    uint32_t pp = NR32(staff + 0x61u);
                    if (!pp) goto valued;                                    /* 0x840075..0x84007a */
                    rc = 0xcb2;
                    if ((int16_t)NR16(pp + 9u) >= 0xcb2) goto valued;        /* 0x84007c..0x840085 */
                    if (e39 && (int16_t)NR16(e39 + 0x80u) >= 0xcb2) goto valued;   /* 0x840087..0x840095 */
                    if ((int8_t)NR8(staff + 0x18u) >= 0x14) goto valued;     /* 0x840097..0x84009b */
                    uint32_t mg = NR32(club + 0xcfu), q;                     /* 0x84009d..0x8400d4 */
                    if (mg && (q = NR32(mg + 0x69u)) != 0) {
                        int32_t d2 = 0x19 - (int8_t)NR8(q + 0x22u);
                        rc = (uint32_t)d2;
                        if (!d2) native_fatal(0x8400bcu, "divide error");
                        if (sum % d2) goto next;
                    } else {
                        rc = 0xf;
                        if (sum % 15) goto next;
                    }
                    goto valued;
                }
                if ((int8_t)NR8(staff + 0x18u) < 0x17) {                    /* 0x83ff2c..0x83ff4f */
                    KK();
                    if (CC(0053d980, E - 0x10u, 0x83ff3bu, rc, staff, cn, 1)) {
                        uint32_t pp = NR32(staff + 0x61u);
                        if (pp && (int16_t)NR16(pp + 0xdu) < 0xcb2) goto next;
                    }
                }
                {                                        /* 0x83ff55..0x83ffa3 */
                    rc = club;
                    uint32_t cn2 = NR32(club + 0x53u), sn = NR32(staff + 0x1au);
                    rd = cn2;
                    if (cn2 && sn) {
                        uint8_t dl = NR8(cn2 + 0x75u);
                        rb = (rb & 0xffffff00u) | NR8(sn + 0x75u);   /* 0x83ff69 */
                        if (dl != NR8(sn + 0x75u)) {
                            int16_t cx = (int16_t)NR16(club + 0x80u);
                            rc = (rc & 0xffff0000u) | (uint16_t)cx;
                            if (cx < 0xabe) goto next;
                            uint32_t e = NR32(staff + 0x39u), en = 0;
                            int far = 1;                 /* 1: 0x83ff95 */
                            if (e) {
                                en = NR32(e + 0x53u);
                                if (!en || NR8(en + 0x75u) == dl) far = 0;
                            }
                            if (far && cx < 0x109a && (int8_t)NR8(cn2 + 0x85u) < 0xc) goto next;
                        }
                    }
                }
                uint8_t t = NR8(slot + 0x24u) & 0x1e;    /* 0x83ffa9..0x83ffb7 */
                if (t != 0xa && t != 0xc) {
                    if (v14 && (int16_t)NR16(NR32(staff + 0x61u) + 0xdu) < 0xabe) goto next;   /* 0x83ffb9..0x83ffca */
                    KK();
                    int32_t rp = (int16_t)CC(005407e0, E - 0x10u, 0x83ffecu, rc, staff, NR32(club + 0xcfu), v14 == 0);
                    rd = (uint32_t)rp;
                    KK();
                    int32_t rr = (int32_t)rnd(E - 0x14u, 0x83fff9u, cpu.ecx, 0x7d0, &rc) + 0xcb2;   /* 0x83ffec..0x840009 */
                    if (rp < rr) goto next;
                } else {                                 /* 0x84000e..0x84005e */
                    if (v14 && (int16_t)NR16(NR32(staff + 0x61u) + 0xdu) < 0x6d6) goto next;
                    KK();
                    int32_t rp = (int16_t)CC(005407e0, E - 0x10u, 0x840041u, NR32(club + 0xcfu), staff, NR32(club + 0xcfu),
                                             v14 == 0);
                    rd = (uint32_t)rp;
                    KK();
                    int32_t rr = (int32_t)rnd(E - 0x14u, 0x84004eu, cpu.ecx, 0x7d0, &rc) + 0xabe;
                    if (rp < rr) goto next;
                }
            }
        valued:                                          /* 0x8400da */
            if (v14) {                                   /* 0x8400e2..0x84010d */
                KK();
                uint32_t pv = CC(00840d80, E - 0x1cu, 0x840100u, this_, club, staff, slot, E + 0x2cu, v58, 1);
                v2c = NR32(E + 0x2cu);
                rc = v2c;
                v18 = pv; v1c = (uint32_t)((int32_t)pv >> 31);
                FW32(0x18, v18); FW32(0x1c, v1c);
            } else {
            staff_score:                                 /* 0x84010f..0x84013a */
                rb = club;
                KK();
                v2c = CC(0069d1b0, E - 0x14u, 0x84012cu, NR32(0xb67a44u), staff, club, NR32(club + 0xcfu),
                         (rc & 0xffffff00u) | NR8(slot));
                FW32(0x2c, v2c);
                rc = v2c;
                v18 = NR32(staff + 0x52u); v1c = (uint32_t)((int32_t)v18 >> 31);
                FW32(0x18, v18); FW32(0x1c, v1c);
            }
            if ((int32_t)v2c < (int32_t)v68) goto next;                     /* 0x84013e..0x840142 */
            if ((int32_t)v2c < (int32_t)(v58 + 0xffffd8f0u)) goto next;     /* 0x840148..0x840153 */
            rc = slot;
            if (!(NR8(slot + 0x24u) & 1)) {              /* 0x840159..0x840161: a transfer */
                rc = NR32(0xae1050u);
                KK();
                c = gc(E, 0x840173u, staff);             /* 0x840167..0x840194 */
                NW32(0xae1080u, c);
                uint32_t sc = c ? club_of(c) : 0;
                if (c) rc = NR32(0xae23b4u) + NR32(c + 4u);
                rd = sc;
                rb = v14;                                /* 0x840196 */
                int64_t price = (int64_t)((uint64_t)v1c << 32 | v18);
                if (v14 && sc) {                         /* 0x84019a..0x84025b */
                    rc = NR32(0xae2a38u);
                    KK();
                    if (CC(005a0590, E - 8u, 0x8401b6u, rc, sc)) {
                        rc = NR32(0xae2a38u);
                        KK();
                        if (NR8(CC(005a0590, E - 8u, 0x8401cau, rc, sc) + 0x165u) == 1) {
                            int32_t v;
                            KK();
                            if (human(E, 0x8401e5u, sc, 0, 1)) {                         /* 0x8401d7..0x84022e */
                                uint32_t args[5] = {staff, sc, 0, 0xffffffffu, 0};
                                KK();
                                int32_t ap = (int32_t)nx_call(f_004d0c60, E - 0x18u, 0x8401ffu, NR32(0xae1050u), 5, args);
                                rc = v1c;
                                if (price < (int64_t)ap) { v = (int32_t)v18; FW32(0x60, v1c); }
                                else {
                                    KK();
                                    v = (int32_t)nx_call(f_004d0c60, E - 0x18u, 0x84022du, NR32(0xae1050u), 5, args);
                                    rc = cpu.ecx;
                                    FW32(0x60, (uint32_t)(v >> 31));
                                }
                            } else {                                                        /* 0x840234..0x840252 */
                                int32_t ap = (int32_t)NR32(staff + 0x52u);
                                rc = v1c;
                                if (price < (int64_t)ap) { v = (int32_t)v18; FW32(0x60, v1c); }
                                else { v = ap; FW32(0x60, (uint32_t)(ap >> 31)); }
                            }
                            v18 = (uint32_t)v; v1c = (uint32_t)(v >> 31);                  /* 0x840256..0x84025b */
                            FW32(0x18, v18); FW32(0x1c, v1c);
                        }
                    }
                }
                if (!v34) {                              /* 0x84025f..0x840273 */
                    rc = NR32(0xae1050u);
                    KK();
                    v34 = gc(E, 0x840273u, staff);
                    FW32(0x34, v34);
                }
                if (rb) {                                /* 0x840277..0x8402a7 */
                    rb = club;
                    KK();
                    uint32_t cd = CC(0084b6f0, E - 0x14u, 0x840296u, this_, slot, v34, club, E + 0x7cu);
                    v7c = NR32(E + 0x7cu);
                    v44 = cd ? 1 : 0;
                } else {
                    rb = club;
                    v44 = 0;
                }
                FW32(0x44, v44);
                uint32_t fee;                            /* edi, 0x8402af..0x840307 */
                if (sc && !v44) {
                    if (!v14) fee = NR32(staff + 0x52u);
                    else {
                        KK();
                        if (human(E, 0x8402d6u, sc, 0, 1)) {
                            uint32_t args[3] = {sc, club, staff};
                            KK();
                            fee = nx_call(f_004d42d0, E - 0x10u, 0x8402ebu, NR32(0xae1050u), 3, args);
                        } else {
                            uint32_t args[6] = {sc, club, staff, 0, 1, 1};
                            KK();
                            fee = nx_call(f_004d1600, E - 0x1cu, 0x840303u, NR32(0xae1050u), 6, args);
                        }
                        rc = cpu.ecx;
                    }
                } else
                    fee = 0;
                rd = fee;
                v34 = fee; FW32(0x34, fee);              /* 0x840309..0x840323 */
                if (v7c && v44) {
                    rc = v44;
                    if ((int32_t)v7c < (int32_t)fee) { fee = v34 = v7c; rd = fee; FW32(0x34, fee); }
                }
                if (v14) {                               /* 0x840327..0x8404a9 */
                    rc = NR32(0xae1050u);
                    KK();
                    c = gc(E, 0x84033fu, staff);
                    NW32(0xae1080u, c);
                    if (c) rc = NR32(0xae23b4u) + NR32(c + 4u);
                    if (c && club_of(c) && !v44) {
                        int64_t fee64 = (int32_t)fee, pr = (int64_t)((uint64_t)v1c << 32 | v18);
                        rb = fee; rd = (uint32_t)((int32_t)fee >> 31);   /* 0x84037e..0x84038b */
                        rc = v1c;
                        v24 = 0; FW32(0x24, 0);          /* 0x840376..0x840399 */
                        if (fee64 > pr) {
                            uint8_t t = NR8(slot + 0x24u) & 0x1e;                    /* 0x84039f..0x8403b7 */
                            if (t == 0xa || (t == 8 && (int8_t)NR8(staff + 0x18u) < 0x1c)) {
                                v24 = (uint32_t)(int32_t)(int16_t)NR16(club + 0x80u);   /* 0x8403bd..0x8403c7 */
                                FW32(0x24, v24);
                                double x = ((double)(int32_t)v24 * cst(0x96f8a0u) + cst(0x968968u)) * (double)pr;
                                double L = rt_infl_fee_d(cst(0x96a650u));            /* 0x8403e1..0x8403fa */
                                double y = C0(L, x) ? rt_infl_fee_d(cst(0x96a650u)) : x;
                                int64_t df64 = fee64 - pr;                            /* 0x8403fa..0x84041b */
                                FW32(0xa0, (uint32_t)df64); FW32(0xa4, (uint32_t)((uint64_t)df64 >> 32));
                                double df = (double)df64;
                                v5c = df; FWD(0x5c, df);
                                double rr;
                                if (C0(df, y)) rr = df;                               /* 0x84041f..0x84042c */
                                else if (C0(rt_infl_fee_d(cst(0x96a650u)), x))        /* 0x840432..0x840443 */
                                    rr = rt_infl_fee_d(cst(0x96a650u));
                                else
                                    rr = x;
                                v24 = (uint32_t)ftol_s(E - 4u, 0x84044eu, rr);         /* 0x840449..0x84044e */
                                FW32(0x24, v24);
                            }
                        }
                        rc = NR32(0xae1050u);
                        KK();
                        c = gc(E, 0x84045eu, staff);     /* 0x840452..0x84047f */
                        NW32(0xae1080u, c);
                        uint32_t cc = c ? club_of(c) : 0;
                        uint32_t off = v24 + v18;        /* 0x840481..0x840496 */
                        KK();
                        uint32_t resp = CC(0084af00, E - 0x24u, 0x8404a1u, this_, cc, staff, off,
                                           (uint32_t)((int32_t)off >> 31), club, fee,
                                           (uint32_t)((int32_t)fee >> 31), 0);
                        if ((uint8_t)resp == 2) goto next;                           /* 0x8404a1..0x8404a3 */
                        fee = v34;                       /* 0x8404a9 */
                        rd = fee;
                    }
                }
                if (v94 != 0xffffffffu && (int32_t)fee > (int32_t)v94) goto next;   /* 0x8404ad..0x8404bb */
                if (!v14) goto chance;                   /* 0x8404c1..0x8404c7 */
                {                                        /* 0x8404cd..0x840584: the score by the price */
                    rc = v1c;
                    rd = v18;                            /* 0x8404d3 */
                    int64_t d = (int64_t)(int32_t)fee - (int64_t)((uint64_t)v1c << 32 | v18);
                    FW32(0x98, (uint32_t)d); FW32(0x9c, (uint32_t)((uint64_t)d >> 32));
                    double st = (double)d / ((double)(int32_t)v20 * v6c);
                    st = cst(0x967890u) - st;            /* 0x8404fb */
                    if (!C03(st, cst(0x967890u))) st = st * cst(0x968a80u) + cst(0x968f80u);   /* 0x840501..0x840514 */
                    double Aa = cst(0x967898u), Bb = cst(0x968930u);
                    if (!C03(Aa, st)) st = Aa;           /* 0x84051a..0x84052b */
                    else if (C0(Bb, st)) st = Bb;        /* 0x840533..0x840544 */
                    v2c = (uint32_t)ftol_s(E - 4u, 0x840555u, (double)(int32_t)v2c * st);   /* 0x84054a..0x84055e */
                    FW32(0x2c, v2c);
                    rc = NR32(0xb63d28u);
                    KK();
                    uint32_t inj = CC(0062ed70, E - 8u, 0x840567u, rc, staff);   /* 0x840555..0x840562 */
                    if (inj) {                           /* 0x840567..0x840584 */
                        int32_t w = (int16_t)NR16(inj + 0x2cu);
                        if (w > 0xf) {
                            rc = (uint32_t)((w - 0xf) * (w - 0xf));
                            v2c -= rc;
                            FW32(0x2c, v2c);
                        }
                    }
                }
            } else {                                     /* 0x840586: a loan */
                uint32_t a8 = ((v58 + 0xffffd8f0u) & 0xffffff00u) | 1u;   /* eax of 0x840148..0x84015f */
                KK();
                uint32_t resp = CC(0084af00, E - 0x24u, 0x8405a7u, this_, NR32(staff + 0x39u), staff, v18, v1c, club,
                                   0xffffffffu, 0xffffffffu, a8);
                if ((uint8_t)resp == 2) goto next;       /* 0x8405a7..0x8405a9 */
                rc = NR32(0xb63d28u);
                KK();
                uint32_t inj = CC(0062ed70, E - 8u, 0x8405bbu, rc, staff);   /* 0x8405af..0x8405b6 */
                if (inj) {                               /* 0x8405bb..0x8405e6 */
                    int32_t w = (int16_t)NR16(inj + 0x2cu);
                    if (w > 0xa) {
                        uint32_t a = (uint32_t)((0xa - w) * (w - 0xa));
                        v2c += a * 200u;
                        rc = v2c;
                        FW32(0x2c, v2c);
                    }
                }
            }
            if (v14) {                                   /* 0x8405ea..0x840608 */
                uint32_t args[4] = {staff, club, 0, 0};
                KK();
                if (!nx_call(f_008ce990, E - 0x14u, 0x840606u, NR32(0xde1f54u), 4, args)) goto next;
                rc = cpu.ecx;
            }
        chance: {                                        /* 0x84060e */
            KK();
            uint32_t rr = rnd(E - 8u, 0x840615u, rc, 0x11, &rc) + 0x5c;
            v24 = rr; FW32(0x24, rr);
            int64_t sc64 = ftol_s(E - 4u, 0x840632u, (double)(int32_t)rr * cst(0x967898u) * (double)(int32_t)v2c);
            v2c = (uint32_t)sc64; FW32(0x2c, v2c);
            rc = v58;
            if ((int32_t)v2c <= (int32_t)v58) goto roll;  /* 0x840632..0x84063c */
            uint8_t b = NR8(slot + 0x24u);
            rd = slot; rb = club;                        /* 0x84064a..0x84064d, 0x84066f..0x840672 */
            KK();
            if (v14)                                     /* 0x840642..0x84066d */
                v34d = CC(00846920, E - 0x1cu, 0x84066du, this_, staff, club, 1, b & 1u,
                          (v58 & 0xffffff00u) | ((b >> 1) & 0xfu), 0);
            else                                         /* 0x84066f..0x840682 */
                v34d = CC(00844780, E - 0x18u, 0x840687u, this_, staff, club, 1,
                          ((uint32_t)((uint64_t)sc64 >> 32) & 0xffffff00u) | NR8(slot), 0);
            rc = SEH;                                    /* its SEH exit leaves ecx = our record */
            FWD(0x34, v34d);
            b = NR8(slot + 0x24u);                       /* 0x840687..0x84069c */
            if (!(b & 1) && v14) {
                KK();
                uint32_t r20 = rnd(E - 8u, 0x8406a9u, rc, 0x14, &rc);   /* 0x8406a2..0x8406a9 */
                v24 = r20; FW32(0x24, r20);
                double t = cst(0x968e58u) - (double)(int32_t)r20 * cst(0x967880u);   /* 0x8406b0..0x8406ba */
                if (C03(t, v34d)) {                      /* 0x8406c0..0x8406c9 */
                    int32_t w = (int16_t)NR16(NR32(staff + 0x61u) + 0xbu);   /* 0x8406cf..0x8406ef */
                    int32_t hh = (int32_t)(((int64_t)0x1b4e81b5 * w) >> 32) >> 4;
                    rc = (uint32_t)hh >> 31;
                    KK();
                    if (rnd(E - 8u, 0x8406f4u, rc, (uint32_t)(0x4f - (hh + (int32_t)rc)), &rc)) goto fee_done;
                    KK();
                    int32_t r3 = (int32_t)rnd(E - 8u, 0x840709u, rc, 0x7d0, &rc) + 0x1388;   /* 0x8406ff..0x840711 */
                    rc = NR32(staff + 0x61u);
                    if ((int16_t)NR16(NR32(staff + 0x61u) + 0xbu) <= r3) {   /* 0x840714..0x84071a */
                        uint32_t e = NR32(staff + 0x39u);                    /* 0x84071c..0x840736 */
                        if (!e) goto fee_done;
                        KK();
                        if (!human(E, 0x840731u, e, 0, 1)) goto fee_done;
                    }
                    uint32_t eax;                        /* 0x840738..0x840786 */
                    rc = v44;
                    if (v44) { v18 = 0; v1c = 0; eax = 0; FW32(0x18, 0); FW32(0x1c, 0); }
                    else {
                        double pr = (double)(int64_t)((uint64_t)v1c << 32 | v18);
                        v5c = pr; FWD(0x5c, pr);
                        uint32_t k = (uint32_t)ftol_s(E - 4u, 0x84075fu, pr * cst(0x968928u));
                        KK();
                        uint32_t r4 = rnd(E - 8u, 0x840765u, rc, k, &rc);
                        v24 = r4; FW32(0x24, r4);
                        eax = (uint32_t)ftol_s(E - 4u, 0x840781u, (double)(int32_t)r4 + v5c * cst(0x969040u));
                        v18 = eax; v1c = (uint32_t)((int32_t)eax >> 31);
                        FW32(0x18, v18); FW32(0x1c, v1c);
                    }
                    uint64_t bits;                       /* 0x84078a..0x84079d */
                    memcpy(&bits, &v34d, 8);
                    uint32_t args[5] = {staff, club, eax, (uint32_t)bits, (uint32_t)(bits >> 32)};
                    if (mp_worker) fill_note(FN_NEWS, staff, v2c, eax, v34d);
                    else {
                        KK();
                        nx_call(f_00754740, E - 0x18u, 0x8407a2u, NR32(0xb6b7c8u), 5, args);
                        rc = cpu.ecx;
                    }
                }
            }
        fee_done:
            if (C0(v34d, cst(0x968e58u))) goto roll;     /* 0x8407a2..0x8407b1 */
            {
                uint8_t bl = NR8(slot + 0x24u);          /* 0x8407b7..0x8407cc */
                rb = (rb & 0xffffff00u) | bl;
                if (!(bl & 1) && v14) {
                    int32_t rep = (int16_t)NR16(club + 0x80u);           /* 0x8407d2..0x8407d9 */
                    rd = v1c;
                    rc = (uint32_t)rep;
                    int64_t pr = (int64_t)((uint64_t)v1c << 32 | v18);
                    uint8_t kind;
                    uint32_t pp;
                    if (pr > (int64_t)(rep * 1250) && (bl & 0x1e) != 2) kind = 1;        /* 0x8407e0..0x840808 */
                    else if (pr > (int64_t)(rep * 750) && (bl & 0x1e) < 4) kind = 2;     /* 0x84080a..0x840832 */
                    else if ((bl & 0x1e) == 0xa && (pp = NR32(staff + 0x61u)) != 0 &&    /* 0x840834..0x840871 */
                             (int8_t)NR8(staff + 0x18u) > 0x14 && (int8_t)NR8(staff + 0x18u) < 0x18 &&
                             (int16_t)NR16(club + 0x80u) < 0x109a && (int16_t)NR16(pp + 0xbu) - 0x2ee > rep)
                        kind = 3;
                    else
                        kind = (bl >> 1) & 0xf;          /* 0x840873..0x840878 */
                    v48 = (v48 & 0xffffff00u) | kind;
                    FW8(0x48, kind);
                    rd = v48;                            /* 0x84087c..0x840893 */
                    rb = club;
                    uint32_t args[6] = {staff, club, 0, rd, 0xb, 0};
                    KK();
                    double fv = nx_call_f(f_00864550, E - 0x1cu, 0x840898u, E + 0xb8u, 6, args);
                    uint32_t ecx_after = cpu.ecx;
                    float f24 = (float)fv;               /* 0x84089d fstp dword [esp+0x28] */
                    NWF32(E + 0x24u, f24);
                    uint8_t b = NR8(slot + 0x24u);       /* 0x840898..0x8408b4 */
                    KK();
                    double st = CC(00846920, E - 0x1cu, 0x8408b9u, this_, staff, club, 0, 0,
                                   (ecx_after & 0xffffff00u) | ((b >> 1) & 0xfu), 0);
                    if (C0(st, cst(0x967880u))) st = cst(0x967880u);     /* 0x8408b9..0x8408cc */
                    else {                               /* 0x8408ce..0x8408e5: a5 is read as a byte only */
                        b = NR8(slot + 0x24u);
                        KK();
                        st = CC(00846920, E - 0x1cu, 0x8408eau, this_, staff, club, 0, 0, (b >> 1) & 0xfu, 0);
                    }
                    st = cst(0x968e38u) / st;            /* 0x8408ea */
                    if (C0(st, cst(0x9689d8u))) st = NRF32(0x96a32cu);   /* 0x8408f0..0x8408ff */
                    st = st * (double)f24;               /* 0x840905 */
                    v5c = st; FWD(0x5c, st);             /* 0x840912 */
                    rc = NR32(0xae2a38u);
                    KK();
                    NW32(E - 4u, rd);                    /* 0x84090f..0x840911 push edi, esi, ebx */
                    NW32(E - 8u, staff);
                    uint32_t f = CC(005a0590, E - 0x10u, 0x84091bu, rc, club);   /* 0x840909..0x840916 */
                    uint32_t a2[2] = {staff, rd};
                    KK();
                    uint32_t mw = nx_call(f_005968d0, E - 0xcu, 0x840922u, f, 2, a2);       /* 0x84091b..0x84091d */
                    rc = cpu.ecx;
                    v24 = mw; FW32(0x24, mw);
                    if (C0((double)(int32_t)mw * cst(0x968978u), v5c)) goto next;           /* 0x840922..0x840939 */
                }
            }
            if (mp_worker) fill_note(FN_PICK, staff, v2c, 0, 0);
            v88 = staff; FW32(0x88, staff);              /* 0x84093f..0x84094a */
            v58 = v2c; FW32(0x58, v58);
            rc = v2c;
        }
        roll: {                                          /* 0x84094e */
            uint32_t k = (uint32_t)ftol_s(E - 4u, 0x84095du, (double)(int32_t)v2c * cst(0x968940u));
            KK();
            uint32_t r = rnd(E - 8u, 0x840963u, rc, k, &rc);
            rc = v58;
            if ((int32_t)r <= (int32_t)v58) goto next;   /* 0x84095d..0x84096c */
            if (!v14) goto next;                         /* 0x840972..0x840978 */
            if (mp_worker) {
                fill_note(FN_ROLL, staff, r, 0, 0);
                goto next;
            }
            KK();
            uint32_t r6 = rnd(E - 8u, 0x840985u, rc, 6, &rc);   /* 0x84097e..0x840995 */
            if ((int32_t)(int8_t)NR8(staff + 0x18u) >= (int32_t)(0x1c - r6)) goto next;
            rc = NR32(0xae1050u);
            KK();
            c = gc(E, 0x8409a7u, staff);                 /* 0x84099b..0x8409cc */
            NW32(0xae1080u, c);
            if (c) rc = NR32(c + 4u) * 145u;
            if (!c || !club_of(c)) goto next;
            if (!NR32(staff + 0x39u)) goto next;         /* 0x8409d2..0x8409d7 */
            rc = NR32(0xae1050u);
            KK();
            c = gc(E, 0x8409e9u, staff);                 /* 0x8409dd..0x840a0a */
            NW32(0xae1080u, c);
            uint32_t sc = c ? club_of(c) : 0;
            if (c) rc = NR32(c + 4u) * 145u;
            rd = sc;
            KK();
            uint32_t r7 = rnd(E - 8u, 0x840a16u, rc, 0x3e8, &rc); /* 0x840a0c..0x840a33 */
            int32_t lim = (int32_t)(r7 + (uint32_t)(int32_t)(int16_t)NR16(sc + 0x80u) + 0x7d0u);
            rc = (uint32_t)(int32_t)(int16_t)NR16(club + 0x80u);
            if ((int16_t)NR16(club + 0x80u) <= lim) goto next;
            rc = NR32(0xae1050u);
            KK();
            c = gc(E, 0x840a41u, staff);                 /* 0x840a35..0x840a62 */
            NW32(0xae1080u, c);
            uint32_t cc = c ? club_of(c) : 0;
            KK();
            if (!nx_call(f_007875e0, E - 8u, 0x840a70u, NR32(0xb7431cu), 1, &cc)) goto next;   /* 0x840a64..0x840a72 */
            uint32_t a2[2] = {staff, club};              /* 0x840a74..0x840a7e */
            KK();
            nx_call(f_00587220, E - 0xcu, 0x840a7eu, cpu.ecx, 2, a2);
            rc = cpu.ecx;
        }
        next:                                            /* 0x840a81 */
            if (mp_dirty && !mp_settle()) mp_bail();
            row = gate.on ? left_i < left_n ? left[left_i++] : v8c : row + 1u;
            v40 = row; FW32(0x40, row);
            rc = v8c;
            if ((int32_t)row >= (int32_t)v8c) break;     /* 0x840a85..0x840a93 */
        }
        if (job) {
            job->v58 = v58; job->v88 = v88;
            return 0;
        }
        rs = v78;                                        /* 0x840a99..0x840aad */
        v0f = (uint8_t)(v0f + 1);
        rb = (rb & 0xffffff00u) | v0f;
        FW8(0xf, v0f);
        if ((int8_t)v0f > (int8_t)v0e) break;
    }
pick:                                                    /* 0x840ab3: the best candidate */
    rb = v88;
    if (v88) {
        const uint32_t best = v88;
        rd = club; rs = slot;                            /* 0x840ac2..0x840ac5 */
        NW32(slot + 0xfu, NR32(best));                   /* 0x840ac8..0x840ad0 */
        KK();
        ret = CC(008423f0, E - 0xcu, 0x840ad8u, this_, best, club);   /* 0x840aca..0x840ad3 */
        if (NR8(slot + 0x24u) & 1) goto out;             /* 0x840ad8..0x840adc */
        if (!v14) { ret = 0; goto out; }                 /* 0x840ae2..0x840ae8 */
        int32_t w = (int16_t)NR16(NR32(best + 0x61u) + 0xbu);   /* 0x840aee..0x840b18 */
        int32_t hh = (int32_t)(((int64_t)0x1b4e81b5 * w) >> 32) >> 5;
        rc = (uint32_t)(0x25 - (hh + (int32_t)((uint32_t)hh >> 31)));
        KK();
        ret = rnd(E - 8u, 0x840b13u, rc, rc, &rc);
        if (ret) goto out;
        KK();
        int32_t r2 = (int32_t)rnd(E - 8u, 0x840b28u, rc, 0x7d0, &rc) + 0x1388;   /* 0x840b1e..0x840b39 */
        if ((int16_t)NR16(NR32(best + 0x61u) + 0xbu) <= r2) {
            uint32_t e = NR32(best + 0x39u);             /* 0x840b3b..0x840b59 */
            if (!e) { ret = 0; goto out; }
            KK();
            ret = human(E, 0x840b54u, e, 0, 1);
            if (!ret) goto out;
        }
        KK();
        uint32_t c = gc(E, 0x840b6bu, best);             /* 0x840b5f..0x840b97 */
        NW32(0xae1080u, c);
        rs = c && (NR8(c + 0x35u) & 0x3f) != 5 ? club_of(c) : 0;
        KK();
        uint32_t c2 = gc(E, 0x840ba5u, best);            /* 0x840b99..0x840bb4 */
        KK();
        uint32_t cd = CC(0084b6f0, E - 0x14u, 0x840bb9u, this_, slot, c2, club, E + 0x7cu);
        v44 = cd; FW32(0x44, cd);
        v7c = NR32(E + 0x7cu);
        if (rs && !cd) {                                 /* 0x840bb9..0x840c04 */
            KK();
            if (human(E, 0x840bd3u, rs, 0, 1)) {
                uint32_t args[3] = {rs, club, best};
                KK();
                rs = nx_call(f_004d42d0, E - 0x10u, 0x840be8u, NR32(0xae1050u), 3, args);
            } else {
                uint32_t args[6] = {rs, club, best, 0, 1, 1};
                KK();
                rs = nx_call(f_004d1600, E - 0x1cu, 0x840c00u, NR32(0xae1050u), 6, args);
            }
        } else
            rs = 0;
        if (v7c && v44 && (int32_t)v7c < (int32_t)rs) rs = v7c;   /* 0x840c06..0x840c1a */
        uint8_t b = NR8(slot + 0x24u);                   /* 0x840c1c..0x840c37: a5 is read as a byte only */
        KK();
        double j = CC(00846920, E - 0x1cu, 0x840c3cu, this_, best, club, 1, (slot & 0xffffff00u) | (b & 1u),
                      (b >> 1) & 0xfu, 0);
        uint64_t bits;                                   /* 0x840c3c..0x840c4b */
        memcpy(&bits, &j, 8);
        uint32_t args[5] = {best, club, rs, (uint32_t)bits, (uint32_t)(bits >> 32)};
        KK();
        ret = nx_call(f_00754740, E - 0x18u, 0x840c50u, NR32(0xb6b7c8u), 5, args);
        goto out;
    }
after_lists:                                             /* 0x840c67 */
    rs = slot;
    if (!v80) { ret = 0; goto clear; }
    {
        uint8_t al = NR8(slot + 0x24u);                  /* 0x840c79..0x840c96 */
        ret = al;
        if (al & 1) goto clear;
        if (NR32(slot + 0xfu) != 0xffffffffu) goto clear;
        ret = al & 0x1e;
        if (ret != 4 && ret != 6) goto clear;
        rb = club;                                       /* 0x840c9c */
        int16_t cx = (int16_t)NR16(club + 0x80u);        /* 0x840c9f..0x840cd0 */
        rc = (rc & 0xffff0000u) | (uint16_t)cx;
        FW32(0x78, (uint32_t)(int32_t)cx);
        double r = (double)cx, s = (double)(int32_t)NR32(slot + 0xbu);
        double x = (r * cst(0x96f898u) * r + cst(0x968e48u)) * (double)(int32_t)NR32(slot + 3u);
        if (!C0(x, s)) {
            if (!((int32_t)NR32(slot + 7u) < (int32_t)rt_infl_fee(0xc350u))) {   /* 0x840cd2..0x840cd9 */
                ret = NR32(club + 0x53u);                /* 0x840cdb..0x840ce6 */
                rc = NR32(0x9cf360u);
                if (NR32(ret) != rc) goto clear;
                KK();
                ret = rnd(E - 8u, 0x840cefu, rc, 2, &rc); /* 0x840ce8..0x840d09 */
                if (!ret) goto clear;
                cx = (int16_t)NR16(club + 0x80u);
                rc = (rc & 0xffff0000u) | (uint16_t)cx;
                if (cx <= 0xbb8 || cx >= 0x1770) goto clear;
            }
        }
        if (!NR8(NR32(club + 0x53u) + 0x11cu)) {         /* 0x840d0b..0x840d32 */
            KK();
            uint32_t r1 = rnd(E - 8u, 0x840d21u, rc, (uint32_t)(int32_t)cx, &rc);
            rd = r1;
            KK();
            ret = rnd(E - 0xcu, 0x840d2du, rc, 0x4e20, &rc);
            if ((int32_t)r1 <= (int32_t)ret) goto clear;
        }
        NW8(slot + 0x24u, NR8(slot + 0x24u) | 1);        /* 0x840d34..0x840d43: try again as a loan */
        KK();
        ret = CC(0083f3a0, E - 0x10u, 0x840d4bu, this_, slot, club, excl);
        goto out;
    }
clear:
    NW32(slot + 0xfu, 0xffffffffu);                      /* 0x840d62 */
out:                                                     /* 0x840d69: pop edi, esi, ebx, ebp; fs:[0] back */
    NW32(RT_FS_BASE, fs0);
    cpu.ebx = B0; cpu.esi = S0; cpu.edi = D0; cpu.ebp = P0;
    return ret;
#undef FW32
#undef FW8
#undef FWD
#undef KK
}

uint32_t n_0083f3a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t slot, uint32_t club, uint32_t excl)
{
    return fill_core(sp, ra, ecx, slot, club, excl, NULL);
}

/* One piece in a worker. */
static void fill_item(const void *arg, uint32_t i, void *res)
{
    static FillJob j;
    static uint32_t end;
    memcpy(&j, arg, sizeof j);
    fill_res = res;
    fill_res->n = 0;
    mp_notes = &fill_res->updates;
    mp_notes->n = 0;
    for (j.cur = 0; i >= (j.list[j.cur].n + FILL_PIECE - 1u) / FILL_PIECE; j.cur++)
        i -= (j.list[j.cur].n + FILL_PIECE - 1u) / FILL_PIECE;
    j.row = i * FILL_PIECE;
    end = j.row + FILL_PIECE < j.list[j.cur].n ? j.row + FILL_PIECE : j.list[j.cur].n;
    const Cpu c0 = cpu;
    const Fpu f0 = fpu;
    if (sigsetjmp(mp_jb, 0)) {                           /* the row fill_row cannot be decided here */
        mp_recover();
        cpu = c0; fpu = f0;
        fill_res->n = fill_row_n;
        FillNote *n = &fill_res->note[fill_res->n++];
        n->kind = FN_SERIAL; n->staff = j.cur; n->value = fill_row; n->x = 1;
        if (fill_res->n >= FILL_NOTES - 1u) { n->x = end - fill_row; return; }
        for (uint32_t k = 0; k + 1u < fill_res->n; k++)   /* the best value so far */
            if (fill_res->note[k].kind == FN_PICK) { j.v58 = fill_res->note[k].value; j.v88 = fill_res->note[k].staff; }
        j.row = fill_row + 1u;
    }
    if (j.row >= end) return;
    j.end = end;
    fill_row = j.row;
    fill_row_n = fill_res->n;
    fill_core(j.sp, 0, j.ecx, j.slot, j.club, j.excl, &j);
}

/* The end of the roll (0x84097e..0x840a7e) for a player whose number beat the best value. */
static void fill_roll(uint32_t E, uint32_t club, uint32_t staff)
{
    uint8_t *const M = g_mem;
    uint32_t r6 = rnd(E - 8u, 0x840985u, club, 6, NULL);
    if ((int32_t)(int8_t)NR8(staff + 0x18u) >= (int32_t)(0x1c - r6) || !NR32(staff + 0x39u)) return;
    uint32_t c = gc(E, 0x8409e9u, staff);
    if (!c) return;
    uint32_t sc = club_of(c);
    uint32_t r7 = rnd(E - 8u, 0x840a16u, club, 0x3e8, NULL);
    if ((int16_t)NR16(club + 0x80u) <= (int32_t)(r7 + (uint32_t)(int32_t)(int16_t)NR16(sc + 0x80u) + 0x7d0u)) return;
    if (!nx_call(f_007875e0, E - 8u, 0x840a70u, NR32(0xb7431cu), 1, &sc)) return;
    uint32_t a[2] = {staff, club};
    nx_call(f_00587220, E - 0xcu, 0x840a7eu, cpu.ecx, 2, a);
}

/* The rows of all lists of the call j. 1: j->v58 and j->v88 are the result. */
static int fill_parallel(FillJob *j)
{
    uint8_t *const M = g_mem;
    double t0 = mp_now();
    uint32_t rows = 0, items = 0;
    for (int32_t p = (int8_t)j->v0f; p <= (int8_t)j->v0e; p++) {
        uint32_t list = NR32(j->ecx + (uint32_t)(p + (int32_t)j->v78) * 4u + 0x18u);
        if (NR32(list) == 0xffffffffu) break;
        int32_t n = (int32_t)NR32(j->ecx + (uint32_t)p * 4u + 0x98u);
        if (n <= 0) continue;
        if (j->nlist == FILL_LISTS || n >= 1 << 24) return 0;
        j->list[j->nlist].rows = list;
        j->list[j->nlist++].n = (uint32_t)n;
        rows += (uint32_t)n;
        items += ((uint32_t)n + FILL_PIECE - 1u) / FILL_PIECE;
    }
    if (rows < FILL_MIN) return 0;
    const uint32_t A = (j->sp - 4u) & ~7u, E = A - 0x114u;
    MpStream s0 = mp_stream();
    j->seed = mp_seed(NR32(j->club) ^ j->slot);
    const Cpu c0 = cpu;
    const Fpu f0 = fpu;
    if (!mp_run(fill_item, j, sizeof *j, items, sizeof(FillRes), E, j->sp + 16u)) { mp_stream_set(s0); return 0; }
    double t1 = mp_now();
    uint32_t serial = 0, updates = 0;
    for (uint32_t i = 0; i < items; i++) {
        const FillRes *r = mp_res(i);
        for (uint32_t k = 0; k < r->n; k++) {
            const FillNote *n = &r->note[k];
            cpu = c0; fpu = f0;
            switch (n->kind) {
            case FN_PICK:
                if ((int32_t)n->value > (int32_t)j->v58) { j->v58 = n->value; j->v88 = n->staff; }
                break;
            case FN_NEWS:
                if ((int32_t)n->value > (int32_t)j->v58) {
                    uint32_t a[5] = {n->staff, j->club, n->x, (uint32_t)n->bits, (uint32_t)(n->bits >> 32)};
                    nx_call(f_00754740, E - 0x18u, 0x8407a2u, NR32(0xb6b7c8u), 5, a);
                }
                break;
            case FN_ROLL:
                if ((int32_t)n->value > (int32_t)j->v58) fill_roll(E, j->club, n->staff);
                break;
            case FN_SERIAL:
                j->cur = n->staff; j->row = n->value; j->end = n->value + n->x;
                serial += n->x;
                s0 = mp_stream();
                fill_core(j->sp, 0, j->ecx, j->slot, j->club, j->excl, j);
                mp_stream_set(s0);
                break;
            }
        }
        cpu = c0; fpu = f0;
        updates += r->updates.n;
        mp_refresh(&r->updates);
    }
    cpu = c0; fpu = f0;
    mp_count(MP_FILL, rows, serial, updates, t1 - t0, mp_now() - t0);
    return 1;
}

/* ---- 0x8423f0 Shortlist_Manager::add_shortlist_entry, thiscall (staff, club), ret 8 ----
 * E = sp - 0x218 (sub esp 0x208, four pushes). Reads this +0, +4 (the two pair arrays), +8, +0xc (their room),
 * +0x10, +0x14 (their counts), the staff id +0 and the club id +0. Writes the arrays (a new pair at the end of each,
 * then qsort 0x945333 with the compares 0x757ea0 and 0x844740), the room and the counts, the link byte
 * [0xae2d0c] + id * 0x4f + 0xb (its low nibble + 1, 0x84270e..0x842731) when the club is not human, and what malloc
 * 0x944e46, realloc 0x945667 and qsort write. eax: the bsearch hit, the human result or the id with the old link
 * byte in al. An allocation that fails ends the original with a message box: native code stops there. */
NATIVE_IMPL(008423f0);
void f_00944e46(void), f_00945667(void), f_00945333(void), f_00456740(void), f_005b7d20(void);

uint32_t n_008423f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club)
{
    uint8_t *const M = g_mem;
    (void)ra;
    const uint32_t this_ = ecx, E = sp - 0x218u;
    const uint32_t B0 = cpu.ebx, S0 = cpu.esi, D0 = cpu.edi, P0 = cpu.ebp;
    uint32_t ret;
    NW32(sp - 0x20cu, B0);                               /* 0x8423f6..0x8423fd push ebx, ebp, esi, edi */
    NW32(sp - 0x210u, P0);
    NW32(sp - 0x214u, S0);
    NW32(sp - 0x218u, D0);
    /* ebx = B0, esi = this, edi = D0, ebp = 0 until 0x842520. */
    for (uint32_t k = 0; k < 2; k++) {                   /* 0x8423fe..0x842517 */
        if (NR32(this_ + 4u * k)) continue;
        uint32_t n = 0x320;
        K(B0, this_, D0); cpu.ebp = 0;
        uint32_t p = nx_call(f_00944e46, E - 8u, k ? 0x8424a0u : 0x842410u, cpu.ecx, 1, &n);
        NW32(this_ + 4u * k, p);
        if (!p) native_fatal(k ? 0x8424a8u : 0x842417u, "malloc failed");
        NW32(this_ + 8u + 4u * k, 0x64);
    }
    K(staff, this_, club); cpu.ebp = 0;                  /* 0x842520..0x842527 */
    uint32_t list = NR32(this_);                         /* 0x84251e..0x842567 */
    if (list) {
        NW32(E + 0x10u, NR32(staff));
        NW32(E + 0x14u, club ? NR32(club) : 0xffffffffu);
        uint32_t args[5] = {E + 0x10u, list, NR32(this_ + 0x10u), 8, 0x757ea0u};
        uint32_t r = nx_call(f_00946464, E - 0x18u, 0x842562u, args[2], 5, args);
        if (r) { ret = r; goto out; }
    }
    for (uint32_t k = 0; k < 2; k++) {                   /* 0x84256d..0x84269b: room for one more */
        uint32_t room = NR32(this_ + 8u + 4u * k);
        if (room != NR32(this_ + 0x10u + 4u * k)) continue;
        uint32_t args[2] = {NR32(this_ + 4u * k), room * 8u + 0x320u};
        K(staff, this_, club); cpu.ebp = 0;
        uint32_t p = nx_call(f_00945667, E - 0xcu, k ? 0x842624u : 0x84258bu, cpu.ecx, 2, args);
        NW32(this_ + 4u * k, p);
        if (!p) native_fatal(k ? 0x84262cu : 0x842592u, "realloc failed");
        NW32(this_ + 8u + 4u * k, NR32(this_ + 8u + 4u * k) + 0x64u);
    }
    for (uint32_t k = 0; k < 2; k++) {                   /* 0x84269f..0x8426f7 */
        uint32_t n = NR32(this_ + 0x10u + 4u * k);
        NW32(NR32(this_ + 4u * k) + n * 8u, NR32(staff));
        n = NR32(this_ + 0x10u + 4u * k);
        NW32(NR32(this_ + 4u * k) + n * 8u + 4u, NR32(club));
        n = NR32(this_ + 0x10u + 4u * k) + 1u;
        NW32(this_ + 0x10u + 4u * k, n);
        uint32_t args[4] = {NR32(this_ + 4u * k), n, 8, k ? 0x844740u : 0x757ea0u};
        K(staff, this_, club); cpu.ebp = 0;
        nx_call(f_00945333, k ? E - 0x24u : E - 0x14u, k ? 0x8426fcu : 0x8426cdu, cpu.ecx, 4, args);
    }
    K(staff, this_, club); cpu.ebp = 0;
    ret = human(E - 0x20u, 0x842707u, club, 0, 1);       /* 0x8426fc..0x84270c: sp = E - 0x38 */
    if (!ret) {
        uint32_t id = NR32(staff), a = NR32(0xae2d0cu) + id * 0x4fu + 0xbu;   /* 0x84270e..0x842731 */
        uint8_t al = NR8(a);
        NW8(a, (uint8_t)((((al + 1) ^ al) & 0xf) ^ al));
        ret = (id & 0xffffff00u) | al;
    }
out:                                                     /* 0x842733..0x84273d */
    cpu.ebx = B0; cpu.esi = S0; cpu.edi = D0; cpu.ebp = P0;
    return ret;
}

/* ---- 0x843800 Shortlist_Manager::club_wants_player, thiscall (staff, club, value, add), ret 0x10 ----
 * E = sp - 0x30 (sub esp 0x20, four pushes); this is kept at E + 0x20. Looks for a slot of the club (the 40 slots of
 * 0x25 bytes at [[this + 0xdc] + club id * 9]) that the player fits and that he improves, and adds him when add is
 * set. Reads this +0, +0x10, +0xdc, the club's slot table (+4 state, +8 count, +0 slots), the slots (+0, +1, +3,
 * +0xf, +0x13, +0x17, +0x1b, +0x1f, +0x24), the staff (+0, +0x18, +0x1a, +0x39, +0x52, +0x61), the club (+0, +0x53,
 * +0x80, +0xcf), the contracts and clubs as 0x83f3a0, the constants 0x967890, 0x967898, 0x968930, 0x968a80,
 * 0x968f80, 0x9690a8, 0xae2a38, 0xb63d28, 0xde1f54. Writes [0xae1080] where the original stores it, the slot +0xf
 * (add), its frame and what the callees write. Random: 0x843a2a. eax: 1 when the club wants him, else 0. The
 * registers at the calls: ebx this (then the slot's current player or 0), ebp the staff (then the slot), edi the
 * club, esi the table, the position mask, the reputation, the slot's fee, the value or this. */
NATIVE_IMPL(00843800);

/* The clamp of the price score in 0x843800 (0x843b53..0x843b9e and 0x843ce2..0x843d2d): st = 1 - d. */
static inline double cwp_clamp(double st)
{
    uint8_t *const M = g_mem; (void)M;
    double A = cst(0x967898u), B = cst(0x968930u);
    st = cst(0x967890u) - st;
    if (!C03(A, st)) return A;                           /* 0x843b59..0x843b70 */
    if (C0(B, st)) st = B;                               /* 0x843b72..0x843b89 */
    else if (C03(st, cst(0x967890u))) return st;         /* 0x843b8b..0x843b96 */
    return st * cst(0x968a80u) + cst(0x968f80u);         /* 0x843b98..0x843b9e */
}

static inline void KP(uint32_t b, uint32_t s, uint32_t d, uint32_t p) { K(b, s, d); cpu.ebp = p; }

uint32_t n_00843800(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t staff, uint32_t club, uint32_t value,
                    uint32_t add)
{
    uint8_t *const M = g_mem;
    (void)ra;
    const uint32_t this_ = ecx, E = sp - 0x30u;
    const uint32_t B0 = cpu.ebx, S0 = cpu.esi, D0 = cpu.edi, P0 = cpu.ebp;
    uint32_t ret;
#define FW32(o, v) NW32(E + (o), (v))
    NW32(sp - 0x24u, B0);                                /* 0x843803..0x84380c push ebx, ebp, esi, edi */
    NW32(sp - 0x28u, P0);
    NW32(sp - 0x2cu, S0);
    NW32(sp - 0x30u, D0);
    FW32(0x20, this_);                                   /* 0x843814 */
    KP(this_, S0, D0, staff);
    uint32_t c = gc(E, 0x84381du, staff);                /* 0x84380d..0x843842 */
    NW32(0xae1080u, c);
    const uint32_t v10 = c ? club_of(c) : 0;
    FW32(0x10, v10);
    const uint32_t tab = NR32(this_ + 0xdcu) + NR32(club) * 9u;   /* 0x84384a..0x843859 */
    uint32_t m = NR32(staff + 0x61u);
    KP(this_, tab, club, staff);
    uint32_t mask = nx_call(f_005b7d20, E - 8u, 0x843864u, m, 1, &m);   /* 0x84385b..0x843894 */
    if (mask & 2) mask |= 4;
    if (mask & 8) mask |= 0x10;
    if (mask & 0x20) mask |= 0x10;
    if (mask & 0x80) mask |= 0x100;
    if (mask & 0x800) mask |= 0x400;                     /* 0x843894..0x8438a4 */
    FW32(0x18, mask);
    if (NR8(tab + 4u) != 1 || NR8(tab + 8u) >= 0x64) { ret = 0; goto out; }   /* 0x8438a8..0x8438b6 */
    uint32_t list = NR32(this_);                         /* 0x8438bc..0x843906 */
    if (list) {
        FW32(0x28, NR32(staff));
        FW32(0x2c, club ? NR32(club) : 0xffffffffu);
        uint32_t args[5] = {E + 0x28u, list, NR32(this_ + 0x10u), 8, 0x757ea0u};
        KP(this_, tab, club, staff);
        if (nx_call(f_00946464, E - 0x18u, 0x8438f3u, args[2], 5, args)) { ret = 1; goto out; }
    }
    KP(this_, tab, club, staff);
    c = gc(E, 0x843915u, staff);                         /* 0x843909..0x843944 */
    NW32(0xae1080u, c);
    KP(this_, tab, club, staff);
    if (!(uint8_t)CC(0084b180, E - 0x10u, 0x843942u, this_, staff, c ? club_of(c) : 0, club)) { ret = 0; goto out; }
    {                                                    /* 0x84394a..0x84395d */
        uint32_t args[4] = {staff, club, 0, 1};
        KP(this_, tab, club, staff);
        if (!nx_call(f_008ce990, E - 0x14u, 0x84395bu, NR32(0xde1f54u), 4, args)) { ret = 0; goto out; }
    }
    uint32_t slot = NR32(tab);                           /* 0x843963 */
    uint32_t rb = this_, rs = tab;
    FW32(0x24, 0);
    for (uint32_t i = 0; i < 0x28; i++, slot += 0x25u) { /* 0x84396d..0x843db8 */
        uint8_t b = NR8(slot + 0x24u);
        if ((b & 1) || NR8(slot) != 0xb || NR32(slot + 0x17u) != 0xffffffffu) goto nxt;
        rs = mask;                                       /* 0x84398f */
        uint16_t pm = NR16(slot + 1u);                   /* 0x84398b..0x84399a */
        if ((uint16_t)(pm & mask) != pm) goto nxt;
        uint32_t cur = NR32(slot + 0xfu);                /* 0x8439a0..0x8439ad */
        if (cur == NR32(slot + 0x13u) && cur != 0xffffffffu) goto nxt;
        {
            uint32_t dargs[2] = {NR32(slot + 0x1bu), NR32(slot + 0x1fu)};   /* 0x8439b3..0x8439c7 */
            KP(rb, rs, club, slot);
            if (!nx_call(f_00456740, E - 0xcu, 0x8439c5u, 0xae2c90u, 2, dargs)) goto nxt;
        }
        if ((NR8(slot + 0x24u) & 0x1e) == 0xa) {         /* 0x8439cd..0x843a39 */
            if ((int8_t)NR8(staff + 0x18u) > 0x18) goto nxt;
            uint32_t cn = NR32(club + 0x53u), e = NR32(staff + 0x39u);
            if (cn != NR32(staff + 0x1au) && !(e && NR32(e + 0x53u) == cn)) {
                if ((int16_t)NR16(NR32(staff + 0x61u) + 0xbu) < 0x1388) goto nxt;
                KP(rb, rs, club, slot);
                int32_t rp = (int16_t)CC(005407e0, E - 0x10u, 0x843a22u, staff, staff, NR32(club + 0xcfu), 0);
                rs = (uint32_t)rp;
                KP(rb, rs, club, slot);
                if (rp < (int32_t)rnd(E - 0x14u, 0x843a2fu, cpu.ecx, 0x3e8, NULL) + 0x1f4) goto nxt;
            }
        }
        KP(rb, rs, club, slot);
        uint32_t wp = CC(008c7560, E - 0x10u, 0x843a52u, NR32(0xde1f54u), staff, club, 1);   /* 0x843a43..0x843a65 */
        if (!(!wp || rt_ai_loan_type(NR8(slot + 0x24u)))) {
            uint8_t t = NR8(slot + 0x24u) & 0x1e;
            if (t != 2 && t != 4 && t != 6) goto nxt;
        }
        const uint32_t s3 = NR32(slot + 3u);
        uint32_t other = 0, v14;
        rs = s3;                                         /* 0x843a7d, 0x843bf3 */
        cur = NR32(slot + 0xfu);                         /* 0x843a6b..0x843a71 */
        if (cur == 0xffffffffu) {
            rb = 0;                                      /* 0x843bf3..0x843bf8 */
            v14 = s3; FW32(0x14, v14);
        } else {                                         /* 0x843a77..0x843bf1: the player the slot holds now */
            other = NR32(0xae23bcu) + cur * 0x6eu;
            rb = other;
            KP(rb, rs, club, slot);
            uint32_t pv = CC(00840d80, E - 0x1cu, 0x843aa0u, this_, club, other, slot, E + 0x14u, s3, 1);
            FW32(0x28, pv);
            v14 = NR32(E + 0x14u);
            uint32_t fee = 0;
            KP(rb, rs, club, slot);
            c = gc(E, 0x843ab0u, other);                 /* 0x843aa0..0x843ad9 */
            NW32(0xae1080u, c);
            uint32_t oc = c ? club_of(c) : 0;
            if (c && oc) {
                KP(rb, rs, oc, slot);
                if (human(E, 0x843ae9u, oc, 0, 1)) {     /* 0x843adb..0x843b1c */
                    uint32_t args[3] = {oc, club, other};
                    KP(rb, rs, oc, slot);
                    fee = nx_call(f_004d42d0, E - 0x10u, 0x843b02u, NR32(0xae1050u), 3, args);
                } else {
                    uint32_t args[6] = {oc, club, other, 0, 1, 1};
                    KP(rb, rs, oc, slot);
                    fee = nx_call(f_004d1600, E - 0x1cu, 0x843b1cu, NR32(0xae1050u), 6, args);
                }
            }
            int32_t rep = (int16_t)NR16(club + 0x80u);   /* 0x843b20..0x843b51 */
            int32_t d = mdiv(rep * rep, 0x66666667, 0, 2);
            FW32(0x28, d);
            double st = cwp_clamp((double)(int32_t)(fee - pv) / (double)d);
            v14 = (uint32_t)ftol_s(E - 4u, 0x843bafu, (double)(int32_t)v14 * st);   /* 0x843ba4..0x843baf */
            FW32(0x14, v14);
            if ((int32_t)v14 >= (int32_t)NR32(slot + 3u)) goto nxt;   /* 0x843bb3..0x843bba */
            if ((int32_t)v14 <= (int32_t)s3) { v14 = s3; FW32(0x14, v14); }   /* 0x843bc0..0x843bc4 */
            KP(rb, rs, club, slot);
            uint32_t inj = CC(0062ed70, E - 8u, 0x843bd4u, NR32(0xb63d28u), other);   /* 0x843bc8..0x843bed */
            if (inj) {
                int32_t w = (int16_t)NR16(inj + 0x2cu);
                if (w > 0xf) { v14 -= (uint32_t)((w - 0xf) * (w - 0xf)); FW32(0x14, v14); }
            }
        }
        KP(rb, rs, club, slot);
        uint32_t pv2 = CC(00840d80, E - 0x1cu, 0x843c14u, this_, club, staff, slot, E + 0x1cu, s3, 0);   /* ..0x843c0f */
        uint32_t v1c = NR32(E + 0x1cu);
        rs = pv2;
        if (v10) {                                       /* 0x843c16..0x843cad */
            KP(rb, rs, club, slot);
            if (CC(005a0590, E - 8u, 0x843c30u, NR32(0xae2a38u), v10)) {
                KP(rb, rs, club, slot);
                if (NR8(CC(005a0590, E - 8u, 0x843c44u, NR32(0xae2a38u), v10) + 0x165u) == 1) {
                    KP(rb, rs, club, slot);
                    if (human(E, 0x843c5fu, v10, 0, 1)) {
                        uint32_t args[5] = {staff, v10, 0, 0xffffffffu, 0};
                        KP(rb, rs, club, slot);
                        uint32_t ap = nx_call(f_004d0c60, E - 0x18u, 0x843c81u, NR32(0xae1050u), 5, args);
                        if ((int32_t)pv2 >= (int32_t)ap) {
                            KP(rb, rs, club, slot);
                            pv2 = nx_call(f_004d0c60, E - 0x18u, 0x843ca0u, NR32(0xae1050u), 5, args);
                        }
                    } else {
                        uint32_t ap = NR32(staff + 0x52u);
                        if ((int32_t)pv2 >= (int32_t)ap) pv2 = ap;
                    }
                    rs = pv2;
                }
            }
        }
        int32_t rep = (int16_t)NR16(club + 0x80u);       /* 0x843caf..0x843ce0 */
        int32_t d = mdiv(rep * rep, 0x66666667, 0, 2);
        FW32(0x28, d);
        double st = cwp_clamp((double)(int32_t)(value - pv2) / (double)d);
        v1c = (uint32_t)ftol_s(E - 4u, 0x843d3eu, (double)(int32_t)v1c * st);   /* 0x843d33..0x843d49 */
        FW32(0x1c, v1c);
        KP(rb, rs, club, slot);
        uint32_t inj = CC(0062ed70, E - 8u, 0x843d54u, NR32(0xb63d28u), staff);   /* 0x843d3e..0x843d6d */
        if (inj) {
            int32_t w = (int16_t)NR16(inj + 0x2cu);
            if (w > 0xf) { v1c -= (uint32_t)((w - 0xf) * (w - 0xf)); FW32(0x1c, v1c); }
        }
        if ((int32_t)v1c < (int32_t)v14) goto nxt;       /* 0x843d71..0x843d7b */
        b = NR8(slot + 0x24u);                           /* 0x843d7d..0x843da7: a5 is read as a byte only */
        rs = this_;
        KP(rb, rs, club, slot);
        double j = CC(00846920, E - 0x1cu, 0x843d9cu, this_, staff, club, 1, 0, (v14 & 0xffffff00u) | ((b >> 1) & 0xfu), 0);
        if (C0(j, cst(0x9690a8u))) goto nxt;
        if (add) {                                       /* 0x843dca..0x843df4 */
            NW32(slot + 0xfu, NR32(staff));
            if (rb) { KP(rb, rs, club, slot); CC(00843e10, E - 0x14u, 0x843decu, this_, rb, club, 3, 0); }
            KP(rb, rs, club, slot);
            CC(008423f0, E - 0xcu, 0x843df9u, this_, staff, club);
        }
        ret = 1;
        goto out;
    nxt:
        FW32(0x24, i + 1u);                              /* 0x843da9..0x843db8 */
    }
    ret = 0;
out:
    cpu.ebx = B0; cpu.esi = S0; cpu.edi = D0; cpu.ebp = P0;
    return ret;
#undef FW32
}
