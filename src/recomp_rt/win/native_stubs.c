/* Written by tools/recomp/native_stubs.py from native_set.h. Do not edit: change the table and run it again.
 * For each function of the native set: the weak marks and stubs (a native version replaces them), the adapter
 * a_ (recompiled caller to native function) and, for column 5 = 0, the wrapper that takes the native path. */
#include "native.h"

/* 0x83a730 Shortlist_Manager::update_club_shortlist */
__attribute__((weak)) const int n_has_0083a730 = 0;
__attribute__((weak)) uint32_t n_0083a730(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0083a730u, "no native version"); }
void a_0083a730(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0083a730(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x844660 shortlist_manager_release_club_slot_targets */
__attribute__((weak)) const int n_has_00844660 = 0;
__attribute__((weak)) uint32_t n_00844660(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00844660u, "no native version"); }
void a_00844660(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00844660(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(00844660, native_00844660)
{
    NATIVE_OR(00844660);
}

/* 0x83cb40 Shortlist_Manager::assess_club_squad */
__attribute__((weak)) const int n_has_0083cb40 = 0;
__attribute__((weak)) uint32_t n_0083cb40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0083cb40u, "no native version"); }
void a_0083cb40(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0083cb40(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(0083cb40, native_0083cb40)
{
    NATIVE_OR(0083cb40);
}

/* 0x83b6e0 Shortlist_Manager::allocate_transfer_budget */
__attribute__((weak)) const int n_has_0083b6e0 = 0;
__attribute__((weak)) uint32_t n_0083b6e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0083b6e0u, "no native version"); }
void a_0083b6e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0083b6e0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x83f3a0 Shortlist_Manager::fill_shortlist_slot */
__attribute__((weak)) const int n_has_0083f3a0 = 0;
__attribute__((weak)) uint32_t n_0083f3a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0083f3a0u, "no native version"); }
void a_0083f3a0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0083f3a0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}
RT_WRAP(0083f3a0, native_0083f3a0)
{
    NATIVE_OR(0083f3a0);
}

/* 0x840d80 Shortlist_Manager::value_player_for_club */
__attribute__((weak)) const int n_has_00840d80 = 0;
__attribute__((weak)) uint32_t n_00840d80(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00840d80u, "no native version"); }
void a_00840d80(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00840d80(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u));
    cpu.eax = r;
    cpu.esp = sp + 28u;
}

/* 0x844780 staff_interest_in_job_at_club */
__attribute__((weak)) const int n_has_00844780 = 0;
__attribute__((weak)) double n_00844780(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00844780u, "no native version"); }
void a_00844780(void)
{
    uint32_t sp = cpu.esp;
    double r = n_00844780(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    fpush(r);
    cpu.esp = sp + 24u;
}
RT_WRAP(00844780, native_00844780)
{
    NATIVE_OR(00844780);
}

/* 0x84a020 Shortlist_Manager::make_club_bids */
__attribute__((weak)) const int n_has_0084a020 = 0;
__attribute__((weak)) uint32_t n_0084a020(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0084a020u, "no native version"); }
void a_0084a020(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0084a020(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x842c00 Shortlist_Manager::add_player_to_club_shortlists */
__attribute__((weak)) const int n_has_00842c00 = 0;
__attribute__((weak)) uint32_t n_00842c00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00842c00u, "no native version"); }
void a_00842c00(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00842c00(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}

/* 0x842e10 Shortlist_Manager::try_add_player_to_club_shortlist */
__attribute__((weak)) const int n_has_00842e10 = 0;
__attribute__((weak)) uint32_t n_00842e10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00842e10u, "no native version"); }
void a_00842e10(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00842e10(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}

/* 0x843e10 Shortlist_Manager::update_staff_status */
__attribute__((weak)) const int n_has_00843e10 = 0;
__attribute__((weak)) uint32_t n_00843e10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00843e10u, "no native version"); }
void a_00843e10(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00843e10(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(00843e10, native_00843e10)
{
    NATIVE_OR(00843e10);
}

/* 0x846920 Shortlist_Manager::staff_interest_in_joining_club */
__attribute__((weak)) const int n_has_00846920 = 0;
__attribute__((weak)) double n_00846920(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00846920u, "no native version"); }
void a_00846920(void)
{
    uint32_t sp = cpu.esp;
    double r = n_00846920(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u));
    fpush(r);
    cpu.esp = sp + 28u;
}
RT_WRAP(00846920, native_00846920)
{
    NATIVE_OR(00846920);
}

/* 0x84b180 shortlist_manager_passes_work_permit_check */
__attribute__((weak)) const int n_has_0084b180 = 0;
__attribute__((weak)) uint32_t n_0084b180(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0084b180u, "no native version"); }
void a_0084b180(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0084b180(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}

/* 0x84b6f0 shortlist_manager_is_compensation_deal */
__attribute__((weak)) const int n_has_0084b6f0 = 0;
__attribute__((weak)) uint32_t n_0084b6f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0084b6f0u, "no native version"); }
void a_0084b6f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0084b6f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(0084b6f0, native_0084b6f0)
{
    NATIVE_OR(0084b6f0);
}

/* 0x84af00 shortlist_manager_predict_selling_club_response */
__attribute__((weak)) const int n_has_0084af00 = 0;
__attribute__((weak)) uint32_t n_0084af00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0084af00u, "no native version"); }
void a_0084af00(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0084af00(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u), rd32(g_mem, sp + 32u));
    cpu.eax = r;
    cpu.esp = sp + 36u;
}
RT_WRAP(0084af00, native_0084af00)
{
    NATIVE_OR(0084af00);
}

