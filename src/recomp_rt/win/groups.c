/* Attribute groups. */
#include "win.h"
#include "options.h"
#include "groups_layout.h"
#include "profile_pitch.h"

#include <string.h>

extern const uint32_t rt_site_profile_area;
extern const uint32_t rt_site_profile_name;
extern const uint32_t rt_site_profile_value;

#define TABLE 0xddf570u          /* the game's cells: 31 sorted attributes, then the five rows */
#define CELL 0x65u               /* a name of 100 bytes, then the value byte */
#define VALUE 0x64u
#define CELLS 36u
#define ATTRIBUTE_NAME 0x5428a0u /* cdecl (attribute 1..31, text, size, 0): the attribute's name */
#define KNOWN 0x543280u       /* cdecl (viewer, staff, attribute): 1 when the viewer knows the attribute */
#define RATING 0x544380u      /* cdecl (player data, byte): a relative attribute as a 1 to 20 rating */
#define MASKED 0xf9u          /* the value of an attribute that the viewer does not know (0x5434c6) */
#define YELLOW 0xaebdecu         /* the colour global of the values and the "Born" line */
#define BUTTON_MARK 2            /* second byte of the name of a button cell */
#define NO_LABEL_MARK 3          /* second byte of the name of a cell that gets no labels */
#define SCREENS 0xb74450u        /* thiscall on it: the cell creates */
#define CELL_BUTTON 0x8040a0u    /* (area, column, row, style, colour, flags, font, text colour, text, id, data) */
#define BUTTON_COLOUR 0xaebe04u  /* u16 colours of the page buttons of the profile (0x87bea5, 0x87be92) */
#define BUTTON_TEXT 0xae3184u
#define PAGE_ID 0x60u            /* the button's id; no test of the profile's input 0x888260 has it */
#define DISPLAYS 0xb74c4cu       /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au    /* s16: the player slot that has the turn */
#define PLAYER_SLOTS 32
#define WIDGET_ID 0xba966u       /* Display + this + w * 0x18c: the id of widget w */
#define REBUILD 0xfffffff5u      /* -0xb: the screen builds again, as the page buttons do (0x88b4a1) */
#define MARK 1                   /* first byte of the name of a heading or blank cell */
#define LOAN_X 0x22eu            /* the left edge of On Loan: the third of three columns (0x6e + 0x29e * 10 / 15) */
#define LOAN_X_FOUR 0x1bdu       /* the third of four columns of the weights below (0x6e + 0x29e * 14 / 28) */

/* Scratch text: the end of the game's text buffer 0xde1f64, as in columns.c (other bytes). */
#define SCRATCH (0xde1f64u + 1400u)

static struct {
    int widened;                 /* the area of the last profile build got rows rows */
    int page[PLAYER_SLOTS];      /* per player slot, the page of the option hidden_attributes: 1 the hidden ones */
    uint32_t table;              /* the runtime's table, GROUP_COLUMNS * GROUP_ROWS cells */
    uint32_t first;              /* the value byte of the first cell of the table in use */
    uint32_t count;              /* the cells in use */
    int blank_value;             /* the next value label of the profile gets an empty text */
    int no_value;                /* the next value label of the profile is not made */
    int columns;                 /* the columns of the last profile build: 3, or 4 for hidden_attributes = column */
    uint32_t weights;            /* the area's weights for four columns (guest memory) */
} groups = {0, {0}, 0, TABLE + VALUE, CELLS, 0, GROUP_COLUMNS, 0};

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* 1 when the player data is a goalkeeper's, from his position ratings (groups_is_keeper). */
static int is_keeper(uint32_t data)
{
    if (!data) return 0;
    signed char ratings[GROUP_RATINGS];
    for (int i = 0; i < GROUP_RATINGS; i++) ratings[i] = (signed char)rd8(g_mem, data + 0x0f + (uint32_t)i);
    return groups_is_keeper(ratings);
}

