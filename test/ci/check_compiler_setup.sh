#!/usr/bin/env bash
set -euo pipefail

bin=$(mktemp -d)
trap 'rm -rf -- "$bin"' EXIT
export PATH="$bin:$PATH" APT_CALLS="$bin/calls"
cat > "$bin/sudo" <<'SH'
#!/bin/sh
printf ' %s \n' "$*" >> "$APT_CALLS"
exit "${APT_STATUS:-0}"
SH
chmod +x "$bin/sudo"

# A working compiler must tolerate an unavailable archive and never call apt.
APT_STATUS=100 bash -eo pipefail -c "$SETUP_COMPILER"
[[ ! -e "$APT_CALLS" ]]

# Both a broken driver and a missing driver must select their compiler package.
printf '#!/bin/sh\nexit 1\n' > "$bin/$COMPILER"
chmod +x "$bin/$COMPILER"
for COMPILER in "$COMPILER" fiction-missing-compiler; do
    : > "$APT_CALLS"
    bash -eo pipefail -c "$SETUP_COMPILER"
    grep -F ' apt-get install ' "$APT_CALLS" | grep -Fq -- " ${COMPILER/clang++-/clang-} "
done
