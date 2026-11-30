#!/usr/bin/env bash
# Commits a rebuilt image from release/ to the release/refresh branch and opens
# (or updates) the pull request that carries it into main.
#
# This exists because main is protected by a ruleset with no bypass actors: a bot
# cannot push to main, since the required status check only appears after a push.
# Pushing a branch instead triggers build.yml, which publishes that check.
set -euo pipefail

if git diff --quiet -- release/; then
  echo "::notice title=Nothing to commit::release/ already matches a build of the current sources."
  exit 0
fi

OLD=$(git rev-parse --short HEAD)
SIZE=$(stat -c %s release/PocketChat-Cardputer-ADV.bin)
HASH=$(cut -d' ' -f1 release/SHA256SUMS.txt)

git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"

{
  printf 'Refresh app-only release image from %s\n\n' "$OLD"
  printf 'Built from %s by the refresh-release workflow.\n' "$OLD"
  printf 'Size: %s bytes\n' "$SIZE"
  printf 'SHA-256: %s\n' "$HASH"
} > commit-msg.txt

git add release/PocketChat-Cardputer-ADV.bin release/SHA256SUMS.txt
git commit -F commit-msg.txt
rm -f commit-msg.txt

git remote set-url origin "https://x-access-token:${GH_TOKEN}@github.com/${GITHUB_REPOSITORY}.git"
git push --force origin HEAD:release/refresh
echo "pushed release/refresh at ${OLD}"

BODY=$(mktemp)
{
  printf 'Automated refresh of `release/` from sources at `%s`.\n\n' "$OLD"
  printf '| Field | Value |\n| --- | --- |\n'
  printf '| Size | %s bytes |\n' "$SIZE"
  printf '| SHA-256 | `%s` |\n\n' "$HASH"
  printf 'The image was built and validated by the workflow before it was committed.\n'
  printf 'Merge once the build check on this branch is green.\n'
} > "$BODY"

if gh pr view release/refresh --json number >/dev/null 2>&1; then
  gh pr edit release/refresh --title "Refresh release image" --body-file "$BODY"
else
  gh pr create --base main --head release/refresh \
    --title "Refresh release image" --body-file "$BODY"
fi
rm -f "$BODY"

echo "::notice title=Release image refreshed::release/ now matches a build of ${OLD}; merge the release/refresh pull request."
