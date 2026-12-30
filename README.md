# StartPos Switcher (Geode v6.1.0 / GD 2.2091)

A standalone StartPos Switcher Geode mod for **Geometry Dash 2.2091 (Windows)** using **Geode SDK v6.1.0**'s native keybind settings system.

## Features

- **Switch Start Positions In-Game:** Cycle through all Start Positions sorted left-to-right, plus optional `0%` start (`index 0`)
- **Customizable Keybinds:** Defaults to `Q` (Previous StartPos) and `E` (Next StartPos) — change them anytime in **Geode -> Installed -> StartPos Switcher -> Settings** or Geode's Keybinds menu
- **On-Screen HUD:** Shows `current / total` at the bottom of the screen with optional clickable `<` / `>` arrows, adjustable opacity, scale, vertical offset, and auto-fade (automatically hidden in levels with no Start Positions)
- **Clean Resets:** Clears `m_startPosCheckpoint`, optionally clears practice mode checkpoints, resets the level, and resyncs music cleanly

## Building the `.geode` File with GitHub Actions

1. Create a new empty repository on GitHub (e.g. `startpos-switcher`).
2. Push this folder to GitHub:
   ```powershell
   cd C:\Users\meram\.gemini\antigravity\scratch\startpos-switcher
   git init
   git add .
   git commit -m "Initial commit"
   git branch -M main
   git remote add origin https://github.com/Coolpepper100/startpos-switcher.git
   git push -u origin main
   ```
3. Open the **Actions** tab on GitHub, wait for the green checkmark, and download the **`startpos-switcher-win64`** artifact.
4. Unzip it and drop `custom.startpos-switcher.geode` into your `<Geometry Dash>\geode\mods\` folder.