/* 0x8423f0 Shortlist_Manager::add_shortlist_entry */
__attribute__((weak)) const int n_has_008423f0 = 0;
__attribute__((weak)) uint32_t n_008423f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008423f0u, "no native version"); }
void a_008423f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008423f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(008423f0, native_008423f0)
{
    NATIVE_OR(008423f0);
}

/* 0x843800 Shortlist_Manager::club_wants_player */
__attribute__((weak)) const int n_has_00843800 = 0;
__attribute__((weak)) uint32_t n_00843800(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00843800u, "no native version"); }
void a_00843800(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00843800(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(00843800, native_00843800)
{
    NATIVE_OR(00843800);
}

/* 0x844540 Shortlist_Manager::count_slots_with_bids */
__attribute__((weak)) const int n_has_00844540 = 0;
__attribute__((weak)) uint32_t n_00844540(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00844540u, "no native version"); }
void a_00844540(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00844540(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}

/* 0x849ce0 Shortlist_Manager::find_club_shortlist_entry */
__attribute__((weak)) const int n_has_00849ce0 = 0;
__attribute__((weak)) uint32_t n_00849ce0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00849ce0u, "no native version"); }
void a_00849ce0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00849ce0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(00849ce0, native_00849ce0)
{
    NATIVE_OR(00849ce0);
}

/* 0x83bd00 shortlist_position_mask_to_index */
__attribute__((weak)) const int n_has_0083bd00 = 0;
__attribute__((weak)) uint32_t n_0083bd00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0083bd00u, "no native version"); }
void a_0083bd00(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0083bd00(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x84b230 shortlist_manager_max_fee_for_squad_status */
__attribute__((weak)) const int n_has_0084b230 = 0;
__attribute__((weak)) uint32_t n_0084b230(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0084b230u, "no native version"); }
void a_0084b230(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0084b230(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}

/* 0x69d1b0 score_staff_for_job */
__attribute__((weak)) const int n_has_0069d1b0 = 0;
__attribute__((weak)) uint32_t n_0069d1b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0069d1b0u, "no native version"); }
void a_0069d1b0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0069d1b0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}

/* 0x69fc60 MANAGER_MANAGER::is_vacancy_candidate */
__attribute__((weak)) const int n_has_0069fc60 = 0;
__attribute__((weak)) uint32_t n_0069fc60(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0069fc60u, "no native version"); }
void a_0069fc60(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0069fc60(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x6e6340 match_man_score_player_for_selection */
__attribute__((weak)) const int n_has_006e6340 = 0;
__attribute__((weak)) uint32_t n_006e6340(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006e6340u, "no native version"); }
void a_006e6340(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006e6340(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006e6340, native_006e6340)
{
    NATIVE_OR(006e6340);
}

/* 0x6e86d0 match_man_judge_player_ability */
__attribute__((weak)) const int n_has_006e86d0 = 0;
__attribute__((weak)) uint32_t n_006e86d0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006e86d0u, "no native version"); }
void a_006e86d0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006e86d0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006e86d0, native_006e86d0)
{
    NATIVE_OR(006e86d0);
}

/* 0x6e2000 match_man_assign_players_to_positions */
__attribute__((weak)) const int n_has_006e2000 = 0;
__attribute__((weak)) uint32_t n_006e2000(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006e2000u, "no native version"); }
void a_006e2000(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006e2000(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u), rd32(g_mem, sp + 32u), rd32(g_mem, sp + 36u), rd32(g_mem, sp + 40u), rd32(g_mem, sp + 44u), rd32(g_mem, sp + 48u), rd32(g_mem, sp + 52u), rd32(g_mem, sp + 56u), rd32(g_mem, sp + 60u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x6e2f20 match_man_score_player_for_role */
__attribute__((weak)) const int n_has_006e2f20 = 0;
__attribute__((weak)) uint32_t n_006e2f20(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006e2f20u, "no native version"); }
void a_006e2f20(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006e2f20(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u), rd32(g_mem, sp + 32u), rd32(g_mem, sp + 36u), rd32(g_mem, sp + 40u), rd32(g_mem, sp + 44u), rd32(g_mem, sp + 48u), rd32(g_mem, sp + 52u), rd32(g_mem, sp + 56u), rd32(g_mem, sp + 60u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x8cca10 TRANSFER_MANAGER::get_future_transfer */
__attribute__((weak)) const int n_has_008cca10 = 0;
__attribute__((weak)) uint32_t n_008cca10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008cca10u, "no native version"); }
void a_008cca10(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008cca10(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(008cca10, native_008cca10)
{
    NATIVE_OR(008cca10);
}

/* 0x8c7560 TRANSFER_MANAGER::player_needs_work_permit */
__attribute__((weak)) const int n_has_008c7560 = 0;
__attribute__((weak)) uint32_t n_008c7560(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008c7560u, "no native version"); }
void a_008c7560(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008c7560(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}

/* 0x8c5cf0 TRANSFER_MANAGER::get_offers_for_player */
__attribute__((weak)) const int n_has_008c5cf0 = 0;
__attribute__((weak)) uint32_t n_008c5cf0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008c5cf0u, "no native version"); }
void a_008c5cf0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008c5cf0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}
RT_WRAP(008c5cf0, native_008c5cf0)
{
    NATIVE_OR(008c5cf0);
}