static int *page_of_slot(void)
{
    uint32_t slot = rd16(g_mem, PLAYER_SLOT);
    return &groups.page[slot < PLAYER_SLOTS ? slot : 0];
}

/* The game's cell of attribute k (1 to 31) by its name, or 0. */
static uint32_t attribute_cell(int k)
{
    char name[CELL];
    uint32_t a[4] = {(uint32_t)k, SCRATCH, 100, 0};
    char keep[100];
    memcpy(keep, g_mem + SCRATCH, sizeof keep);
    call_cdecl(ATTRIBUTE_NAME, 4, a);
    snprintf(name, sizeof name, "%s", win_str(SCRATCH));
    memcpy(g_mem + SCRATCH, keep, sizeof keep);
    for (uint32_t i = 0; i < 31; i++)
        if (!strcmp(win_str(TABLE + i * CELL), name)) return TABLE + i * CELL;
    return 0;
}

/* The cell of a hidden attribute (CELL_ONE_ON_ONES to CELL_DIRTINESS) at to, with its value as the profile's getter
 * 0x543440 gives the others: 0xf9 when the viewer does not know it. */
static void hidden_cell(uint32_t to, int k, uint32_t viewer, uint32_t staff)
{
    uint32_t data = rd32(g_mem, staff + 0x61);
    int where = 0, offset = 0;
    groups_hidden_source(k, &where, &offset);
    memset(g_mem + to, 0, CELL);
    win_put_str(to, groups_hidden_name(k), VALUE - 1);
    uint32_t known[3] = {viewer, staff, k == CELL_ONE_ON_ONES ? 32u : 33u};
    uint8_t value;
    if (!data) value = 0;
    else if (!(call_cdecl(KNOWN, 3, known) & 0xff)) value = MASKED;
    else if (where == 2) {
        uint32_t a[2] = {data, (uint32_t)(int32_t)(int8_t)rd8(g_mem, data + (uint32_t)offset)};
        value = (uint8_t)call_cdecl(RATING, 2, a);
    } else value = rd8(g_mem, (where == 1 ? staff : data) + (uint32_t)offset);
    wr8(g_mem, to + VALUE, value);
}

/* The option hidden_attributes as the profile uses it: with position_fit the pitch takes the right of the table, four
 * columns do not fit, and column shows as page (the button). */
static int hidden_mode(void)
{
    int v = options_enum(OPT_HIDDEN_ATTRIBUTES);
    return v == HIDDEN_COLUMN && options_bool(OPT_POSITION_FIT) ? HIDDEN_PAGE : v;
}

/* 1 when the profile uses the runtime's table: the groups layout, or the hidden attributes, which need it for their
 * button and page (with attribute_groups off, in the original's layout: issue 227). */
static int own_table(void)
{
    return options_bool(OPT_ATTRIBUTE_GROUPS) || hidden_mode() != HIDDEN_OFF;
}

