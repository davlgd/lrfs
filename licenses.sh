# The texts that must go with a program of the system: licenses.sh DIRECTORY [FILE...],
# from its sources. Copies these files, COPYING* by default, to DIRECTORY. Some source files also
# have their own notice, which must go with the binaries: DIRECTORY/notices has each of them once.
set -eu
export LC_ALL=C
out=$1
shift
[ $# -gt 0 ] || set -- COPYING*
mkdir -p "$out"
for file; do
  mkdir -p "$out/$(dirname "$file")"
  cp -r "$file" "$out/$(dirname "$file")/"
done

grep -rl . . | sort > "$out/files"
awk -v list="$out/files" '
  function finish() {
    words = tolower(text)
    gsub(/[^a-z0-9]+/, " ", words)
    if (words ~ /binary form(s| must)|permission notice|above copyright notice/ && !(words in seen)) {
      seen[words]
      print "From " file ":\n" text
    }
    text = ""
    inside = 0
  }
  BEGIN {
    while ((getline file < list) > 0) {
      if (file !~ /\.(c|cc|cpp|h|y|l|S|def|tcc)$/ || file ~ /\/(testsuite|gnulib-tests|tests)\//)
        continue
      while ((getline line < file) > 0) {
        if (!inside && text != "" && line !~ /^[ \t]*\/\//) finish()
        if (inside || line ~ /^[ \t]*\/[\/*]/) text = text line "\n"
        if (!inside && line ~ /^[ \t]*\/\*/) inside = 1
        if (inside && line ~ /\*\//) finish()
      }
      finish()
      close(file)
    }
  }' > "$out/notices"
rm "$out/files"
[ -s "$out/notices" ] || rm "$out/notices"
chmod -R u=rwX,go=rX "$out"
