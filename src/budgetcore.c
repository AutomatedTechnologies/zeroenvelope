#include "budgetcore.h"
#include <stdio.h>
#include <string.h>

static void copy_name(char *dst, const char *src) {
    if (!src) src = "";
    strncpy(dst, src, BUDGET_NAME_LEN - 1);
    dst[BUDGET_NAME_LEN - 1] = '\0';
}

void budget_init(Budget *b) { memset(b, 0, sizeof *b); }

int budget_add_account(Budget *b, const char *name, int on_budget) {
    if (b->account_count >= BUDGET_MAX_ACCOUNTS) return -2;
    int i = b->account_count++;
    copy_name(b->accounts[i].name, name);
    b->accounts[i].balance_cents = 0;
    b->accounts[i].on_budget = on_budget ? 1 : 0;
    return i;
}

int budget_add_category(Budget *b, const char *group, const char *name) {
    if (b->category_count >= BUDGET_MAX_CATEGORIES) return -2;
    int i = b->category_count++;
    copy_name(b->categories[i].name, name);
    copy_name(b->categories[i].group, group);
    b->categories[i].assigned_cents = 0;
    b->categories[i].spent_cents = 0;
    return i;
}

int budget_add_txn(Budget *b, int account, int category,
                   long long amount_cents, int day, const char *payee) {
    if (account < 0 || account >= b->account_count) return -1;
    if (category < -1 || category >= b->category_count) return -1;
    if (b->txn_count >= BUDGET_MAX_TXNS) return -2;
    BudgetTxn *t = &b->txns[b->txn_count++];
    t->account = account; t->category = category;
    t->amount_cents = amount_cents; t->day = day;
    copy_name(t->payee, payee);
    b->accounts[account].balance_cents += amount_cents;
    if (category == -1) {
        if (b->accounts[account].on_budget && amount_cents > 0)
            b->ready_to_assign_cents += amount_cents;
    } else if (amount_cents < 0) {
        b->categories[category].spent_cents += -amount_cents;
    } else {
        /* refund into a category restores availability */
        b->categories[category].spent_cents -= amount_cents;
    }
    return 0;
}

int budget_assign(Budget *b, int category, long long cents) {
    if (category < 0 || category >= b->category_count) return -1;
    if (cents > 0 && cents > b->ready_to_assign_cents) return -3;
    if (cents < 0 && -cents > b->categories[category].assigned_cents)
        return -3;
    b->categories[category].assigned_cents += cents;
    b->ready_to_assign_cents -= cents;
    return 0;
}

long long budget_category_available(const Budget *b, int category) {
    if (category < 0 || category >= b->category_count) return 0;
    return b->categories[category].assigned_cents -
           b->categories[category].spent_cents;
}

long long budget_total_assigned(const Budget *b) {
    long long t = 0;
    for (int i = 0; i < b->category_count; i++)
        t += b->categories[i].assigned_cents;
    return t;
}

long long budget_total_available(const Budget *b) {
    long long t = 0;
    for (int i = 0; i < b->category_count; i++)
        t += budget_category_available(b, i);
    return t;
}

long long budget_net_worth(const Budget *b) {
    long long t = 0;
    for (int i = 0; i < b->account_count; i++)
        t += b->accounts[i].balance_cents;
    return t;
}

int budget_age_of_money(const Budget *b) {
    /* FIFO lots of inflows (on-budget accounts only). */
    long long lot_amt[BUDGET_MAX_TXNS];
    int lot_day[BUDGET_MAX_TXNS];
    int lots = 0, head = 0;
    long double weighted = 0.0L;
    long long consumed = 0;
    for (int i = 0; i < b->txn_count; i++) {
        const BudgetTxn *t = &b->txns[i];
        if (!b->accounts[t->account].on_budget) continue;
        if (t->amount_cents > 0) {
            lot_amt[lots] = t->amount_cents;
            lot_day[lots] = t->day;
            lots++;
        } else if (t->amount_cents < 0) {
            long long need = -t->amount_cents;
            while (need > 0 && head < lots) {
                long long take = lot_amt[head] < need ? lot_amt[head] : need;
                int age = t->day - lot_day[head];
                if (age < 0) age = 0;
                weighted += (long double)take * (long double)age;
                consumed += take;
                lot_amt[head] -= take;
                need -= take;
                if (lot_amt[head] == 0) head++;
            }
        }
    }
    if (consumed == 0) return -1;
    return (int)(weighted / (long double)consumed + 0.5L);
}

int budget_format_cents(long long cents, char *buf, int cap) {
    if (!buf || cap < 8) return -1;
    int neg = cents < 0;
    unsigned long long v = neg ? (unsigned long long)-cents
                               : (unsigned long long)cents;
    unsigned long long dollars = v / 100;
    unsigned rem = (unsigned)(v % 100);
    char digits[32];
    int nd = 0;
    if (dollars == 0) digits[nd++] = '0';
    while (dollars > 0) {
        digits[nd++] = (char)('0' + dollars % 10);
        dollars /= 10;
    }
    char grouped[48];
    int g = 0;
    for (int i = nd - 1; i >= 0; i--) {
        grouped[g++] = digits[i];
        if (i > 0 && i % 3 == 0) grouped[g++] = ',';
    }
    grouped[g] = '\0';
    return snprintf(buf, (size_t)cap, "%s$%s.%02u",
                    neg ? "-" : "", grouped, rem);
}