/* 0x8c5e40 TRANSFER_MANAGER::get_exchange_offers_for_player */
__attribute__((weak)) const int n_has_008c5e40 = 0;
__attribute__((weak)) uint32_t n_008c5e40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008c5e40u, "no native version"); }
void a_008c5e40(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008c5e40(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(008c5e40, native_008c5e40)
{
    NATIVE_OR(008c5e40);
}

/* 0x5408c0 database_get_reputation_scope */
__attribute__((weak)) const int n_has_005408c0 = 0;
__attribute__((weak)) uint32_t n_005408c0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005408c0u, "no native version"); }
void a_005408c0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005408c0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x5407e0 database_get_staff_reputation_for_viewer */
__attribute__((weak)) const int n_has_005407e0 = 0;
__attribute__((weak)) uint32_t n_005407e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005407e0u, "no native version"); }
void a_005407e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005407e0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(005407e0, native_005407e0)
{
    NATIVE_OR(005407e0);
}

/* 0x53d980 database_is_staff_foreign */
__attribute__((weak)) const int n_has_0053d980 = 0;
__attribute__((weak)) uint32_t n_0053d980(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0053d980u, "no native version"); }
void a_0053d980(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0053d980(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x53d740 database_is_staff_eu_national */
__attribute__((weak)) const int n_has_0053d740 = 0;
__attribute__((weak)) uint32_t n_0053d740(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0053d740u, "no native version"); }
void a_0053d740(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0053d740(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(0053d740, native_0053d740)
{
    NATIVE_OR(0053d740);
}

/* 0x544590 staff_is_loan_listed */
__attribute__((weak)) const int n_has_00544590 = 0;
__attribute__((weak)) uint32_t n_00544590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00544590u, "no native version"); }
void a_00544590(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00544590(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00544590, native_00544590)
{
    NATIVE_OR(00544590);
}

/* 0x544410 non_player_attribute_rating */
__attribute__((weak)) const int n_has_00544410 = 0;
__attribute__((weak)) uint32_t n_00544410(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00544410u, "no native version"); }
void a_00544410(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00544410(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00544410, native_00544410)
{
    NATIVE_OR(00544410);
}

/* 0x544520 staff_is_transfer_listed_or_requested */
__attribute__((weak)) const int n_has_00544520 = 0;
__attribute__((weak)) uint32_t n_00544520(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00544520u, "no native version"); }
void a_00544520(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00544520(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00544520, native_00544520)
{
    NATIVE_OR(00544520);
}

/* 0x53ca90 database_get_club_manager */
__attribute__((weak)) const int n_has_0053ca90 = 0;
__attribute__((weak)) uint32_t n_0053ca90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0053ca90u, "no native version"); }
void a_0053ca90(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0053ca90(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(0053ca90, native_0053ca90)
{
    NATIVE_OR(0053ca90);
}

/* 0x53b900 database_is_national_team */
__attribute__((weak)) const int n_has_0053b900 = 0;
__attribute__((weak)) uint32_t n_0053b900(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0053b900u, "no native version"); }
void a_0053b900(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0053b900(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(0053b900, native_0053b900)
{
    NATIVE_OR(0053b900);
}

/* 0x5409b0 club_is_national_team */
__attribute__((weak)) const int n_has_005409b0 = 0;
__attribute__((weak)) uint32_t n_005409b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005409b0u, "no native version"); }
void a_005409b0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005409b0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(005409b0, native_005409b0)
{
    NATIVE_OR(005409b0);
}

/* 0x4cf5a0 CONTRACT_MANAGER::get_contract */
__attribute__((weak)) const int n_has_004cf5a0 = 0;
__attribute__((weak)) uint32_t n_004cf5a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x004cf5a0u, "no native version"); }
void a_004cf5a0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_004cf5a0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(004cf5a0, native_004cf5a0)
{
    NATIVE_OR(004cf5a0);
}

/* 0x4cf5f0 CONTRACT_MANAGER::get_contract_for_club */
__attribute__((weak)) const int n_has_004cf5f0 = 0;
__attribute__((weak)) uint32_t n_004cf5f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x004cf5f0u, "no native version"); }
void a_004cf5f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_004cf5f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(004cf5f0, native_004cf5f0)
{
    NATIVE_OR(004cf5f0);
}

/* 0x600a50 human_manager_is_human_club */
__attribute__((weak)) const int n_has_00600a50 = 0;
__attribute__((weak)) uint32_t n_00600a50(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00600a50u, "no native version"); }
void a_00600a50(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00600a50(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x600e90 human_manager_get_stand_in_manager */
__attribute__((weak)) const int n_has_00600e90 = 0;
__attribute__((weak)) uint32_t n_00600e90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00600e90u, "no native version"); }
void a_00600e90(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00600e90(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00600e90, native_00600e90)
{
    NATIVE_OR(00600e90);
}

/* 0x5fd210 HUMAN_MANAGER::is_on_holiday */
__attribute__((weak)) const int n_has_005fd210 = 0;
__attribute__((weak)) uint32_t n_005fd210(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005fd210u, "no native version"); }
void a_005fd210(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005fd210(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}

/* 0x5fea50 HUMAN_MANAGER::get_holiday_option */
__attribute__((weak)) const int n_has_005fea50 = 0;
__attribute__((weak)) uint32_t n_005fea50(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005fea50u, "no native version"); }
void a_005fea50(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005fea50(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(005fea50, native_005fea50)
{
    NATIVE_OR(005fea50);
}

/* 0x5a0590 FinanceTable::get_club_finance */
__attribute__((weak)) const int n_has_005a0590 = 0;
__attribute__((weak)) uint32_t n_005a0590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005a0590u, "no native version"); }
void a_005a0590(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005a0590(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(005a0590, native_005a0590)
{
    NATIVE_OR(005a0590);
}

/* 0x5986b0 Finance::get_wealth_band */
__attribute__((weak)) const int n_has_005986b0 = 0;
__attribute__((weak)) uint32_t n_005986b0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x005986b0u, "no native version"); }
void a_005986b0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_005986b0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x62c3d0 Injury::get_fatigue */
__attribute__((weak)) const int n_has_0062c3d0 = 0;
__attribute__((weak)) uint32_t n_0062c3d0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0062c3d0u, "no native version"); }
void a_0062c3d0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0062c3d0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(0062c3d0, native_0062c3d0)
{
    NATIVE_OR(0062c3d0);
}

