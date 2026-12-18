#!/bin/bash
set -e
cd "$(git rev-parse --show-toplevel)"
git add -A
if ! git diff --cached --quiet; then
    git commit -m "GAMBIT autosave $(date '+%Y-%m-%d %H:%M:%S')"
else
    echo "Everything is already saved."
fi
git push origin main
echo "GAMBIT successfully saved to GitHub."
