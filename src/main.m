/* ZeroEnvelope — envelope / zero-based budgeting model for macOS.
   Detroit Automation Academy. Native Objective-C, AppKit,
   macOS 10.15+. Local-first model: no bank connections, no
   credentials, no money movement. Sample data is labelled.
   YNAB is a trademark of its owner; this app is not affiliated
   with or endorsed by YNAB. Reference is nominative only. */
#import <Cocoa/Cocoa.h>
#include "budgetcore.h"
#include <string.h>

static NSString *const kVersion = @"0.1.0";

static NSString *money(long long cents) {
    char buf[64];
    budget_format_cents(cents, buf, sizeof buf);
    return [NSString stringWithUTF8String:buf];
}

@interface AppDelegate : NSObject <NSApplicationDelegate,
                                   NSTableViewDataSource,
                                   NSTableViewDelegate>
@property (nonatomic, strong) NSWindow *window;
@property (nonatomic, strong) NSTableView *table;
@property (nonatomic, strong) NSTextField *header;
@property (nonatomic, strong) NSTextView *registerView;
@end

@implementation AppDelegate {
    Budget _budget;
    int _day;
}
- (void)seedSample {
    budget_init(&_budget);
    int checking = budget_add_account(&_budget, "Checking (sample)", 1);
    int savings = budget_add_account(&_budget, "Savings (sample)", 1);
    int rent = budget_add_category(&_budget, "Bills", "Rent");
    int utilities = budget_add_category(&_budget, "Bills", "Utilities");
    int groceries = budget_add_category(&_budget, "Living", "Groceries");
    int transit = budget_add_category(&_budget, "Living", "Transit");
    int fun = budget_add_category(&_budget, "Living", "Fun Money");
    int emergency = budget_add_category(&_budget, "Goals", "Emergency Fund");
    _day = 20;
    budget_add_txn(&_budget, checking, -1, 320000, 0, "Payroll (sample)");
    budget_add_txn(&_budget, savings, -1, 50000, 0, "Opening (sample)");
    budget_assign(&_budget, rent, 150000);
    budget_assign(&_budget, utilities, 22000);
    budget_assign(&_budget, groceries, 60000);
    budget_assign(&_budget, transit, 12000);
    budget_assign(&_budget, fun, 26000);
    budget_assign(&_budget, emergency, 100000);
    budget_add_txn(&_budget, checking, rent, -150000, 2, "Landlord");
    budget_add_txn(&_budget, checking, utilities, -18420, 6, "Utility Co");
    budget_add_txn(&_budget, checking, groceries, -13255, 8, "Market");
    budget_add_txn(&_budget, checking, groceries, -9840, 15, "Market");
    budget_add_txn(&_budget, checking, transit, -5000, 12, "Transit pass");
    budget_add_txn(&_budget, checking, fun, -6400, 18, "Cinema");
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    (void)note;
    [self seedSample];
    [self buildMenu];
    NSRect frame = NSMakeRect(0, 0, 760, 560);
    self.window = [[NSWindow alloc]
        initWithContentRect:frame
                  styleMask:(NSWindowStyleMaskTitled |
                             NSWindowStyleMaskClosable |
                             NSWindowStyleMaskMiniaturizable |
                             NSWindowStyleMaskResizable)
                    backing:NSBackingStoreBuffered defer:NO];
    self.window.title = @"ZeroEnvelope";
    NSView *root = [[NSView alloc] initWithFrame:frame];
    self.window.contentView = root;

    self.header = [NSTextField labelWithString:@""];
    self.header.frame = NSMakeRect(20, 500, 720, 44);
    self.header.font = [NSFont boldSystemFontOfSize:15];
    self.header.maximumNumberOfLines = 2;
    [root addSubview:self.header];

    NSScrollView *scroll = [[NSScrollView alloc]
        initWithFrame:NSMakeRect(20, 250, 720, 240)];
    scroll.hasVerticalScroller = YES;
    self.table = [[NSTableView alloc] initWithFrame:scroll.bounds];
    NSArray *cols = @[@[@"group", @"Group", @150], @[@"name", @"Envelope", @210],
                      @[@"assigned", @"Assigned", @110],
                      @[@"spent", @"Spent", @110],
                      @[@"available", @"Available", @120]];
    for (NSArray *c in cols) {
        NSTableColumn *col = [[NSTableColumn alloc] initWithIdentifier:c[0]];
        col.title = c[1];
        col.width = [c[2] doubleValue];
        [self.table addTableColumn:col];
    }
    self.table.dataSource = self;
    self.table.delegate = self;
    scroll.documentView = self.table;
    [root addSubview:scroll];

    NSArray *buttons = @[
        @[@"Payday +$3,200 (sample)", @"payday:"],
        @[@"Assign $10 to selected", @"assignTen:"],
        @[@"Spend $10 from selected", @"spendTen:"],
        @[@"Next day", @"nextDay:"],
    ];
    CGFloat x = 20;
    for (NSArray *b in buttons) {
        NSButton *btn = [NSButton buttonWithTitle:b[0] target:self
                                           action:NSSelectorFromString(b[1])];
        btn.frame = NSMakeRect(x, 208, 172, 30);
        [root addSubview:btn];
        x += 182;
    }

    NSScrollView *regScroll = [[NSScrollView alloc]
        initWithFrame:NSMakeRect(20, 20, 720, 176)];
    regScroll.hasVerticalScroller = YES;
    self.registerView = [[NSTextView alloc] initWithFrame:regScroll.bounds];
    self.registerView.editable = NO;
    self.registerView.font = [NSFont monospacedSystemFontOfSize:12
                                                         weight:NSFontWeightRegular];
    regScroll.documentView = self.registerView;
    [root addSubview:regScroll];

    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [self refresh];
}
- (void)buildMenu {
    NSMenu *main = [[NSMenu alloc] init];
    NSMenuItem *appItem = [[NSMenuItem alloc] init];
    NSMenu *appMenu = [[NSMenu alloc] initWithTitle:@"ZeroEnvelope"];
    [appMenu addItemWithTitle:@"About ZeroEnvelope"
                       action:@selector(orderFrontStandardAboutPanel:)
                keyEquivalent:@""];
    [appMenu addItem:[NSMenuItem separatorItem]];
    [appMenu addItemWithTitle:@"Quit ZeroEnvelope"
                       action:@selector(terminate:) keyEquivalent:@"q"];
    appItem.submenu = appMenu;
    [main addItem:appItem];
    NSApp.mainMenu = main;
}
- (void)refresh {
    int age = budget_age_of_money(&_budget);
    self.header.stringValue = [NSString stringWithFormat:
        @"Ready to Assign %@  ·  Age of Money %@  ·  Net Worth %@\n"
        @"Sample data — local model only, no bank connection.",
        money(_budget.ready_to_assign_cents),
        age < 0 ? @"—" : [NSString stringWithFormat:@"%d days", age],
        money(budget_net_worth(&_budget))];
    NSMutableString *reg = [NSMutableString stringWithString:
        @"Register (sample)\n"];
    for (int i = _budget.txn_count - 1; i >= 0; i--) {
        BudgetTxn *t = &_budget.txns[i];
        [reg appendFormat:@"day %-3d %-22s %-18s %12s\n", t->day,
            _budget.accounts[t->account].name, t->payee,
            money(t->amount_cents).UTF8String];
    }
    self.registerView.string = reg;
    [self.table reloadData];
}
- (int)selectedCategory {
    NSInteger row = self.table.selectedRow;
    return (row >= 0 && row < _budget.category_count) ? (int)row : -1;
}
- (void)payday:(id)sender {
    (void)sender;
    budget_add_txn(&_budget, 0, -1, 320000, _day, "Payroll (sample)");
    [self refresh];
}
- (void)assignTen:(id)sender {
    (void)sender;
    int c = [self selectedCategory];
    if (c >= 0) budget_assign(&_budget, c, 1000);
    [self refresh];
}
- (void)spendTen:(id)sender {
    (void)sender;
    int c = [self selectedCategory];
    if (c >= 0)
        budget_add_txn(&_budget, 0, c, -1000, _day, "Spend (sample)");
    [self refresh];
}
- (void)nextDay:(id)sender { (void)sender; _day++; [self refresh]; }

