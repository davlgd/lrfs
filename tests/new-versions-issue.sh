#!/bin/bash
# For .github/workflows/versions.yml: keeps one issue about the list of new-versions.py, in a FILE.
set -eu
title=$(head -n 1 "$1")
tail -n +3 "$1" > "$1.body"

# The last issue that this workflow opened: its number, its state and its title.
last=$(gh issue list --state all --author 'github-actions[bot]' --limit 100 \
  --json number,state,title \
  --jq 'map(select(.title | startswith("New versions: "))) | max_by(.number) // empty |
    "\(.number) \(.state) \(.title)"')
read -r number state old <<< "$last" || true

if [ "${state:-}" = OPEN ]; then
  if [ -z "$title" ]; then
    gh issue edit "$number" --title "All the versions are the newest ones"   # not found again
    gh issue close "$number"
  elif [ "$title" != "$old" ]; then
    gh issue edit "$number" --title "$title" --body-file "$1.body"
  fi
elif [ -n "$title" ] && [ "$title" != "${old:-}" ]; then
  gh issue create --title "$title" --body-file "$1.body"
fi
