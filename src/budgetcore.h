/* ZeroEnvelope core — envelope / zero-based budgeting model.
   Pure C11, no platform dependencies, integer cents throughout.
   Detroit Automation Academy. Local-first model: no bank
   connections, no credentials, no money movement. */
#ifndef BUDGETCORE_H
#define BUDGETCORE_H

#define BUDGET_MAX_ACCOUNTS 16
#define BUDGET_MAX_CATEGORIES 64
#define BUDGET_MAX_TXNS 4096
#define BUDGET_NAME_LEN 48

typedef struct {
    char name[BUDGET_NAME_LEN];
    long long balance_cents;
    int on_budget;
} BudgetAccount;

typedef struct {
    char name[BUDGET_NAME_LEN];
    char group[BUDGET_NAME_LEN];
    long long assigned_cents; /* assigned this month */
    long long spent_cents;    /* outflows this month, positive */
} BudgetCategory;

typedef struct {
    int account;              /* index */
    int category;             /* index, or -1 for income to the pool */
    long long amount_cents;   /* signed: + inflow, - outflow */
    int day;                  /* days since 2026-01-01 */
    char payee[BUDGET_NAME_LEN];
} BudgetTxn;

typedef struct {
    BudgetAccount accounts[BUDGET_MAX_ACCOUNTS];
    int account_count;
    BudgetCategory categories[BUDGET_MAX_CATEGORIES];
    int category_count;
    BudgetTxn txns[BUDGET_MAX_TXNS];
    int txn_count;
    long long ready_to_assign_cents; /* unassigned income pool */
} Budget;

void budget_init(Budget *b);
int budget_add_account(Budget *b, const char *name, int on_budget);
int budget_add_category(Budget *b, const char *group, const char *name);
/* category -1 = income: inflow lands in Ready to Assign.
   Returns 0 ok, -1 bad index, -2 full. */
int budget_add_txn(Budget *b, int account, int category,
                   long long amount_cents, int day, const char *payee);
/* Move cents from Ready to Assign into a category (negative unassigns).
   Returns 0 ok, -1 bad index, -3 exceeds pool. */
int budget_assign(Budget *b, int category, long long cents);
long long budget_category_available(const Budget *b, int category);
long long budget_total_assigned(const Budget *b);
long long budget_total_available(const Budget *b);
long long budget_net_worth(const Budget *b);
/* Age of money in days: FIFO-match outflows against oldest inflows,
   weighted average holding time. -1 when no outflow has consumed
   an inflow yet. */
int budget_age_of_money(const Budget *b);
/* "$1,234.56" / "-$12.00" formatting. Returns length. */
int budget_format_cents(long long cents, char *buf, int cap);

#endif
