# LFO Bank

An experimental alternative to Open-XY’s Four LFOs on OP-XY OS 1.2.1.
Each of the four knobs owns one column. Use LFO Bank alone in place of Four LFOs.
The SDK provides the same audio engine, pattern storage and lock exchange for both.

## Controls

- Press **Shift + M4** on an instrument or shared Aux page to open the bank.
  Release Shift to browse. The menu stays open.
- Turn a knob to choose the type in its column. A type change enables that slot
  with fresh starting values. Instruments offer Tremolo, Value, Random, Element
  and Duck. Aux tracks use their own stock oscillator and routing.
- **Shift + click** bypasses or resumes the slot without losing its controls.
  Bypassed columns dim. The **–** at the top clears the assignment and its
  controls. Sequencer locks stay with the slot number.
- **Click** a populated column to open its editor, even if bypassed.
  Press **M4** to leave the menu without choosing a column. This returns to a
  running slot if the old one is off and another is running.
- Press **M4** to enter the editor. With one running slot its normal on/off
  gesture is available. With two or more, another press cycles through running
  slots in order. The white box over M4 marks the editor. Dim numbers are
  skipped. If all four are empty, another press opens the menu.

A controller machine that owns M4 keeps it. Keep the matching .xy and .oxy
files together. As in Four LFOs, stock saves the front slot. The companion
keeps the remaining slots and their locks. The engine’s existing unused-slot
marker is an off Tremolo or Aux slot with all controls at absolute zero.
Such a slot looks empty.

## Development

Use the Open-XY SDK with the experimental `lfoPage` interface. The general
SDK 2.x version range alone does not supply this feature. From the SDK checkout
with this repository next to it, run

```sh
python3 sdk.py test --extension ../open-xy-lfo-bank
```

In a native build, replace the Four LFOs extension path with
`--extension ../open-xy-lfo-bank`. For a loadable build, the file requires
loader interface 1.9 with LFO page support. See [QA.md](QA.md) before testing.

## Display

The four columns follow the [projects folder](https://teenage.engineering/guides/op-xy/project#project-folder)
list. Each row is 20 pixels high with a five-pixel text inset. A 105-pixel
cursor leaves a 15-pixel gutter between encoder columns. Every choice stays
visible under its numbered heading. Encoder 1 uses a thin white outline.
Encoders 2, 3 and 4 use medium gray, light gray and white fills. Bypassed
and empty columns dim the heading, choices and highlight together.

The display callback draws the fixed captions in `Labels.hpp`. It needs no
additional display content. To change the labels, edit `tools/labels.swift`
and regenerate the coverage spans on macOS with a local copy of Univers
Next Pro Light. Keep the font outside the repository.

```sh
xcrun swift tools/labels.swift /path/to/UniversNextPro-Light.otf > Labels.hpp
```

Based on the Open-XY contributors’ Four LFOs capability. MIT licensed.
