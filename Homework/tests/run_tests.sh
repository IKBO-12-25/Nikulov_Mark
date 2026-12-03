#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CXX=${CXX:-c++}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -O2 \
  "$ROOT/src/main.cpp" -o "$TMP/variant17"

cat > "$TMP/all.conf" <<'EOF'
BASE <- 0o12
SUM <- $+ BASE 0o3$
DIFF <- $- 0o31 0o4$
PRODUCT <- $* 0o6 0o7$
QUOTIENT <- $/ 0o50 0o4$
BIG <- $max(0o7, 0o12)$
BIG_PREFIX <- $max 0o7 0o12$
NESTED <- $+ 0o2 $* 0o3 0o4$$
LIST <- (0o1, BASE, (0o3, 0o4))
_lowerName9 <- (0o10)
EOF

"$TMP/variant17" -o "$TMP/result.xml" < "$TMP/all.conf"
grep -Fq '<constant name="SUM">' "$TMP/result.xml"
grep -Fq '<value>13</value>' "$TMP/result.xml"
grep -Fq '<value>21</value>' "$TMP/result.xml"
grep -Fq '<value>42</value>' "$TMP/result.xml"
grep -Fq '<value>10</value>' "$TMP/result.xml"
grep -Fq '<value>8</value>' "$TMP/result.xml"
grep -Fq '<array>' "$TMP/result.xml"
grep -Fq '<constant name="_lowerName9">' "$TMP/result.xml"

expect_failure() {
  input=$1
  expected=$2
  printf '%s\n' "$input" > "$TMP/invalid.conf"
  if "$TMP/variant17" -o "$TMP/invalid.xml" < "$TMP/invalid.conf" 2> "$TMP/error.log"; then
    echo "Ожидалась ошибка для: $input" >&2
    exit 1
  fi
  grep -Fq "$expected" "$TMP/error.log"
}

expect_failure 'A <- 0o9' 'в восьмеричном числе'
expect_failure 'A <- UNKNOWN' 'неизвестная константа'
expect_failure 'A <- 0o1
A <- 0o2' 'уже объявлена'
expect_failure 'A <- $/ 0o4 0o0$' 'деление на ноль'
expect_failure 'A <- (0o1 0o2)' 'ожидается запятая'

echo 'Все проверки пройдены.'
