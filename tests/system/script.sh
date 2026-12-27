# The shell: tables, patterns, traps, arithmetic, functions, jobs.
set -eu -o pipefail
declare -A size=([a]=1 [b]=22)
total=0
for key in "${!size[@]}"; do ((total += ${size[$key]})); done
trap 'echo "trap, total $total"' EXIT
text=lib/x86_64/file.tar.gz
echo "${text##*/} ${text%.tar.*} ${text^^} ${#text} $((2**40 / 3))"
[[ $text =~ ^(.*)/([^/]+)$ ]] && echo "${BASH_REMATCH[2]}"
printf '%s\n' three one two | { mapfile -t lines; printf '%s,' "${lines[@]}"; echo; }
for i in 1 2 3; do (exit $i) & done
wait
fact() { (($1 < 2)) && echo 1 || echo $(($1 * $(fact $(($1 - 1))))); }
fact 15
while read -r line; do echo "$line"; done <<END
here $(printf %05.2f 3.14159)
END
printf "%a %s\n" 0.5 "$(kill -l RTMIN+3)"
# The locale C.UTF-8: characters, not bytes.
LC_ALL=C.UTF-8
word=$'\303\251t\303\251'
printf '%s %s ' "${#word}" "${word^^}"
LC_ALL=C
echo "${#word}"
