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
- **Shift + click** switches an assigned LFO off or on without losing its
  controls. Alternatively, hold Shift and turn left for off or right for on.
  Further turns in the same direction have no effect. Bypassed slots stay
  in the rotation and their columns dim. The **–** at the top removes a
  slot and clears its controls. Sequencer locks stay with the slot number.
- **Click** an assigned column to open its editor, even when switched off.
  Press **M4** to leave the menu. If the current slot was removed, this
  opens the next assigned slot, if any.
- Press **M4** to enter the editor. With zero or one assigned LFO, stock
  handles the usual M4 tap. With two or more assigned, each additional
  press cycles through them in order, including ones switched off. Only
  empty slots are skipped. The number strip appears only when cycling.
  The white box marks the current editor, gray numbers mark bypassed
  slots and the faintest numbers are empty.

A controller machine that owns M4 keeps it. Keep the matching .xy and .oxy
files together. As in Four LFOs, stock saves the front slot. The companion
keeps the remaining slots and their locks. An explicit assignment in the
companion distinguishes a bypassed Tremolo or Aux LFO with all controls
at zero from an empty slot. Older projects without this information treat
that combination as empty.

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
visible under its numbered heading. For active LFOs, encoder 1 uses a thin
white outline and encoders 2, 3 and 4 use medium gray, light gray and white
fills. All bypassed and empty columns use the same white outline as
encoder 1 and dim their headings and list text.

A filled circle means on. A hollow circle means off. Empty columns have
no circle. The circles stay gray until Shift is held, then light up white.

The display callback draws the fixed captions in `Labels.hpp`. It needs no
additional display content. To change the labels, edit `tools/labels.swift`
and regenerate the coverage spans on macOS with a local copy of Univers
Next Pro Light. Keep the font outside the repository.

```sh
xcrun swift tools/labels.swift /path/to/UniversNextPro-Light.otf > Labels.hpp
```

Based on the Open-XY contributors’ Four LFOs capability. MIT licensed.
