# Taskbar App Memory (Windows 10)

Windows 10 resets the order of unpinned taskbar buttons whenever `explorer.exe` restarts or when windows are closed and reopened—even if you carefully arranged multiple Explorer or app windows with *7+ Taskbar Tweaker*. I built this Windhawk mod so every app and individual window stays right where I put it, opening directly back between its previous neighbors instead of jumping to the end of the taskbar.

## Features

- **Remembers all apps & individual windows:** Differentiates multiple windows of the same app (such as separate Explorer folder windows) by `HWND` within the current boot session (`explorer.exe` restarts) and by `(AppID, title)` across app close/reopen and PC reboots (with `AppID` fallback if a window title changes).
- **Opens directly in place:** Inserts reopened buttons straight into their remembered slot on creation without visible jumping.
- **Pinned apps as landmarks:** Pinned taskbar apps remain untouched as stable anchors.
- **Works with *7+ Taskbar Tweaker*:** Dragging buttons to rearrange them works as usual and updates the saved order automatically.

## Tested Environment

- **OS:** Windows 10 Pro 64-bit (10.0.19045)
- **Windhawk:** v1.7.3
- **Companion:** *7+ Taskbar Tweaker* (drag reordering enabled, combining disabled)

## Installation

1. Install [Windhawk](https://windhawk.net/).
2. Search for **Taskbar App Memory (Windows 10)** in the Windhawk Explore tab (once merged into the official catalog), **or** create a new local mod in Windhawk and paste the contents of [`src/taskbar-app-memory-win10.wh.cpp`](src/taskbar-app-memory-win10.wh.cpp).
3. Save and enable the mod.

## License

MIT

## More Tools
- Browse all my open-source Windows & Antigravity tools at [silidev.github.io](https://silidev.github.io/).
