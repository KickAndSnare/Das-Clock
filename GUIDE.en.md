# Das Clock 1.0 Beta 1 User Guide

## Controls and connection

Tap OK to start or stop the clock on Live. Hold OK for about 380 ms to open the switcher or go back one level. Up and Down adjust tempo or move the selection. Hold either button to scroll. Switching pages keeps the clock running. After stopping playback, wait at least two seconds for settings and setlist changes to save.

1. Set the FM-1 to JIANT BLE MIDI mode.
2. From Live, hold OK and open Devices → Scan nearby. The scan lasts ten seconds.
3. Select the device by the last four characters of its address and choose Connect. OUT means connected. NEW is a candidate, HIST is a remembered device, and OFF is manually disconnected.
4. Return to Live, set BPM with Up and Down, and press OK to start. The clock keeps running when you open other pages.

The device accepts peripherals advertising as JIANT FM-1 with a writable MIDI characteristic. Scan and manual disconnect require stopped playback. Select Forget to remove history and alias. Automatic reconnect uses previously connected addresses. The list holds sixteen entries and supports four output slots. Four-device synchronization has not been measured on hardware.

## Tracks, tempo and setlist

Select a lane in Tracks and press OK to start it on its own when stopped, or queue a quantized join or leave while playing. Press again to cancel. Grid choices range from the next clock pulse through 16 bars. Track indicators estimate a local 16-beat loop. Group join can restart active devices at a bar boundary. Restart active retains the global count. Reset bar 1 also resets it. Both clear pending individual changes.

In Tempo, OK cycles through temporary offsets of ±4, ±1 and ±8 BPM, steps of 1, 0.1 and 0.01, and rounding to an integer or a multiple of ten. Hold Up or Down to nudge during playback. Release to resume the original tempo or ramp. Adjusting the tempo manually on Live cancels a ramp.

Setlist has eight slots. Select an empty slot to create a song. Existing songs support apply, immediate switch, rename, target tempo, capture, ramp, copy, reorder and delete. Copying, deletion and overwriting require confirmation. Targets run from 40.00 to 240.00 BPM. Apply queues the next bar while playing and can ramp over 4, 8 or 16 bars. Immediate switch bypasses the wait.

The name editor supports eight characters for a song or device. Move to a position, press OK to open the five-row wheel, then press OK to write the character into the draft. Hold OK to leave the wheel. Beyond the last character are commands for character groups, deletion, insertion, save and cancel. From the first position, move up twice to reach Save quickly. Spaces appear as underscores.

## Phrase and tempo detection

Phrase supports 4, 8, 16, 32 and 64 bars. Use its menu to mark the current bar as the start, reset to the global start, change the countdown view or set a final-beat cue. While stopped, choose practice in the menu to show beats without MIDI output. Leaving Phrase ends practice.

For Tap Tempo, tap OK on each beat. Up opens the apply or reset menu, Down changes the multiplier and holding OK discards the result. Auto BPM uses microphone onsets. Aim at a clear beat, wait for about four onsets, then use Down for half, normal or double tempo. Press OK for apply or restart. Applying changes tempo only. Detection estimates tempo and does not establish phase.

## Music tools and settings

- **Analyzer** cycles through level, scope, FFT, dominant frequency, pitch and settings. OK freezes or resumes the sample across views. Levels are relative dBFS. Calibration is a single-point offset without frequency weighting. Scope windows are 6, 12 or 24 ms. Audio is processed locally.
- **Tuner** displays frequency and cents for a single note. Adjust A4 from 430 to 450 Hz. The menu resets to 440 Hz and switches sharps or flats.
- **Synth** offers continuous tone, a short preview, octave shifts, four waveforms, output level and pitch steps. Leaving the page silences it.
- **Chords and Scales** show notes and intervals on a keyboard. Choose root and type, audition the notes, and select chord inversions.
- **System** controls language, volume, brightness, sleep, beat flash, fast scrolling and track monitoring. The first press after sleep wakes the screen. Track monitoring plays sample patterns through the built-in speaker. System info shows the version and credits.

## Build and flash

Use ESP-IDF 5.5.3 for ESP32-C3. Generated fonts are included.

    idf.py -B build-zh -DDAS_DEFAULT_EN=OFF build
    idf.py -B build-en -DDAS_DEFAULT_EN=ON build

On AI Passport ESP32-C3 with 8 MB flash, back up the device and compare the existing partition table with the supplied table before flashing. Write the app-only image at 0x10000 to preserve settings. The merged image starts at 0x0 and overwrites settings. Files ending in -en default to English when no language preference is stored. Verify all downloads against SHA256SUMS.txt.
