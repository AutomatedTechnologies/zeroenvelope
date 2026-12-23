#!/bin/sh
# ZeroEnvelope harness: pure-core tests, portable (Linux + macOS).
set -eu
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -O2 \
  src/budgetcore.c tests/test_budgetcore.c -o /tmp/zeroenvelope-test-$$
/tmp/zeroenvelope-test-$$
rm -f /tmp/zeroenvelope-test-$$