- (NSInteger)numberOfRowsInTableView:(NSTableView *)table {
    (void)table; return _budget.category_count;
}
- (id)tableView:(NSTableView *)table
    objectValueForTableColumn:(NSTableColumn *)col row:(NSInteger)row {
    (void)table;
    BudgetCategory *c = &_budget.categories[row];
    NSString *ident = col.identifier;
    if ([ident isEqualToString:@"group"])
        return [NSString stringWithUTF8String:c->group];
    if ([ident isEqualToString:@"name"])
        return [NSString stringWithUTF8String:c->name];
    if ([ident isEqualToString:@"assigned"]) return money(c->assigned_cents);
    if ([ident isEqualToString:@"spent"]) return money(c->spent_cents);
    return money(budget_category_available(&_budget, (int)row));
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
    (void)app; return YES;
}
@end

int main(int argc, const char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "--version") == 0) {
        printf("ZeroEnvelope %s\n", kVersion.UTF8String);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) {
        Budget b; budget_init(&b);
        int acct = budget_add_account(&b, "Checking (sample)", 1);
        int rent = budget_add_category(&b, "Bills", "Rent");
        budget_add_txn(&b, acct, -1, 300000, 0, "Payroll (sample)");
        budget_assign(&b, rent, 150000);
        printf("ZeroEnvelope %s selftest: ready=%lld available=%lld\n",
               kVersion.UTF8String, b.ready_to_assign_cents,
               budget_category_available(&b, rent));
        return (b.ready_to_assign_cents == 150000) ? 0 : 1;
    }
    @autoreleasepool {
        NSApplication *app = NSApplication.sharedApplication;
        AppDelegate *delegate = [[AppDelegate alloc] init];
        app.delegate = delegate;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        [app run];
    }
    return 0;
}
