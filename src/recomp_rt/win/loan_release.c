/* A loan club takes a staff job from a staff member on loan (O358, box contract_manager..cpp 5941). */
#include "win.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_COUNT 0xae2364u
#define STAFF_ROWS 0xae2d0cu            /* 79-byte rows: +0 main contract, +4 loan contract */
#define CONTRACTS 0xae1050u             /* CONTRACT_MANAGER: [this] is the contract table */
#define CLUBS 0xae23b4u
#define CLUB_SIZE 0x245u
#define MANAGER_MANAGER 0xb67a44u       /* ecx of remove_staff_from_club (0x83ee6c) */
#define CLUB_OF 0x39u
#define MAIN_FROM_REMOVE 0x006908a3u    /* the return address of the remove_contract call at 0x69089e */
#define REMOVE_STAFF 0x00690890u
#define REMOVE_LOAN 0x004d0bd0u

void o_00690890(void);
void o_004d0b50(void);
void o_004d07e0(void);

static int contract_index(uint32_t staff, uint32_t k)
{
    uint32_t id = rd32(g_mem, staff);
    if (id >= rd32(g_mem, STAFF_COUNT) || !rd32(g_mem, STAFF_ROWS)) return -1;
    return (int32_t)rd32(g_mem, rd32(g_mem, STAFF_ROWS) + id * 79u + 4u * k);
}

/* The club of contract k (0 main, 1 loan) of the staff, as a club pointer; 0 when none. */
static uint32_t contract_club(uint32_t staff, uint32_t k)
{
    int c = contract_index(staff, k);
    uint32_t table = rd32(g_mem, rd32(g_mem, CONTRACTS)), clubs = rd32(g_mem, CLUBS);
    if (c < 0 || !table || !clubs) return 0;
    int32_t id = (int32_t)rd32(g_mem, table + (uint32_t)c * 80u + 4u);
    return id >= 0 ? clubs + (uint32_t)id * CLUB_SIZE : 0;
}

static const char *name_of(uint32_t staff, char *out, size_t size)
{
    uint32_t first = rd32(g_mem, staff + 0x4), second = rd32(g_mem, staff + 0x8);
    snprintf(out, size, "%s %s", first ? win_str(first) : "", second ? win_str(second) : "");
    return out;
}

static const char *club_name(uint32_t club)
{
    return club ? win_str(club + 4) : "no club";
}

static int test_original(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("RECOMP_TEST_LOAN_RELEASE"); v = e && !strcmp(e, "original"); }
    return v;
}

/* The staff whose main contract remove_staff_from_club keeps in this call, else 0. */
static uint32_t keep_main;

/* 1 the first time a staff id is logged (ids below 1 << 20). */
static int first_log(uint32_t id)
{
    static uint8_t seen[1u << 17];
    if (id >= (1u << 20)) return 1;
    int first = !(seen[id >> 3] & (1u << (id & 7)));
    seen[id >> 3] |= (uint8_t)(1u << (id & 7));
    return first;
}

/* remove_staff_from_club 0x690890, thiscall (staff, club) ret 8. */
RT_WRAP(00690890, remove_staff_from_club)
{
    uint32_t staff = rt_arg(0), club = rt_arg(1);
    if (!staff || !club || !season_game_changes() || test_original() || contract_club(staff, 1) != club ||
        contract_index(staff, 0) < 0 || contract_club(staff, 0) == club) {
        o_00690890();
        return;
    }
    if (getenv("RECOMP_SCREEN_LOG") && first_log(rd32(g_mem, staff))) {
        char name[120];
        fprintf(stderr, "recomp: loans: %s leaves his job at %s, his loan club, and keeps his contract with %s\n",
                name_of(staff, name, sizeof name), club_name(club), club_name(contract_club(staff, 0)));
    }
    uint32_t outer = keep_main;
    keep_main = staff;
    o_00690890();
    keep_main = outer;
}

/* CONTRACT_MANAGER::remove_contract 0x4d0b50, thiscall (staff) ret 4. */
RT_WRAP(004d0b50, remove_contract)
{
    if (keep_main && rt_arg(0) == keep_main && rd32(g_mem, cpu.esp) == MAIN_FROM_REMOVE) {
        rt_ret_stdcall(0, 1);
        return;
    }
    o_004d0b50();
}

/* CONTRACT_MANAGER::end_loan 0x4d07e0, thiscall (staff) ret 4. */
RT_WRAP(004d07e0, end_loan)
{
    uint32_t staff = rt_arg(0), self = cpu.ecx, loan_club = staff ? rd32(g_mem, staff + CLUB_OF) : 0;
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (!staff || !loan_club || contract_index(staff, 0) >= 0 || contract_index(staff, 1) < 0 ||
        (off && !strcmp(off, "off"))) {
        o_004d07e0();
        return;
    }
    char name[120];
    fprintf(stderr, "recomp: loans: net: %s has no main contract at the end of his loan at %s: the loan is freed\n",
            name_of(staff, name, sizeof name), club_name(loan_club));
    Cpu saved = cpu;
    uint32_t a[2] = {staff, loan_club};
    cpu.ecx = rd32(g_mem, MANAGER_MANAGER);
    rt_callback(REMOVE_STAFF, 2, a);
    if (rt_unwinding) return;
    cpu.ecx = self;
    rt_callback(REMOVE_LOAN, 1, a);
    if (rt_unwinding) return;
    cpu = saved;
    rt_ret_stdcall(0, 1);
}