/* 0x62ed70 Injury::get_player_injury */
__attribute__((weak)) const int n_has_0062ed70 = 0;
__attribute__((weak)) uint32_t n_0062ed70(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0062ed70u, "no native version"); }
void a_0062ed70(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0062ed70(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(0062ed70, native_0062ed70)
{
    NATIVE_OR(0062ed70);
}

/* 0x7c6830 PlayerStats::get_language_fluency */
__attribute__((weak)) const int n_has_007c6830 = 0;
__attribute__((weak)) uint32_t n_007c6830(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007c6830u, "no native version"); }
void a_007c6830(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007c6830(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(007c6830, native_007c6830)
{
    NATIVE_OR(007c6830);
}

/* 0x7c1e30 PlayerStats::get_stat */
__attribute__((weak)) const int n_has_007c1e30 = 0;
__attribute__((weak)) double n_007c1e30(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007c1e30u, "no native version"); }
void a_007c1e30(void)
{
    uint32_t sp = cpu.esp;
    double r = n_007c1e30(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    fpush(r);
    cpu.esp = sp + 20u;
}
RT_WRAP(007c1e30, native_007c1e30)
{
    NATIVE_OR(007c1e30);
}

/* 0x7c2150 player_stats_get_record_value */
__attribute__((weak)) const int n_has_007c2150 = 0;
__attribute__((weak)) double n_007c2150(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007c2150u, "no native version"); }
void a_007c2150(void)
{
    uint32_t sp = cpu.esp;
    double r = n_007c2150(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    fpush(r);
    cpu.esp = sp + 16u;
}
RT_WRAP(007c2150, native_007c2150)
{
    NATIVE_OR(007c2150);
}

/* 0x7c3920 PlayerStats::get_category_record */
__attribute__((weak)) const int n_has_007c3920 = 0;
__attribute__((weak)) uint32_t n_007c3920(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007c3920u, "no native version"); }
void a_007c3920(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007c3920(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}

/* 0x7c1950 PlayerStats 0x7c1950 */
__attribute__((weak)) const int n_has_007c1950 = 0;
__attribute__((weak)) uint32_t n_007c1950(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007c1950u, "no native version"); }
void a_007c1950(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007c1950(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(007c1950, native_007c1950)
{
    NATIVE_OR(007c1950);
}

/* 0x62c590 Injury::get_condition */
__attribute__((weak)) const int n_has_0062c590 = 0;
__attribute__((weak)) uint32_t n_0062c590(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0062c590u, "no native version"); }
void a_0062c590(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0062c590(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}

/* 0x8c7260 TRANSFER_MANAGER::find_work_permit */
__attribute__((weak)) const int n_has_008c7260 = 0;
__attribute__((weak)) uint32_t n_008c7260(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x008c7260u, "no native version"); }
void a_008c7260(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_008c7260(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(008c7260, native_008c7260)
{
    NATIVE_OR(008c7260);
}

/* 0x7f7490 SCOUT_MANAGER::is_player_shortlisted */
__attribute__((weak)) const int n_has_007f7490 = 0;
__attribute__((weak)) uint32_t n_007f7490(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007f7490u, "no native version"); }
void a_007f7490(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007f7490(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(007f7490, native_007f7490)
{
    NATIVE_OR(007f7490);
}

/* 0x54c8e0 Date::sub_days */
__attribute__((weak)) const int n_has_0054c8e0 = 0;
__attribute__((weak)) uint32_t n_0054c8e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0054c8e0u, "no native version"); }
void a_0054c8e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0054c8e0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(0054c8e0, native_0054c8e0)
{
    NATIVE_OR(0054c8e0);
}

/* 0x54c5b0 Date::add_days */
__attribute__((weak)) const int n_has_0054c5b0 = 0;
__attribute__((weak)) uint32_t n_0054c5b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0054c5b0u, "no native version"); }
void a_0054c5b0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0054c5b0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(0054c5b0, native_0054c5b0)
{
    NATIVE_OR(0054c5b0);
}

/* 0x417c10 Date::operator= */
__attribute__((weak)) const int n_has_00417c10 = 0;
__attribute__((weak)) uint32_t n_00417c10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00417c10u, "no native version"); }
void a_00417c10(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00417c10(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(00417c10, native_00417c10)
{
    NATIVE_OR(00417c10);
}

/* 0x90cfc0 utils_random */
__attribute__((weak)) const int n_has_0090cfc0 = 0;
__attribute__((weak)) uint32_t n_0090cfc0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x0090cfc0u, "no native version"); }
void a_0090cfc0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_0090cfc0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 4u;
}

