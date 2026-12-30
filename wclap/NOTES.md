# Stone Phaser

A WCLAP port of [Stone phaser](https://github.com/jpcima/stone-phaser) by Jean Pierre Cimalando, mono (`stone-phaser`) and stereo
(`stone-phaser-stereo`). It is not an official build.

It is made from the newest commit, f057ea5 of April 2022, not from the tag v0.1.2 (8ae2fc7 of 2019). The plugin still calls itself 0.1.2, so that is
the version here. New since the tag: "Bypass" passes the input on unchanged once it has faded over, and it builds with a newer DPF. Parameters and
phaser are the same.

Build: `git submodule update --init dpf`, in `dpf` the same for `dgl/src/pugl-upstream`, then `scripts/build-port.sh ../stone-phaser` and
`scripts/build-port.sh ../stone-phaser stone-phaser-stereo` in `circuit-forge`.

## Licence

The plugin is under the Boost Software License 1.0. The pictures of the knob, the footswitch and the light are the same, pixel by pixel, as in the
[MOD SDK](https://github.com/mod-audio/mod-sdk) (`knobs/lata/lata.png`, `pedals/footswitch.png`, `pedals/red-light-on.png` and `-off.png`), which is
under the GPL 3. The original doesn't mention it. So the bundle as a whole is under the terms of the GPL 3; the code alone stays under Boost's.

The phaser is written in Faust (`dsp/`), under CC0 or Boost's licence. The generated code (`plugins/*/gen`) contains functions of Faust's libraries.
Under the MIT-style STK licence are those by Julius O. Smith III (`fi.iir`, `fi.fir`, `ba.tau2pole`, `ba.midikey2hz`, `ba.hz2midikey`, `si.smooth`) and
by Bart Brouns (`os.lf_sawpos`). Those by GRAME (`ba.if`, `ba.time`, `si.interpolate` and five of `maths`) are under the LGPL with an exception that
allows any licence for generated code. The font is Cooper Hewitt, under the SIL Open Font License.

## What works

Tried by script in the kit's test page, in Chromium, and partly in Firefox and WebKit: every knob by mouse and wheel, the colour switch, the
footswitch with its light, saving and loading the state with the editor open and after reopening it, damaged states, all of it with the audio stopped, too.
The picture is the original's, drawn with Cairo, except for shades at the edges of the frame around "JPC". On sharp screens it's sharper.

`module.wasm` was compared with the original's engine, built natively without `-ffast-math` and with the same maths library: 600 scenes with default,
random and moving settings at 44.1 to 192 kHz differ by less than -420 dB. The original's own builds use `-ffast-math`. Such a build differs
from ours by -60 dB on average, but up to -8 dB in mono and -6 dB in stereo with some random settings, from its own build without that option just as much.

## What was repaired

- One infinite or not-a-number input sample broke the phaser's sound until the next restart. Such samples count as 0 now, and input beyond
  40 dBFS is cut there. A bypassed plugin still passes on what it gets.
- The output ends at 40 dBFS. Some hosts take more for a fault and silence it.
- Values that fade to 0 are set to 0 below 1e-20: WebAssembly can't switch off the slow arithmetic with denormal numbers, as the original does.

## As in the original

- The editor shows no values, a double click doesn't reset a knob, and a knob jumps to the angle of the mouse.
- After a start or a reset, the wet sound fades in within half a second.
- The first plugin is mono, in and out.

Not tested: a native host, touch.

## What was changed

- DPF is updated from 86a621b to 461ea6d, which has CLAP and which the kit needs.
- The editor's drawing code is written for Cairo. `cairo/` has the few functions of it that are used, drawn with DPF's NanoVG, and scales the images as
  Cairo does. The text goes through NanoVG too (`FontEngine`, with the line
  heights of Cooper Hewitt written in, as NanoVG would put "JPC" a pixel lower). All widgets are drawn in one NanoVG frame, which `PictureEnd` ends.
- `KnobSkin` can hold images with more pixels than their size, for sharp screens.
- A CLAP id, features, the editor and its size in `DistrhoPluginInfo.h`.
- `PhaserPlugin::run` and the end of `compute` in `plugins/*/gen/StonePhaserDsp.cpp`, for the repairs above. Generate those files anew, and the
  last one is lost.
- The original's files for Travis are gone.
