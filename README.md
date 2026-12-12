# Atmos Room Panner

An interactive Dolby Atmos panning room. Drag a sound object through the room and see which speakers play it, with each speaker's share in percent and dB. Move the speakers to where they really are in your room and read their distances and angles from the listening seat.

Two views are side by side: the **Dolby renderer's fixed room** (allocentric) on the left, and **your own room from the listening seat** (egocentric) on the right.

## Two ways to use it

**1. In the browser, (no sound).** Open the page, no download. This shows the room, the percentages and your own speaker layout.
Live page: https://csocso-fl.github.io/Atmos-Room-Panner/ (works once GitHub Pages is switched on for this repo).

**2. Windows app, with sound.** Plays one real Atmos dynamic object through Windows Spatial Audio to your receiver over HDMI, so you can hear the object move as you drag it.

### Install the Windows app
1. Go to **Releases** on this page and download `AtmosRoomPanner-Setup.exe`.
2. Run it, then start **Atmos Room Panner** from the Start menu. A browser tab opens with the page.
3. In Windows: Settings > System > Sound > your HDMI device > **Spatial sound = Dolby Atmos for home theater**.
4. Turn the receiver volume **down**, press **Sound ON** on the page, then raise the volume slowly.

Needs Windows 10 or 11, an Atmos-capable receiver or soundbar over HDMI, and Dolby Atmos for home theater enabled in Windows. No internet connection is needed to run it (the page only falls back to a standard font without one).

The **Log** button at the top shows what the app is doing. A red dot appears next to it if something needs attention (for example spatial sound being off). The log file is `%AppData%\Atmos Room Panner\log.txt`. **Quit app** closes the program.

**Your own sounds:** put WAV files (16/24/32-bit PCM or 32-bit float) in `%AppData%\Atmos Room Panner\sounds`. The **Sounds folder** button opens it. They load when the app starts and appear in the Sound list.

## What is in this repo
| Path | What it is |
|---|---|
| `index.html` | The whole page. It is also the GitHub Pages site. |
| `app/AtmosPanner.cpp` | The Windows app (C++, Windows Spatial Audio API). |
| `app/page_data.h` | `index.html` embedded in the app. Regenerate it with `python make_page_data.py` in `app/` after changing the page. |
| `installer/AtmosRoomPanner.iss` | Inno Setup script that builds the installer. |

## Build it yourself
1. Visual Studio 2022 with the **Desktop development with C++** workload. Create a Console App, delete its sample code, and add `app/AtmosPanner.cpp` (keep `page_data.h` next to it).
2. Set **x64** and **Release**. In Project Properties: Linker > System > SubSystem = **Windows**, and C/C++ > Code Generation > Runtime Library = **Multi-threaded (/MT)**.
3. Build. Copy `AtmosPanner.exe` into `installer/` and compile `AtmosRoomPanner.iss` with Inno Setup to make the installer.

## Notes
- The panning rules come from measurements of the Dolby Atmos Renderer 5.5.1 (objects only, size 0).
- The live sound uses two Windows objects, a floor layer and a ceiling layer, because a single object bled into the surround speakers near the corners at full height. It has been tested on a layout with front and rear height speakers. Other layouts should work, but have not been tested.
- Changing the layout buttons on the page does not change what plays. Speaker assignment is set in your AVR, and changing it can delete your room correction.

## Credits
Special thanks to **azzy_mazzy**, a member of the AudioScienceReview forum, for creating the basics of this tool.

Further developed by **CSOCSO**: audio demo, allocentric and egocentric interactive room, draggable speakers with displayed angles and distances. [youtube.com/@CSOCSO](https://www.youtube.com/@CSOCSO)

MIT License, see `LICENSE`. Please keep the credits if you share or modify this.
