/* A goal difference column in the league tables (0.8.0 slice 18, issue 105). */
#include "win.h"
#include "options.h"
#include "screen_text.h"

#include <stdio.h>
#include <string.h>

extern const uint32_t rt_site_table_area, rt_site_table_head_against, rt_site_table_for, rt_site_table_against;

#define SCREENS 0xb74450u
#define LABEL_CREATE 0x804100u      /* thiscall on the screen stack (area, column, row, style, colour, text_flags,
                                     * font, text_colour, text) */
#define SCRATCH (0xde1f64u + 1600u)
#define SCRATCH_SIZE 256u

static struct {
    int pending;                /* area_before changed the call */
    TableGdLife life;           /* the table area of this build, or -1 (screen_text.h) */
    int creating;               /* the runtime makes its own widget: no column move */
    int have_for, goals_for;    /* the For text of the row being built */
    int site;                   /* 0 none, 1 heading, 2 For, 3 Ag: of the label call in progress */
    uint32_t args[9];           /* its arguments */
    char text[32];
} gd = {0, {-1}, 0, 0, 0, 0, {0}, ""};
static uint8_t scratch_saved[SCRATCH_SIZE];

/* From the area create wrap (display.c), before the original. */
void table_gd_area_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_table_area) return;
    gd.pending = 0;
    screen_gd_begin(&gd.life);
    gd.have_for = 0;
    if (!options_bool(OPT_GOAL_DIFFERENCE) || rt_arg(4) != TABLE_COLUMNS) return;
    uint32_t weights = rt_arg(5);
    if (!weights) return;
    uint8_t in[TABLE_COLUMNS], out[TABLE_COLUMNS + 1];
    memcpy(in, g_mem + weights, TABLE_COLUMNS);
    screen_table_weights(in, out);
    memcpy(scratch_saved, g_mem + SCRATCH, SCRATCH_SIZE);
    memcpy(g_mem + SCRATCH, out, TABLE_COLUMNS + 1);
    wr32(g_mem, cpu.esp + 4 + 4 * 4, TABLE_COLUMNS + 1);
    wr32(g_mem, cpu.esp + 4 + 4 * 5, SCRATCH);
    gd.pending = 1;
}

/* From the area create wrap, after the original. */
void table_gd_area_after(int area, int unwound)
{
    if (!gd.pending) return;
    gd.pending = 0;
    memcpy(g_mem + SCRATCH, scratch_saved, SCRATCH_SIZE);
    screen_gd_area(&gd.life, area, unwound);
}

/* From the widget create wrap, before the original: the widgets of the table area move from the original column to
 * the new one. */
void table_gd_widget_before(void)
{
    if (gd.life.area < 0) return;
    int c = (int)rt_arg(5), n = screen_gd_widget_column(&gd.life, (int16_t)rt_arg(17), c, gd.creating);
    if (n != c) wr32(g_mem, cpu.esp + 4 + 4 * 5, (uint32_t)n);
}

/* From the label create wrap (columns.c), before the original: remembers the call of a heading or cell. */
void table_gd_label_before(void)
{
    gd.site = 0;
    if (gd.life.area < 0) return;
    uint32_t ret = rd32(g_mem, cpu.esp);
    int site = ret == rt_site_table_head_against ? 1 : ret == rt_site_table_for ? 2 : ret == rt_site_table_against ? 3 : 0;
    if (!site || (int16_t)rt_arg(0) != gd.life.area) return;
    gd.site = site;
    for (int i = 0; i < 9; i++) gd.args[i] = rt_arg(i);
    const char *t = gd.args[8] ? win_str(gd.args[8]) : "";
    snprintf(gd.text, sizeof gd.text, "%s", t);
}

static void make_label(const char *text)
{
    uint8_t keep[SCRATCH_SIZE];
    memcpy(keep, g_mem + SCRATCH, SCRATCH_SIZE);
    win_put_str(SCRATCH, text, SCRATCH_SIZE);
    uint32_t a[9] = {gd.args[0], (uint32_t)TABLE_GD_COLUMN, gd.args[2], gd.args[3], gd.args[4], gd.args[5],
                     gd.args[6], gd.args[7], SCRATCH};
    Cpu saved = cpu;
    cpu.ecx = SCREENS;
    gd.creating = 1;
    rt_callback(LABEL_CREATE, 9, a);
    gd.creating = 0;
    cpu = saved;
    memcpy(g_mem + SCRATCH, keep, SCRATCH_SIZE);
}

/* From the label create wrap, after the original (it did not unwind). */
void table_gd_label_after(void)
{
    int site = gd.site;
    gd.site = 0;
    if (!site) return;
    int v;
    if (site == 1) {
        make_label("GD");
    } else if (site == 2) {
        gd.have_for = screen_count_text(gd.text, &v);
        gd.goals_for = gd.have_for ? v : 0;
    } else if (gd.have_for && screen_count_text(gd.text, &v)) {
        char d[16];
        screen_gd_text(gd.goals_for, v, d, sizeof d);
        make_label(d);
        gd.have_for = 0;
    }
}

/* The end of the table tab build 0x491380, called by its wrap in season_round_names_game.c after the build, also when
 * it unwinds. */
void table_gd_end(void)
{
    screen_gd_end(&gd.life);
    gd.pending = 0;
    gd.site = 0;
    gd.have_for = 0;
}
