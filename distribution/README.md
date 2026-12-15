# OriScape distribution

- `windows/oriscape.iss`: Inno Setup script. `windows/oriscape-launcher.ps1` is what the Start menu shortcut runs.
- `unix/oriscape-update-check.sh`: update prompt shared by the Linux AppImage and the macOS app.
- `linux/`, `macos/`: packaging scripts used by `.github/workflows/release.yml`.

## How updating works

Each launcher starts OriScape first, then asks the GitHub API for the latest release of
`Omri-Shavit/OriScape`. If its tag is newer than the `version.txt` shipped in the install, the user
sees an "update available" prompt. On Windows, Yes downloads and runs the new installer, which
upgrades in place. On macOS and Linux, Yes opens the download page. A "skip this version" choice is
remembered. No network means no prompt and no delay.

To publish an update: push a tag like `v0.2.0`. The workflow builds all three platforms and attaches
the installers to a GitHub release. Running copies see it on their next launch.

Installers are unsigned. Windows SmartScreen and macOS Gatekeeper will warn on first run.
