#!/usr/bin/env bash
# Create or update the KWin window rule for LINE's shadow windows (class
# line.exe, empty title): skip switcher / taskbar / pager, never keep above,
# then reload KWin. Safe to run again: an existing rule is updated in place.
set -euo pipefail

DESCRIPTION="LINE shadow windows (line_strip_fixer)"
W="kwriteconfig6 --file kwinrulesrc"
R="kreadconfig6 --file kwinrulesrc"

rules=$($R --group General --key rules)
IFS=',' read -r -a rule_ids <<< "$rules"
U=""
for id in "${rule_ids[@]}"; do
    if [ "$($R --group "$id" --key Description)" = "$DESCRIPTION" ]; then
        U="$id"
        break
    fi
done

action="Updated"
if [ -z "$U" ]; then
    action="Added"
    U=$(cat /proc/sys/kernel/random/uuid)
    $W --group General --key rules "${rules:+$rules,}$U"
    $W --group General --key count $(( ${#rule_ids[@]} + 1 ))
fi

$W --group "$U" --key Description "$DESCRIPTION"
$W --group "$U" --key wmclass "line.exe"
$W --group "$U" --key wmclassmatch 1
$W --group "$U" --key wmclasscomplete --type bool false
$W --group "$U" --key title '^\s*$'
$W --group "$U" --key titlematch 3
for k in skipswitcher skiptaskbar skippager; do
    $W --group "$U" --key "$k" --type bool true
    $W --group "$U" --key "${k}rule" 2
done
# The forced skip states stop Wine from ever removing "keep above" itself
# (see README.md), so force it off here.
$W --group "$U" --key above --type bool false
$W --group "$U" --key aboverule 2
qdbus6 org.kde.KWin /KWin reconfigure >/dev/null
echo "$action KWin rule $U."
