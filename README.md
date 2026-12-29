# Distortion Master

Seven distortion pedals in one, six classics and one original, each simulated from its schematic. Pick a pedal from the drop-down and the panel shows that pedal's own controls. VST3 plugin, made to sit in front of an amp simulator such as [Teal](https://github.com/LexLongcoding/TealAmp). The heavier sibling of [Drive Tiger](https://github.com/LexLongcoding/DriveTiger).

![Distortion Master](docs/img/spirit-distortion.jpg)

## Download

Get the latest build from **[Releases](https://github.com/LexLongcoding/DistortionMaster/releases/latest)**: Windows, macOS and Linux.
The **[User Manual (PDF)](docs/DistortionMaster-User-Manual.pdf)** covers installation, every pedal and settings to try.

## The pedals

| Pedal | Controls | Circuit |
|---|---|---|
| Bat | Distortion, Filter, Volume | LM308 with its real bandwidth and slew rate, 1N914 pair, 2N5458 |
| Spirit Distortion | Distortion, Filter, Amplitude, Octave, Clipping (4-way), Boost, octave and boost footswitches | Transistor octave fuzz, LM308, BS170 boost |
| Blast Furnace | Dist, Level, Low, Middle, Mid Freq, High | NJM4558 x4, 1N4148 pair, 2SC1815 gyrators |
| Super Distortion | Drive, Tone, Volume | JRC4558D, 1N914 pair |
| Uno Distortion | Tone, Level, Distortion | 2SC2240 booster, M5223AL, 1N4148 pair |
| Dungeon Master | Guts, Pain, Scream, R.I.P. | Fixed gain, 1N4148 pair, 2N5088 gyrators |
| Shadow | Gain, Voice, Tone, Volume, Dark and Compress footswitches | LM301 x2, red LED and 1N4148s in the feedback loops, 2N5088 |

## How it works

- **Part by part.** `dsp/Circuit.h` reads a netlist (parts and node names) and solves it with nodal analysis, trapezoidal capacitors and a Newton solver for diodes, transistors and op-amps. Stages load each other and pots interact as they do on the board.
- **Cut only where it is exact.** `dsp/Board.h` splits a pedal at op-amp outputs, which nothing downstream can load (and once, in Spirit Distortion, at a linear network that both sides carry a copy of). Large circuits run several times faster that way.
- **Checked against ngspice.** `test/validate_spice.py` runs every complete, uncut pedal in both simulators over 43 settings. The difference is typically -50 dB (0.3 %) or lower; the largest is -30 dB, on the edges of a fully clipped 3 kHz wave.
- **Low latency.** 0 samples reported. The 4x oversampling filters delay the signal by about 0.08 ms at 48 kHz.
- **CPU.** Bat and Super Distortion are light. Spirit Distortion, the largest circuit, costs roughly two to three times as much. A bypassed pedal is not simulated at all.

1.0 at the plugin input is treated as 1 volt at the guitar jack. The pedals are level-matched with the knobs at noon.

### Where the schematics leave a choice

- Bat and Spirit Distortion: turning Filter up makes the sound darker, as drawn.
- Spirit Distortion: the schematic offers a toggle or a four-way rotary for clipping; this uses the rotary.
- Uno Distortion: the op-amp is not named on the drawing. It is taken as the M5223AL.
- Dungeon Master: the drawing does not name the op-amps or the input JFET. They follow a clone parts list: two 4558s, a 2N5457 and six 2N5088s. Its three EQ pots are audio taper as drawn, so flat is at about 8.5.
- Shadow: an original circuit, not yet confirmed against a built pedal. Its two switches swap the socketed parts: Dark changes a 220 pF capacitor to 470 pF, Compress changes the LED to a 1N4148.

## Adding a pedal

1. Write `dsp/pedals/MyPedal.h`, following one of the others. Name the nodes however you like, but ngspice ignores case, so do not use both `m` and `M`. `"0"` is ground; every stage goes from `"in"` to `"out"`.
2. In `dsp/Pedals.h`, include it and append `&MyPedal` to the list. Append only: sessions store the position.
3. Build and run `test/engine.cpp levels` to get the loudness-match number.

The drop-down, the panel and the host's names update themselves. New part models go in `dsp/Parts.h`.

## Building

| System | Command |
|---|---|
| Linux | `make` (needs OpenGL, X11, Xext, Xrandr and Xcursor headers) |
| macOS | `make MACOS_UNIVERSAL=true` |
| Windows, cross-compiled from Linux | `make WINDOWS=true CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar` |

Results go to `bin/`. The coat of arms is drawn by `ui/gen_crest.py`, the rest of the artwork by `ui/gen_art.py`, and the manual by `docs/build_manual.py`.

GitHub Actions builds all three systems and runs [pluginval](https://github.com/Tracktion/pluginval). To publish a release, bump `VERSION`, update `docs/RELEASE_NOTES.md` and push to `main`.

## License and credits

The source is under the [MIT license](LICENSE). `dpf/` and the font keep their own terms.

- Schematics: ElectroSmash, PedalPCB, kanengomibako, General Guitar Gadgets, and a simulator schematic of unknown author.
- [DPF](https://github.com/DISTRHO/DPF) and pugl (ISC), NanoVG (zlib). Font: Distortion Master Fraktur, based on Euler Fraktur by Hermann Zapf and the AMS (SIL Open Font License).
- The horses are adapted from the coat of arms of Pennsylvania.

Distortion Master is an independent project, not affiliated with or endorsed by any pedal maker.