/* 0x6bd760 CM3_MATCH_ENGINE::build_action_order */
__attribute__((weak)) const int n_has_006bd760 = 0;
__attribute__((weak)) uint32_t n_006bd760(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006bd760u, "no native version"); }
void a_006bd760(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006bd760(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006bd760, native_006bd760)
{
    NATIVE_OR(006bd760);
}

/* 0x6c3aa0 CM3_MATCH_ENGINE::update_offside_lines */
__attribute__((weak)) const int n_has_006c3aa0 = 0;
__attribute__((weak)) uint32_t n_006c3aa0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c3aa0u, "no native version"); }
void a_006c3aa0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c3aa0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006c3aa0, native_006c3aa0)
{
    NATIVE_OR(006c3aa0);
}

/* 0x6c4130 CM3_MATCH_ENGINE::get_offside_margin */
__attribute__((weak)) const int n_has_006c4130 = 0;
__attribute__((weak)) uint32_t n_006c4130(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c4130u, "no native version"); }
void a_006c4130(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c4130(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006c4130, native_006c4130)
{
    NATIVE_OR(006c4130);
}

/* 0x717410 MATCH_PLAYER::get_position */
__attribute__((weak)) const int n_has_00717410 = 0;
__attribute__((weak)) uint32_t n_00717410(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00717410u, "no native version"); }
void a_00717410(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00717410(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00717410, native_00717410)
{
    NATIVE_OR(00717410);
}

/* 0x6c6a30 CM3_MATCH_ENGINE::find_best_pass_receiver */
__attribute__((weak)) const int n_has_006c6a30 = 0;
__attribute__((weak)) uint32_t n_006c6a30(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c6a30u, "no native version"); }
void a_006c6a30(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c6a30(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u), rd32(g_mem, sp + 32u));
    cpu.eax = r;
    cpu.esp = sp + 36u;
}
RT_WRAP(006c6a30, native_006c6a30)
{
    NATIVE_OR(006c6a30);
}

/* 0x6bce80 CM3_MATCH_ENGINE::choose_move_cell */
__attribute__((weak)) const int n_has_006bce80 = 0;
__attribute__((weak)) uint32_t n_006bce80(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006bce80u, "no native version"); }
void a_006bce80(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006bce80(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(006bce80, native_006bce80)
{
    NATIVE_OR(006bce80);
}

/* 0x6f9f90 MATCH_PLAYER::is_cell_in_view */
__attribute__((weak)) const int n_has_006f9f90 = 0;
__attribute__((weak)) uint32_t n_006f9f90(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006f9f90u, "no native version"); }
void a_006f9f90(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006f9f90(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u));
    cpu.eax = r;
    cpu.esp = sp + 28u;
}
RT_WRAP(006f9f90, native_006f9f90)
{
    NATIVE_OR(006f9f90);
}

/* 0x6bc030 CM3_MATCH_ENGINE::choose_marking_target */
__attribute__((weak)) const int n_has_006bc030 = 0;
__attribute__((weak)) uint32_t n_006bc030(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006bc030u, "no native version"); }
void a_006bc030(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006bc030(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006bc030, native_006bc030)
{
    NATIVE_OR(006bc030);
}

/* 0x6c30e0 CM3_MATCH_ENGINE::find_nearest_outfield_player */
__attribute__((weak)) const int n_has_006c30e0 = 0;
__attribute__((weak)) uint32_t n_006c30e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c30e0u, "no native version"); }
void a_006c30e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c30e0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(006c30e0, native_006c30e0)
{
    NATIVE_OR(006c30e0);
}

/* 0x6c3950 CM3_MATCH_ENGINE::min_outfield_distance_to_cell */
__attribute__((weak)) const int n_has_006c3950 = 0;
__attribute__((weak)) double n_006c3950(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c3950u, "no native version"); }
void a_006c3950(void)
{
    uint32_t sp = cpu.esp;
    double r = n_006c3950(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    fpush(r);
    cpu.esp = sp + 20u;
}
RT_WRAP(006c3950, native_006c3950)
{
    NATIVE_OR(006c3950);
}

/* 0x6c3a00 CM3_MATCH_ENGINE::count_players_near_cell */
__attribute__((weak)) const int n_has_006c3a00 = 0;
__attribute__((weak)) uint32_t n_006c3a00(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c3a00u, "no native version"); }
void a_006c3a00(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c3a00(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u));
    cpu.eax = r;
    cpu.esp = sp + 20u;
}
RT_WRAP(006c3a00, native_006c3a00)
{
    NATIVE_OR(006c3a00);
}

/* 0x6c3010 CM3_MATCH_ENGINE::is_closest_teammate_to_cell */
__attribute__((weak)) const int n_has_006c3010 = 0;
__attribute__((weak)) uint32_t n_006c3010(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c3010u, "no native version"); }
void a_006c3010(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c3010(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u));
    cpu.eax = r;
    cpu.esp = sp + 16u;
}
RT_WRAP(006c3010, native_006c3010)
{
    NATIVE_OR(006c3010);
}

/* 0x6f09f0 MATCH_PLAYER::move_to */
__attribute__((weak)) const int n_has_006f09f0 = 0;
__attribute__((weak)) uint32_t n_006f09f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006f09f0u, "no native version"); }
void a_006f09f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006f09f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    cpu.eax = r;
    cpu.esp = sp + 24u;
}
RT_WRAP(006f09f0, native_006f09f0)
{
    NATIVE_OR(006f09f0);
}