/* Called by the build 0x87a510 at 0x87a81e, when the game's table is full. esp is the build's stack pointer. */
uint32_t rt_groups_cells(uint32_t esp)
{
    groups.first = TABLE + VALUE;
    groups.count = CELLS;
    groups.blank_value = 0;
    groups.no_value = 0;
    uint32_t keep_esp = cpu.esp;
    cpu.esp = esp - 64;
    profile_pitch_build(rd32(g_mem, esp + 0x20));
    cpu.esp = keep_esp;
    if (!own_table() || !groups.widened) return groups.count;
    groups.widened = 0;
    if (!groups.table) groups.table = win_static_alloc(GROUP_COLUMNS_MAX * GROUP_ROWS * CELL);
    /* The generated code keeps its registers in locals: the calls of the game's functions below push
     * below the build's own stack. */
    cpu.esp = esp - 64;
    uint32_t staff = rd32(g_mem, esp + 0x20), viewer = rd32(g_mem, esp + 0x70);
    GroupLayout l;
    int keeper = staff ? is_keeper(rd32(g_mem, staff + 0x61)) : 0;
    /* Issue 227: with attribute_groups off the hidden attributes keep the original's layout on their first page. */
    int grouped = options_bool(OPT_ATTRIBUTE_GROUPS);
    if (groups.columns > GROUP_COLUMNS) {
        groups_layout_column(keeper, *page_of_slot(), grouped, &l);
        wr8(g_mem, esp + 0x1f, 0);                       /* the fourth column's count (see the head) */
    } else if (hidden_mode() == HIDDEN_PAGE && staff && rd32(g_mem, staff + 0x61))
        groups_layout_hidden(keeper, *page_of_slot(), grouped, &l);
    else if (grouped) groups_layout(keeper, hidden_mode() != HIDDEN_OFF, &l);
    else groups_layout_original(&l);
    uint32_t to = groups.table;
    int columns = GROUP_COLUMNS + l.fourth;
    /* On Loan, the last cell of the third column in use, draws its text over the fourth column. */
    int loan_row = grouped ? GROUP_ROWS - 1 : GROUP_TABLE_ROWS - 1;
    for (int c = 0; c < columns; c++)
        for (int r = 0; r < GROUP_ROWS; r++, to += CELL) {
            int k = l.cell[c][r];
            uint32_t from = k >= 1 && k <= 31 ? attribute_cell(k)
                : k >= CELL_FOOT && k <= CELL_ON_LOAN ? TABLE + (uint32_t)(31 + k - CELL_FOOT) * CELL
                : k >= CELL_TABLE && k < CELL_TABLE + GROUP_TABLE_CELLS ? TABLE + (uint32_t)(k - CELL_TABLE) * CELL : 0;
            if (from) {
                memcpy(g_mem + to, g_mem + from, CELL);
                continue;
            }
            if (groups_hidden_name(k) && staff) {
                hidden_cell(to, k, viewer, staff);
                continue;
            }
            const char *h = groups_heading(k), *b = groups_button(k);
            memset(g_mem + to, 0, CELL);
            wr8(g_mem, to, MARK);
            if (b) wr8(g_mem, to + 1, BUTTON_MARK);
            else if (c == GROUP_COLUMNS && r == loan_row) wr8(g_mem, to + 1, NO_LABEL_MARK);
            if (h || b) win_put_str(to + (b ? 2 : 1), b ? b : h, VALUE - 3);
        }
    cpu.esp = keep_esp;
    groups.first = groups.table + VALUE;
    groups.count = (uint32_t)(columns * GROUP_ROWS);
    return groups.count;
}

uint32_t rt_groups_table(void) { return groups.first; }
uint32_t rt_groups_count(void) { return groups.count; }
/* The constants of the cell loop for the columns of the last area create (see the head): 2, 5, 6 and 0x22e or 0x238
 * with three columns, as in the original. */
uint32_t rt_groups_last_column(void) { return (uint32_t)groups.columns - 1u; }
uint32_t rt_groups_last_value_column(void) { return 2u * (uint32_t)groups.columns - 1u; }
uint32_t rt_groups_area_columns(void) { return 2u * (uint32_t)groups.columns; }
uint32_t rt_groups_loan_x(uint32_t x)
{
    return (uint32_t)profile_pitch_loan_x((int)(groups.columns > GROUP_COLUMNS ? x - LOAN_X + LOAN_X_FOUR : x));
}

uint32_t rt_groups_loan_right(uint32_t x) { return (uint32_t)profile_pitch_loan_right((int)x); }

