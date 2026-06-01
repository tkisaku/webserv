#!/usr/bin/env bash
# Print .clangd CompileFlags content to stdout

EXTRA_DIRS="include libs/googletest/googletest/include"

content=$(
  set -eo pipefail
  echo "CompileFlags:"
  echo "  Add:"
  clang -v -E -x c++ - < /dev/null 2>&1 | \
    awk '/#include <...> search starts here:/,/End of search list./' | \
    sed -e '1d' -e '$d' -e 's/^[[:space:]]*/    - "-I/' -e 's/$/"/'

  for dir in $EXTRA_DIRS; do
    echo "    - \"-I$(pwd)/$dir\""
  done
)
status=$?

[ $status -eq 0 ] && echo "$content" || exit $status