/* 0x6fad40 MATCH_PLAYER::pass */
__attribute__((weak)) const int n_has_006fad40 = 0;
__attribute__((weak)) uint32_t n_006fad40(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006fad40u, "no native version"); }
void a_006fad40(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006fad40(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u));
    cpu.eax = r;
    cpu.esp = sp + 32u;
}
RT_WRAP(006fad40, native_006fad40)
{
    NATIVE_OR(006fad40);
}

/* 0x6fa490 MATCH_PLAYER::play_ball_into_area */
__attribute__((weak)) const int n_has_006fa490 = 0;
__attribute__((weak)) uint32_t n_006fa490(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006fa490u, "no native version"); }
void a_006fa490(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006fa490(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006fa490, native_006fa490)
{
    NATIVE_OR(006fa490);
}

/* 0x6fa250 MATCH_PLAYER::play_pass_to */
__attribute__((weak)) const int n_has_006fa250 = 0;
__attribute__((weak)) uint32_t n_006fa250(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006fa250u, "no native version"); }
void a_006fa250(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006fa250(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    cpu.eax = r;
    cpu.esp = sp + 24u;
}
RT_WRAP(006fa250, native_006fa250)
{
    NATIVE_OR(006fa250);
}

/* 0x700bd0 MATCH_PLAYER::get_shot_score */
__attribute__((weak)) const int n_has_00700bd0 = 0;
__attribute__((weak)) uint32_t n_00700bd0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00700bd0u, "no native version"); }
void a_00700bd0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00700bd0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(00700bd0, native_00700bd0)
{
    NATIVE_OR(00700bd0);
}

/* 0x6f4aa0 MATCH_PLAYER::update_match_rating */
__attribute__((weak)) const int n_has_006f4aa0 = 0;
__attribute__((weak)) uint32_t n_006f4aa0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006f4aa0u, "no native version"); }
void a_006f4aa0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006f4aa0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006f4aa0, native_006f4aa0)
{
    NATIVE_OR(006f4aa0);
}

/* 0x6f44a0 MATCH_PLAYER::roll_current_ratings */
__attribute__((weak)) const int n_has_006f44a0 = 0;
__attribute__((weak)) uint32_t n_006f44a0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006f44a0u, "no native version"); }
void a_006f44a0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006f44a0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006f44a0, native_006f44a0)
{
    NATIVE_OR(006f44a0);
}

/* 0x6f55c0 MATCH_PLAYER::update_ratings_and_condition */
__attribute__((weak)) const int n_has_006f55c0 = 0;
__attribute__((weak)) uint32_t n_006f55c0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006f55c0u, "no native version"); }
void a_006f55c0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006f55c0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006f55c0, native_006f55c0)
{
    NATIVE_OR(006f55c0);
}

/* 0x6eecb0 MATCH_PLAYER::calc_ratings */
__attribute__((weak)) const int n_has_006eecb0 = 0;
__attribute__((weak)) uint32_t n_006eecb0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006eecb0u, "no native version"); }
void a_006eecb0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006eecb0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006eecb0, native_006eecb0)
{
    NATIVE_OR(006eecb0);
}

/* 0x6ec010 MATCH_PLAYER::calc_match_attributes */
__attribute__((weak)) const int n_has_006ec010 = 0;
__attribute__((weak)) uint32_t n_006ec010(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006ec010u, "no native version"); }
void a_006ec010(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006ec010(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006ec010, native_006ec010)
{
    NATIVE_OR(006ec010);
}

/* 0x6cfe10 CM3_MATCH_ENGINE 0x6cfe10 */
__attribute__((weak)) const int n_has_006cfe10 = 0;
__attribute__((weak)) uint32_t n_006cfe10(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006cfe10u, "no native version"); }
void a_006cfe10(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006cfe10(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u));
    cpu.eax = r;
    cpu.esp = sp + 24u;
}
RT_WRAP(006cfe10, native_006cfe10)
{
    NATIVE_OR(006cfe10);
}

/* 0x6c87e0 CM3_MATCH_ENGINE::get_opposition_challenge */
__attribute__((weak)) const int n_has_006c87e0 = 0;
__attribute__((weak)) uint32_t n_006c87e0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c87e0u, "no native version"); }
void a_006c87e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c87e0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u), rd32(g_mem, sp + 12u), rd32(g_mem, sp + 16u), rd32(g_mem, sp + 20u), rd32(g_mem, sp + 24u), rd32(g_mem, sp + 28u), rd32(g_mem, sp + 32u), rd32(g_mem, sp + 36u));
    cpu.eax = r;
    cpu.esp = sp + 40u;
}
RT_WRAP(006c87e0, native_006c87e0)
{
    NATIVE_OR(006c87e0);
}

/* 0x6c0c60 CM3_MATCH_ENGINE 0x6c0c60 (the strength of a side in a quick match) */
__attribute__((weak)) const int n_has_006c0c60 = 0;
__attribute__((weak)) uint32_t n_006c0c60(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c0c60u, "no native version"); }
void a_006c0c60(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c0c60(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006c0c60, native_006c0c60)
{
    NATIVE_OR(006c0c60);
}

/* 0x6c06b0 CM3_MATCH_ENGINE 0x6c06b0 */
__attribute__((weak)) const int n_has_006c06b0 = 0;
__attribute__((weak)) uint32_t n_006c06b0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c06b0u, "no native version"); }
void a_006c06b0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c06b0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006c06b0, native_006c06b0)
{
    NATIVE_OR(006c06b0);
}

