#!/bin/sh
# Usage: oriscape-update-check.sh <path-to-version.txt>
# Prompts if a newer OriScape release exists on GitHub. Silent on any failure.
REPO="Omri-Shavit/OriScape"
SITE="https://omri-shavit.github.io/OriScape/"
VERSION_FILE="$1"
[ -r "$VERSION_FILE" ] || exit 0
CURRENT=$(head -n1 "$VERSION_FILE" | tr -d 'v \r')

case "$(uname -s)" in
  Darwin) STATE_DIR="$HOME/Library/Application Support/OriScape" ;;
  *)      STATE_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/OriScape" ;;
esac
mkdir -p "$STATE_DIR"

JSON=$(curl -fsSL --max-time 10 -H "User-Agent: OriScape-Updater" \
  "https://api.github.com/repos/$REPO/releases/latest" 2>/dev/null) || exit 0
TAG=$(printf '%s' "$JSON" | sed -n 's/.*"tag_name"[[:space:]]*:[[:space:]]*"\([^"]*\)".*/\1/p' | head -n1)
[ -n "$TAG" ] || exit 0
LATEST=${TAG#v}

[ "$LATEST" != "$CURRENT" ] || exit 0
NEWEST=$(printf '%s\n%s\n' "$CURRENT" "$LATEST" | sort -V | tail -n1)
[ "$NEWEST" = "$LATEST" ] || exit 0
[ "$(cat "$STATE_DIR/update-skip.txt" 2>/dev/null)" = "$TAG" ] && exit 0

MSG="OriScape $TAG is available (you have v$CURRENT)."
# Returns: download | later | skip
if [ "$(uname -s)" = "Darwin" ]; then
  BTN=$(osascript -e "button returned of (display dialog \"$MSG\" with title \"OriScape update available\" buttons {\"Skip this version\", \"Later\", \"Download\"} default button \"Download\")" 2>/dev/null)
  case "$BTN" in Download) A=download;; "Skip this version") A=skip;; *) A=later;; esac
elif command -v zenity >/dev/null 2>&1; then
  OUT=$(zenity --question --title="OriScape update available" --text="$MSG" \
        --ok-label="Download" --cancel-label="Later" --extra-button="Skip this version" 2>/dev/null)
  RC=$?
  # zenity exits 0 for OK; for the extra button it exits 1 and prints the label.
  if [ $RC -eq 0 ]; then A=download
  else case "$OUT" in *Skip*) A=skip;; *) A=later;; esac; fi
elif command -v kdialog >/dev/null 2>&1; then
  kdialog --title "OriScape update available" --yesno "$MSG\n\nOpen the download page?" 2>/dev/null && A=download || A=later
else
  command -v notify-send >/dev/null 2>&1 && notify-send "OriScape update available" "$MSG Get it at $SITE"
  A=later
fi

case "$A" in
  download) if command -v open >/dev/null 2>&1; then open "$SITE"; else xdg-open "$SITE" >/dev/null 2>&1; fi ;;
  skip) printf '%s' "$TAG" > "$STATE_DIR/update-skip.txt" ;;
esac
exit 0