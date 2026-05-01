#!/usr/bin/env bash
# Generate CompileFlags section from clang include paths and project dirs

OUTPUT_FILE=".clangd"
EXTRA_DIRS="include libs/googletest/googletest/include"

{
  echo "CompileFlags:"
  echo "  Add:"
  clang -v -E -x c++ - < /dev/null 2>&1 | \
    awk '/#include <...> search starts here:/,/End of search list./' | \
    sed -e '1d' -e '$d' -e 's/^[[:space:]]*/    - "-I/' -e 's/$/"/'

  for dir in $EXTRA_DIRS; do
    echo "    - \"-I$(pwd)/$dir\""
  done
} > "$OUTPUT_FILE"

echo "Dude!! Generated $OUTPUT_FILE"