/* 0x6c07a0 CM3_MATCH_ENGINE 0x6c07a0 */
__attribute__((weak)) const int n_has_006c07a0 = 0;
__attribute__((weak)) uint32_t n_006c07a0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c07a0u, "no native version"); }
void a_006c07a0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c07a0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006c07a0, native_006c07a0)
{
    NATIVE_OR(006c07a0);
}

/* 0x6c0a70 CM3_MATCH_ENGINE 0x6c0a70 */
__attribute__((weak)) const int n_has_006c0a70 = 0;
__attribute__((weak)) uint32_t n_006c0a70(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c0a70u, "no native version"); }
void a_006c0a70(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c0a70(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006c0a70, native_006c0a70)
{
    NATIVE_OR(006c0a70);
}

/* 0x6c2050 CM3_MATCH_ENGINE 0x6c2050 */
__attribute__((weak)) const int n_has_006c2050 = 0;
__attribute__((weak)) uint32_t n_006c2050(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c2050u, "no native version"); }
void a_006c2050(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c2050(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006c2050, native_006c2050)
{
    NATIVE_OR(006c2050);
}

/* 0x6c23f0 CM3_MATCH_ENGINE 0x6c23f0 */
__attribute__((weak)) const int n_has_006c23f0 = 0;
__attribute__((weak)) uint32_t n_006c23f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1, uint32_t a2)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c23f0u, "no native version"); }
void a_006c23f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c23f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u), rd32(g_mem, sp + 8u));
    cpu.eax = r;
    cpu.esp = sp + 12u;
}
RT_WRAP(006c23f0, native_006c23f0)
{
    NATIVE_OR(006c23f0);
}

/* 0x6c2750 CM3_MATCH_ENGINE 0x6c2750 */
__attribute__((weak)) const int n_has_006c2750 = 0;
__attribute__((weak)) uint32_t n_006c2750(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c2750u, "no native version"); }
void a_006c2750(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c2750(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006c2750, native_006c2750)
{
    NATIVE_OR(006c2750);
}

/* 0x6c2880 CM3_MATCH_ENGINE 0x6c2880 */
__attribute__((weak)) const int n_has_006c2880 = 0;
__attribute__((weak)) uint32_t n_006c2880(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006c2880u, "no native version"); }
void a_006c2880(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006c2880(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(006c2880, native_006c2880)
{
    NATIVE_OR(006c2880);
}

/* 0x6e1cf0 match_man_get_captain_score */
__attribute__((weak)) const int n_has_006e1cf0 = 0;
__attribute__((weak)) uint32_t n_006e1cf0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x006e1cf0u, "no native version"); }
void a_006e1cf0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_006e1cf0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(006e1cf0, native_006e1cf0)
{
    NATIVE_OR(006e1cf0);
}

/* 0x7103e0 MATCH_PLAYER::take_turn */
__attribute__((weak)) const int n_has_007103e0 = 0;
__attribute__((weak)) uint32_t n_007103e0(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007103e0u, "no native version"); }
void a_007103e0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007103e0(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(007103e0, native_007103e0)
{
    NATIVE_OR(007103e0);
}

/* 0x7109f0 MATCH_PLAYER::decide_ball_action */
__attribute__((weak)) const int n_has_007109f0 = 0;
__attribute__((weak)) uint32_t n_007109f0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x007109f0u, "no native version"); }
void a_007109f0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_007109f0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(007109f0, native_007109f0)
{
    NATIVE_OR(007109f0);
}

/* 0x714d40 MATCH_PLAYER::choose_defensive_off_ball_move */
__attribute__((weak)) const int n_has_00714d40 = 0;
__attribute__((weak)) uint32_t n_00714d40(uint32_t sp, uint32_t ra, uint32_t ecx)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00714d40u, "no native version"); }
void a_00714d40(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00714d40(sp, rd32(g_mem, sp), cpu.ecx);
    cpu.eax = r;
    cpu.esp = sp + 4u;
}
RT_WRAP(00714d40, native_00714d40)
{
    NATIVE_OR(00714d40);
}

/* 0x713fc0 MATCH_PLAYER::choose_attacking_off_ball_move */
__attribute__((weak)) const int n_has_00713fc0 = 0;
__attribute__((weak)) uint32_t n_00713fc0(uint32_t sp, uint32_t ra, uint32_t ecx, uint32_t a1)
{ (void)sp; (void)ra; (void)ecx; native_fatal(0x00713fc0u, "no native version"); }
void a_00713fc0(void)
{
    uint32_t sp = cpu.esp;
    uint32_t r = n_00713fc0(sp, rd32(g_mem, sp), cpu.ecx, rd32(g_mem, sp + 4u));
    cpu.eax = r;
    cpu.esp = sp + 8u;
}
RT_WRAP(00713fc0, native_00713fc0)
{
    NATIVE_OR(00713fc0);
}

