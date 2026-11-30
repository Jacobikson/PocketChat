#!/usr/bin/env bash
# Commits a rebuilt image from release/ to the release/refresh branch and opens
# (or updates) the pull request that carries it into main.
#
# This exists because main is protected by a ruleset with no bypass actors: a bot
# cannot push to main, since the required status check only appears after a push.
# Pushing a branch instead triggers build.yml, which publishes that check.
set -euo pipefail

# A run started from a branch validates the build but must not publish it: the
# image would be built from sources that are not on main, and the pull request
# would then carry an image main cannot reproduce.
HEAD_SHA=$(git rev-parse HEAD)
MAIN_SHA=$(git rev-parse origin/main 2>/dev/null || echo "")
if [ -n "$MAIN_SHA" ] && [ "$HEAD_SHA" != "$MAIN_SHA" ] && [ "${ALLOW_NON_MAIN:-0}" != "1" ]; then
  echo "::notice title=Validation only::HEAD ($(git rev-parse --short HEAD)) is not origin/main; the image was built and verified but not published. Re-run this workflow from main to publish."
  exit 0
fi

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

# Look only at open pull requests. `gh pr view <branch>` also resolves merged and
# closed ones, so after the first refresh landed it kept rewriting merged PR #31:
# the run reported success, the image never reached main, and nothing failed.
# Ask for the number of an *open* pull request explicitly.
OPEN_PR=$(gh pr list --head release/refresh --state open --json number -q '.[0].number // empty')
if [ -n "$OPEN_PR" ]; then
  gh pr edit "$OPEN_PR" --title "Refresh release image" --body-file "$BODY"
  echo "updated open pull request #$OPEN_PR"
else
  gh pr create --base main --head release/refresh \
    --title "Refresh release image" --body-file "$BODY"
fi
rm -f "$BODY"

echo "::notice title=Release image refreshed::release/ now matches a build of ${OLD}; merge the release/refresh pull request."
