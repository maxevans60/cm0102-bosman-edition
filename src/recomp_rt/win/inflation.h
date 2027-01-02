/* Inflation (0.8.0 slice 13, RULE_INFLATION, GitHub issue 65). See inflation_frame.c for how it works. */
#ifndef INFLATION_H
#define INFLATION_H

#include <stdint.h>

/* ---- The growth table (inflation_table.c), without game memory ---- */
enum { INFL_WAGE, INFL_FEE, INFL_INCOME, INFL_KINDS };

#define INFL_FIRST 2001
#define INFL_LAST 2026                  /* the last season of the table: a later season keeps its level */
#define INFL_WAGE_CAP 2000000           /* a wage a week: above the highest demand, 250,000 of 2001 */
#define INFL_DEMAND_CAP 600000          /* the highest wage a person asks for, a week, at today's level */
#define INFL_SUM_CAP 500000000          /* a fee, value or income sum: four of them stay below 2^31 */

double infl_factor(int kind, int season);                        /* 1.0 in 2001/02 and before */
int infl_season(int day, int year, int start_year);              /* the season whose level counts; day 0 = 1 January */
int64_t infl_mul(int64_t v, double f);                           /* rounded; f 1.0 gives v */
int64_t infl_div(int64_t v, double f);
int32_t infl_sum(int kind, int32_t v, double f);                 /* a sum of the code at today's level, capped */
int32_t infl_demand_over(int32_t wage, double f);                /* the part above the cap of an asked wage in 2001
                                                             * pounds;
                                                             * f
                                                             * is
                                                             * the
                                                             * wage
                                                             * factor
                                                             * of
                                                             * today.
                                                             * */

/* ---- Frames (inflation_frame.c) ---- */
int infl_on(void);                      /* the rule option is on and some factor is above 1 */
double infl_income_now(void);            /* the factor of club income today */
double infl_wage_now(void);              /* the factor of wages today; 1.0 with the option off */
void infl_data_forget(void);             /* the database tables are freed: the next ones hold their own wages */
int infl_depth(void);                   /* above 0: the game code that runs sees 2001 pounds */
void infl_reset(void);                  /* no frame is open (a worker of market_par.c, after a stop) */
uint32_t infl_list_amount(uint32_t v);  /* an amount of a list on the screen at today's level; v with the option off */
int infl_open(void);                    /* opens a frame and gives its mark */
void infl_close(int mark);              /* the money that the frame held goes back, at today's level */
void infl_hold32(uint32_t addr, int kind);          /* an int32 sum above 0 */
void infl_hold_balance(uint32_t fin, int kind);     /* the int64 balance of a finance record */
void infl_hold_limits(uint32_t fin, int kind);      /* with the wage bill, the top wage and the wage limit */
void infl_hold_budget(uint32_t fin, int kind);      /* what get_transfer_budget reads: the limits and the transfers of the year */
void infl_hold_finance(uint32_t fin, int kind);     /* the whole finance record */
void infl_hold_staff(uint32_t staff);               /* the contracts of a person: wages and release clauses */
void infl_hold_new_contract(uint32_t contract);     /* every sum of it is written */
void infl_hold_contract(uint32_t contract);         /* a contract that the code fills: wage, bonuses, clause */
int32_t infl_result(int mark, int kind, int32_t v); /* a result in 2001 pounds, as the caller of the frame sees it */
int64_t infl_result64(int mark, int kind, int64_t v);
double infl_result_d(int mark, int kind, double v);

#endif
