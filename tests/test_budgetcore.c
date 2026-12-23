#include "../src/budgetcore.h"
#include <stdio.h>
#include <string.h>

static int pass, fail;
#define CHECK(name, cond) do { \
    if (cond) { pass++; printf("PASS %s\n", name); } \
    else { fail++; printf("FAIL %s\n", name); } } while (0)

int main(void) {
    Budget b; budget_init(&b);
    int checking = budget_add_account(&b, "Checking (sample)", 1);
    int savings = budget_add_account(&b, "Savings (sample)", 1);
    int rent = budget_add_category(&b, "Bills", "Rent");
    int groceries = budget_add_category(&b, "Living", "Groceries");
    int fun = budget_add_category(&b, "Living", "Fun Money");
    CHECK("accounts", checking == 0 && savings == 1);
    CHECK("categories", rent == 0 && groceries == 1 && fun == 2);

    /* Payday: income lands in Ready to Assign, nothing assigned yet. */
    CHECK("income", budget_add_txn(&b, checking, -1, 300000, 0, "Payroll") == 0);
    CHECK("ready-pool", b.ready_to_assign_cents == 300000);
    CHECK("age-none", budget_age_of_money(&b) == -1);

    /* Give every dollar a job. */
    CHECK("assign-rent", budget_assign(&b, rent, 150000) == 0);
    CHECK("assign-groceries", budget_assign(&b, groceries, 60000) == 0);
    CHECK("assign-over-pool", budget_assign(&b, fun, 90001) == -3);
    CHECK("assign-fun", budget_assign(&b, fun, 90000) == 0);
    CHECK("zero-based", b.ready_to_assign_cents == 0);
    CHECK("total-assigned", budget_total_assigned(&b) == 300000);

    /* Spending draws envelopes down; overspend goes negative. */
    budget_add_txn(&b, checking, rent, -150000, 2, "Landlord");
    budget_add_txn(&b, checking, groceries, -12550, 5, "Market");
    budget_add_txn(&b, checking, fun, -95000, 9, "Concert");
    CHECK("rent-available", budget_category_available(&b, rent) == 0);
    CHECK("groceries-available",
          budget_category_available(&b, groceries) == 47450);
    CHECK("fun-overspent", budget_category_available(&b, fun) == -5000);

    /* Refund restores availability. */
    budget_add_txn(&b, checking, fun, 5000, 10, "Refund");
    CHECK("refund-restores", budget_category_available(&b, fun) == 0);

    /* Unassign returns cents to the pool. */
    CHECK("unassign", budget_assign(&b, groceries, -10000) == 0);
    CHECK("pool-after-unassign", b.ready_to_assign_cents == 10000);
    CHECK("unassign-too-much", budget_assign(&b, groceries, -999999) == -3);

    /* Balances and net worth. */
    CHECK("checking-balance",
          b.accounts[checking].balance_cents ==
              300000 - 150000 - 12550 - 95000 + 5000);
    CHECK("net-worth", budget_net_worth(&b) == b.accounts[checking].balance_cents);

    /* Age of money: all outflows consumed day-0 income.
       (150000*2 + 12550*5 + 95000*9) / 257550 = 4.72 -> 5 */
    CHECK("age-of-money", budget_age_of_money(&b) == 5);

    /* Bad indexes rejected. */
    CHECK("bad-account", budget_add_txn(&b, 99, -1, 100, 0, "x") == -1);
    CHECK("bad-category", budget_add_txn(&b, checking, 99, 100, 0, "x") == -1);
    CHECK("bad-assign", budget_assign(&b, 99, 100) == -1);

    char buf[64];
    budget_format_cents(123456, buf, sizeof buf);
    CHECK("format", strcmp(buf, "$1,234.56") == 0);
    budget_format_cents(-1200, buf, sizeof buf);
    CHECK("format-neg", strcmp(buf, "-$12.00") == 0);
    budget_format_cents(5, buf, sizeof buf);
    CHECK("format-cents", strcmp(buf, "$0.05") == 0);
    budget_format_cents(100000000, buf, sizeof buf);
    CHECK("format-millions", strcmp(buf, "$1,000,000.00") == 0);

    printf("budgetcore: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