const uint32_t native_addr[NI_COUNT] = {
    0x0083a730u,
    0x00844660u,
    0x0083cb40u,
    0x0083b6e0u,
    0x0083f3a0u,
    0x00840d80u,
    0x00844780u,
    0x0084a020u,
    0x00842c00u,
    0x00842e10u,
    0x00843e10u,
    0x00846920u,
    0x0084b180u,
    0x0084b6f0u,
    0x0084af00u,
    0x008423f0u,
    0x00843800u,
    0x00844540u,
    0x00849ce0u,
    0x0083bd00u,
    0x0084b230u,
    0x0069d1b0u,
    0x0069fc60u,
    0x006e6340u,
    0x006e86d0u,
    0x006e2000u,
    0x006e2f20u,
    0x008cca10u,
    0x008c7560u,
    0x008c5cf0u,
    0x008c5e40u,
    0x005408c0u,
    0x005407e0u,
    0x0053d980u,
    0x0053d740u,
    0x00544590u,
    0x00544410u,
    0x00544520u,
    0x0053ca90u,
    0x0053b900u,
    0x005409b0u,
    0x004cf5a0u,
    0x004cf5f0u,
    0x00600a50u,
    0x00600e90u,
    0x005fd210u,
    0x005fea50u,
    0x005a0590u,
    0x005986b0u,
    0x0062c3d0u,
    0x0062ed70u,
    0x007c6830u,
    0x007c1e30u,
    0x007c2150u,
    0x007c3920u,
    0x007c1950u,
    0x0062c590u,
    0x008c7260u,
    0x007f7490u,
    0x0054c8e0u,
    0x0054c5b0u,
    0x00417c10u,
    0x0090cfc0u,
    0x006bd760u,
    0x006c3aa0u,
    0x006c4130u,
    0x00717410u,
    0x006c6a30u,
    0x006bce80u,
    0x006f9f90u,
    0x006bc030u,
    0x006c30e0u,
    0x006c3950u,
    0x006c3a00u,
    0x006c3010u,
    0x006f09f0u,
    0x006fad40u,
    0x006fa490u,
    0x006fa250u,
    0x00700bd0u,
    0x006f4aa0u,
    0x006f44a0u,
    0x006f55c0u,
    0x006eecb0u,
    0x006ec010u,
    0x006cfe10u,
    0x006c87e0u,
    0x006c0c60u,
    0x006c06b0u,
    0x006c07a0u,
    0x006c0a70u,
    0x006c2050u,
    0x006c23f0u,
    0x006c2750u,
    0x006c2880u,
    0x006e1cf0u,
    0x007103e0u,
    0x007109f0u,
    0x00714d40u,
    0x00713fc0u,
};
const uint8_t native_wrapped[NI_COUNT] = {
    1,
    0,
    0,
    1,
    0,
    1,
    0,
    1,
    1,
    1,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    1,
    0,
    1,
    1,
    1,
    1,
    0,
    0,
    1,
    2,
    0,
    1,
    0,
    0,
    2,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    2,
    0,
    1,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    2,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    2,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
const uint8_t native_float[NI_COUNT] = {
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
const int *const native_has[NI_COUNT] = {
    &n_has_0083a730,
    &n_has_00844660,
    &n_has_0083cb40,
    &n_has_0083b6e0,
    &n_has_0083f3a0,
    &n_has_00840d80,
    &n_has_00844780,
    &n_has_0084a020,
    &n_has_00842c00,
    &n_has_00842e10,
    &n_has_00843e10,
    &n_has_00846920,
    &n_has_0084b180,
    &n_has_0084b6f0,
    &n_has_0084af00,
    &n_has_008423f0,
    &n_has_00843800,
    &n_has_00844540,
    &n_has_00849ce0,
    &n_has_0083bd00,
    &n_has_0084b230,
    &n_has_0069d1b0,
    &n_has_0069fc60,
    &n_has_006e6340,
    &n_has_006e86d0,
    &n_has_006e2000,
    &n_has_006e2f20,
    &n_has_008cca10,
    &n_has_008c7560,
    &n_has_008c5cf0,
    &n_has_008c5e40,
    &n_has_005408c0,
    &n_has_005407e0,
    &n_has_0053d980,
    &n_has_0053d740,
    &n_has_00544590,
    &n_has_00544410,
    &n_has_00544520,
    &n_has_0053ca90,
    &n_has_0053b900,
    &n_has_005409b0,
    &n_has_004cf5a0,
    &n_has_004cf5f0,
    &n_has_00600a50,
    &n_has_00600e90,
    &n_has_005fd210,
    &n_has_005fea50,
    &n_has_005a0590,
    &n_has_005986b0,
    &n_has_0062c3d0,
    &n_has_0062ed70,
    &n_has_007c6830,
    &n_has_007c1e30,
    &n_has_007c2150,
    &n_has_007c3920,
    &n_has_007c1950,
    &n_has_0062c590,
    &n_has_008c7260,
    &n_has_007f7490,
    &n_has_0054c8e0,
    &n_has_0054c5b0,
    &n_has_00417c10,
    &n_has_0090cfc0,
    &n_has_006bd760,
    &n_has_006c3aa0,
    &n_has_006c4130,
    &n_has_00717410,
    &n_has_006c6a30,
    &n_has_006bce80,
    &n_has_006f9f90,
    &n_has_006bc030,
    &n_has_006c30e0,
    &n_has_006c3950,
    &n_has_006c3a00,
    &n_has_006c3010,
    &n_has_006f09f0,
    &n_has_006fad40,
    &n_has_006fa490,
    &n_has_006fa250,
    &n_has_00700bd0,
    &n_has_006f4aa0,
    &n_has_006f44a0,
    &n_has_006f55c0,
    &n_has_006eecb0,
    &n_has_006ec010,
    &n_has_006cfe10,
    &n_has_006c87e0,
    &n_has_006c0c60,
    &n_has_006c06b0,
    &n_has_006c07a0,
    &n_has_006c0a70,
    &n_has_006c2050,
    &n_has_006c23f0,
    &n_has_006c2750,
    &n_has_006c2880,
    &n_has_006e1cf0,
    &n_has_007103e0,
    &n_has_007109f0,
    &n_has_00714d40,
    &n_has_00713fc0,
};