/* From the area create wrap (display.c): the attribute area of the profile gets 13 rows, in classic mode too. */
void groups_area_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_profile_area) return;
    /* position_fit: the table gives its right side to the pitch (profile_pitch.c). */
    wr32(g_mem, cpu.esp + 4 + 4 * 2,
         (uint32_t)profile_pitch_area((int)rt_arg(1), (int)rt_arg(2), (int)rt_arg(3)));
    uint32_t narrow = profile_pitch_weights();
    if (narrow) wr32(g_mem, cpu.esp + 4 + 4 * 5, narrow);
    groups.widened = own_table();
    if (groups.widened && (int)(rt_arg(6) & 0xff) < GROUP_ROWS) wr32(g_mem, cpu.esp + 4 + 4 * 6, (uint32_t)GROUP_ROWS);
    /* hidden_attributes = column: 8 columns, names five parts wide and values two (the original: 3 and 2), so the
     * longest names (Injury Proneness, Professionalism) fit. */
    groups.columns = groups.widened && hidden_mode() == HIDDEN_COLUMN ? GROUP_COLUMNS_MAX : GROUP_COLUMNS;
    if (groups.columns > GROUP_COLUMNS) {
        static const uint8_t weights[2 * GROUP_COLUMNS_MAX] = {5, 2, 5, 2, 5, 2, 5, 2};
        if (!groups.weights) {
            groups.weights = win_static_alloc(sizeof weights);
            memcpy(g_mem + groups.weights, weights, sizeof weights);
        }
        wr32(g_mem, cpu.esp + 4 + 4 * 4, 2u * GROUP_COLUMNS_MAX);
        wr32(g_mem, cpu.esp + 4 + 4 * 5, groups.weights);
    }
}

/* The button of the hidden attributes in place of a label of the table, with its area, column, row, style, flags and
 * font. */
static void page_button(uint32_t text)
{
    uint32_t a[11] = {rt_arg(0), rt_arg(1), rt_arg(2), 0x30, rd16(g_mem, BUTTON_COLOUR), 0xc, 1,
                      rd16(g_mem, BUTTON_TEXT), text, PAGE_ID, 0};
    Cpu saved = cpu;
    cpu.ecx = SCREENS;
    uint32_t r = rt_callback(CELL_BUTTON, 11, a);
    cpu = saved;
    if (!rt_unwinding) rt_ret_stdcall(r, 9);
}

/* From the label create wrap (columns.c), before the colours: the name and value labels of a heading or blank cell. 1
 * when the label is made already (the button cell). */
int groups_label_before(void)
{
    uint32_t ret = rd32(g_mem, cpu.esp), text = rt_arg(8);
    if (ret == rt_site_profile_name) {
        uint32_t m = text;   /* the build prints the name as "  %s" (format 0x987ff0) */
        while (m && rd8(g_mem, m) == ' ') m++;
        groups.blank_value = m && rd8(g_mem, m) == MARK;
        if (groups.blank_value) {
            if (rd8(g_mem, m + 1) == NO_LABEL_MARK) {
                groups.no_value = 1;
                rt_ret_stdcall(0, 9);
                return 1;
            }
            int button = rd8(g_mem, m + 1) == BUTTON_MARK;
            memmove(g_mem + m, g_mem + m + 1 + button, strlen(win_str(m + 1 + button)) + 1);
            if (button) {
                page_button(text);
                return 1;
            }
            if (rd8(g_mem, m)) wr32(g_mem, cpu.esp + 4 + 4 * 7, rd16(g_mem, YELLOW));
        }
    } else if (ret == rt_site_profile_value && groups.no_value) {
        groups.no_value = 0;
        groups.blank_value = 0;
        rt_ret_stdcall(0, 9);
        return 1;
    } else if (ret == rt_site_profile_value && groups.blank_value) {
        if (text) wr8(g_mem, text, 0);
        groups.blank_value = 0;
    }
    return 0;
}

void o_0088b2f0(void);

/* The input of the Profile tab, cdecl (s16 widget), called by the profile's input 0x888260 (0x889a30) and the
 * comparison's 0x889c30: the button changes the page and the screen builds again. */
RT_WRAP(0088b2f0, profile_tab_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && hidden_mode() != HIDDEN_OFF) {
        uint32_t display = rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
        if (rd16(g_mem, display + WIDGET_ID + (uint32_t)w * 0x18cu) == PAGE_ID) {
            int *page = page_of_slot();
            *page = !*page;
            rt_ret_cdecl(REBUILD);
            return;
        }
    }
    o_0088b2f0();
}
