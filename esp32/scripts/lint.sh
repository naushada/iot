#!/bin/sh
# Runs inside the lint stage of Dockerfile.linux, from the repo root.
# Every tool runs even if an earlier one fails.
cd esp32 || exit 1
status=0
run() { echo "== $1"; shift; "$@" || status=1; }
sources=$(find core hal ports web test -name '*.h' -o -name '*.cc')

# shellcheck disable=SC2086  # one argument per file
run clang-format clang-format --dry-run --Werror $sources
# shellcheck disable=SC2086
run cpplint cpplint --quiet --repository=.. $sources
# shellcheck disable=SC2046
run clang-tidy clang-tidy -p /lint --quiet $(find core ports web test -name '*.cc')
run doxygen doxygen Doxyfile
exit $status
