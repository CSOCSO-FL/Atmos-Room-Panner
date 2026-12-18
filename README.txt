ATMOS ROOM PANNER 1.2
By CSOCSO - youtube.com/@CSOCSO
Source and updates: https://github.com/CSOCSO-FL/Atmos-Room-Panner

Special thanks to azzy_mazzy, a member of the AudioScienceReview forum, for creating the basics of this tool.

WHAT IT IS
An interactive Dolby Atmos panning room. Drag an object through the room and see how the renderer shares it between the speakers, with each speaker's share in percent and dB. With an Atmos receiver it also plays the sound as a real Atmos object, so you hear it move.

HOW TO START
1. Unzip this folder anywhere. Do not run it from inside the zip.
2. Double-click the .exe. Your browser opens the page.

SOUNDS
The helicopter sound is in the "sounds" folder next to the .exe. It plays as it is, so there is nothing to copy. Pick it in the Sound list.
To add your own .wav files (16/24/32-bit PCM or 32-bit float):
1. In the app page, click the "Sounds folder" button under the Sound controls. A folder opens.
2. Copy your .wav files into that folder.
3. Close the browser tab (this stops the app) and double-click the .exe again. The app loads new sounds only when it starts.

PLAY
1. Turn the receiver volume down, press Sound ON, then raise the volume slowly and drag the object.
2. Close the browser tab to stop the sound and quit the app.

FAUX PANNER (EXPERIMENTAL)
Lets heights assigned one way in your receiver pan like another, without changing the assignment in the receiver. For example, with Front Height and Rear Height assigned, make them pan like Top Front and Top Rear: they reach full level at the 0.5 point and hold from there.
1. Under "Height pairs assigned in your receiver", pick the pairs your receiver really has.
2. Click "Faux panner (Experimental)" to open it, click On, and pick the pairs they should pan like (the same number of pairs).
3. Move the object. Only the front-to-back panning of the heights changes. Ear level and left-right stay as they are. The graph shows where the faux pairs would sit.
It is always Off when the page loads. Turn it Off to go back to normal.

5.1 SURROUND RENDITION (THEORY CHECK ONLY)
Inside the same Faux panner box, with the 5.1 floor selected, you can choose "-0.5 Surr (5.1)" or "-1 Surr (5.1)". This shows what would happen to the speaker shares IF Dolby placed the 5.1 surrounds further back.
Normally the 5.1 surrounds reach 100% when the object is at 0 (middle point front to back) and stay there all the way back. With these options they reach 100% at -0.5 or -1 instead, and the front speakers and the surrounds share 50-50 at 0.25 (-0.5) or 0 (-1) instead of 0.5. A dashed box on the graph shows where the surrounds are assumed to sit. Heights are not changed.
A real receiver cannot do this. It is only for checking an idea, and it is not captured from a real renderer. In the Windows app the sound follows it, so you can listen to the what-if. It is always Normal when the page loads.

9.1 FLOOR (ESTIMATED)
The floor buttons also offer "9.1 floor (est.)", which adds front wide speakers (Lw, Rw) on the side walls at 0.68 (front 100, side surround 0, rear surround -100). 9.1 was not measured from the real renderer. Someone who knows the renderer said: an object exactly on a speaker row plays only from that speaker, halfway between two rows the sound splits evenly between those two, and the wides do not change the volume. Every position in between is calculated, so those percents are estimates, and the page says so.

READING THE BARS
Thick bar: the speaker's share of the total sound across the whole system.
Thin line under it: its share within its own layer (ear level or heights).

WHAT YOU NEED FOR SOUND
- Windows 10 or 11 and an Atmos-capable receiver connected over HDMI.
- Windows Sound settings: pick the HDMI device and set Spatial sound to "Dolby Atmos for home theater" (Windows asks you to install the free Dolby Access app from the Microsoft Store if you do not have it).
- No internet connection is needed to run it.

IF SOMETHING GOES WRONG
Click Log at the top of the page. A red dot means there is something to read. The log is also saved as log.txt in %AppData%\Atmos Room Panner

WINDOWS OR YOUR ANTIVIRUS WARNS ABOUT THE FILE
The program is not code-signed, and a few scanners guess wrongly about new unsigned programs. It only plays audio, serves the page on your own PC (127.0.0.1) and writes a log file. The full source code is on GitHub. In the Windows warning click "More info", then "Run anyway".

TO UNINSTALL
Delete this folder, and optionally %AppData%\Atmos Room Panner (it only holds the log).

MIT License, Copyright (c) 2026 CSOCSO and azzy_mazzy.
