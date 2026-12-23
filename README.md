# ZeroEnvelope 0.1.0

Envelope / zero-based budgeting model for macOS, by Detroit
Automation Academy. Native Objective-C (AppKit), x86_64,
macOS 10.15+, ad-hoc signed, not notarized — right-click Open on
first launch.

The model, in the envelope-budgeting style: income lands in
**Ready to Assign**; every dollar is assigned to a category
envelope until Ready to Assign reads zero; spending draws its
envelope down and overspending shows negative; a FIFO
**Age of Money** metric reports how long money sat before it was
spent. Accounts, category groups, and a transaction register are
included. The window is interactive: sample payday, assign and
spend against the selected envelope, advance the day.

Local-first model only: **no bank connections, no credentials, no
money movement, nothing leaves the machine.** All seeded data is
sample data and labelled as such in the window. This is a model
for learning the method, not a banking product.

YNAB is a trademark of its owner. ZeroEnvelope is not affiliated
with or endorsed by YNAB; the reference is nominative only and no
YNAB assets are included.

Build: `sh build.sh` (harness + package/identity gate). The shipped
Mach-O is built by estate CI on macOS; source is included in the
download under `source/`.

License: Academy License (revocable), see LICENSE-ACADEMY.txt.
Status: testing.
