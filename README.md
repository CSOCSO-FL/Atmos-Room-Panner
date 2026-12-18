# Atmos Room Panner

An interactive Dolby Atmos panning room. Drag a sound object through the room and see which speakers play it, with each speaker's share in percent and dB. Move the speakers to where they really are in your room and read their distances and angles from the listening seat.

Two views are side by side: the **Dolby renderer's fixed room** (allocentric) on the left, and **your own room from the listening seat** (egocentric) on the right.

**[Download the Windows app (zip)](https://github.com/CSOCSO-FL/Atmos-Room-Panner/releases/latest)**  |  **[Open the live page in your browser](https://csocso-fl.github.io/Atmos-Room-Panner/)**

## Two ways to use it

**1. In the browser, without sound.** Open the page, no download. This shows the room, the percentages and your own speaker layout.
Live page: https://csocso-fl.github.io/Atmos-Room-Panner/

**2. Windows app, WITH SOUND.** Plays one real Atmos dynamic object through Windows Spatial Audio to your receiver over HDMI, so you can hear the object move as you drag it. [Download zip](https://github.com/CSOCSO-FL/Atmos-Room-Panner/releases/latest)

### Get the Windows app
1. **[Download the latest zip](https://github.com/CSOCSO-FL/Atmos-Room-Panner/releases/latest)**: on that page, under **Assets**, click `Atmos.Room.Panner.v1.2.zip`.
2. Unzip it anywhere (do not run it from inside the zip) and double-click the `.exe`. A browser tab opens with the page.
3. Install the **Dolby Access** app from the Microsoft Store. It is required, and it is what makes **Dolby Atmos for Home Theater** available in Windows.
4. In Windows: Settings > System > Sound > your HDMI device > **Spatial sound = Dolby Atmos for Home Theater**.
5. Turn the receiver volume **down**, press **Sound ON** on the page, then raise the volume slowly.
6. Close the browser tab to stop the sound and quit the app.

Needs Windows 10 or 11, an Atmos-capable receiver or soundbar over HDMI, the Dolby Access app from the Microsoft Store, and Dolby Atmos for Home Theater enabled in Windows. No internet connection is needed to run it.

The **Log** button at the top shows what the app is doing. A red dot appears next to it if something needs attention (for example spatial sound being off). The log file is `%AppData%\Atmos Room Panner\log.txt`.

**Helicopter sound and your own sounds:** the helicopter sound is in the `sounds` folder next to `AtmosPanner.exe` and plays as it is, so there is nothing to copy. To add your own WAV files (16/24/32-bit PCM or 32-bit float), click the **Sounds folder** button on the page, copy the files into the folder that opens, then close the browser tab and start the app again. The app loads new sounds only when it starts.

**Windows or your antivirus warns about the file?** The program is not code-signed, and a few scanners guess wrongly about new unsigned programs. It only plays audio, serves the page on your own PC (127.0.0.1) and writes a log file. The full source code is in this repository. In the Windows warning click "More info", then "Run anyway".

## Faux panner (Experimental)
Under the Layout buttons, **Faux panner (Experimental)** is off every time the page loads. Say which height pairs your receiver has assigned (for example Front Height and Rear Height), turn it on, and pick the pairs they should pan like (for example Top Front and Top Rear). Only the front-to-back panning of the heights changes. Ear level and left-right stay as they are. The graph shows where the faux pairs would sit and where the renderer is told the object is. In the Windows app the sound follows it.

**5.1 surround rendition:** inside the same box, with a 5.1 layout, you can choose **-0.5 Surr (5.1)** or **-1 Surr (5.1)**. This shows what would happen if Dolby placed the 5.1 surrounds further back, at -0.5 or -1 front to back instead of 0. The surrounds then reach 100% at that spot, and main and surround share 50-50 at 0.25 or 0 instead of 0.5. It is a theory check only: receivers cannot do this, and it was not captured from a real renderer. It resets to Normal on every load.

**9.1 floor:** the floor buttons also offer **9.1 floor**, which adds front wide speakers (Lw, Rw) on the side walls at 0.68 (front 100, side surround 0, rear surround -100). An object exactly on a speaker row plays only from that speaker, halfway between two rows the sound splits evenly between those two, and the wides do not change the volume. This was checked on the Dolby renderer. The shares in between are calculated the same way as the other rows.

## What is in this repo
| Path | What it is |
|---|---|
| `index.html` | The whole page. It is also the GitHub Pages site. |
| `app/AtmosPanner.cpp` | The Windows app (C++, Windows Spatial Audio API). |
| `app/page_data.h` | `index.html` embedded in the app. Regenerate it with `python make_page_data.py` in `app/` after changing the page. |
| `app/AtmosPanner.rc`, `app/AtmosPanner.ico` | Version info and icon for the exe. |


## Notes
- The panning rules come from measurements of the Dolby Atmos Renderer 5.5.1 (objects only, size 0).
- The live sound uses two Windows objects, a floor layer and a ceiling layer, because a single object bled into the surround speakers near the corners at full height. It has been tested on a layout with front and rear height speakers. Other layouts should work, but have not been tested.
- Changing the layout buttons on the page does not change what plays. Speaker assignment is set in your AVR, and changing it can delete your room correction.

## Credits
Special thanks to **azzy_mazzy** (AudioScienceReview forum), who measured how the Dolby Atmos Renderer 5.5.1 pans an object, built the panning model from those measurements, and created the original interactive panning room.

Further developed by **CSOCSO**: audio demo, allocentric and egocentric interactive room, draggable speakers with displayed angles and distances, Faux panner (Experimental). [youtube.com/@CSOCSO](https://www.youtube.com/@CSOCSO)

MIT License, Copyright (c) 2026 CSOCSO and azzy_mazzy, see `LICENSE`. Please keep the credits if you share or modify this.
