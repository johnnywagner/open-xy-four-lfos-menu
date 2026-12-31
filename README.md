# Four LFOs + Menu

An experimental alternative to Open-XY’s Four LFOs on OP-XY OS 1.2.1.
Each of the four knobs controls one column. Choose either **Four LFOs + Menu** or **Four LFOs**.
The SDK provides the same audio engine, pattern storage and lock exchange for both.

## Controls

- Press **Shift + M4** on an instrument or shared Aux page to open the menu.
  While you hold Shift, a filled **on** or outlined **off** shows each
  assigned LFO's state. Release Shift to browse. The menu stays open.
- Turn a knob to choose the type in its column. Each detent moves one row,
  even when the device reports several detents together. The list stops
  at either end. A fast turn selects the destination immediately. The
  highlight can take up to two more screen refreshes to catch up.
  Assigning an empty slot turns it on. Changing an assigned type resets
  its controls and keeps its on/off state. Instruments offer Tremolo,
  Value, Random, Element and Duck. Aux tracks use their own stock
  oscillator and routing.
- **Shift + click** a knob to switch its LFO off or on. The menu stays open and
  keeps the LFO's settings. You can also hold Shift and turn left for off
  or right for on.
  Further turns in the same direction have no effect. Bypassed slots stay
  in the rotation and their columns dim. The **–** at the top removes a
  slot and clears its controls. Sequencer locks stay with the slot number.
- **Click** a knob to open its LFO's M4 editor. A bypassed LFO
  stays off when you open it.
  An empty column shows a permanent boxed **X**. Clicking its knob
  with or without Shift briefly brightens the outline. A Shift-turn
  gives the same warning. Turning left past the dash without Shift
  stays quiet. Turn right without Shift to assign the first type.
- In the menu, **M4** opens the last LFO whose type or power you changed
  during this visit. Switching it off still counts. If you clear it,
  M4 opens the most recent edit that is still assigned. A turn that
  changes nothing leaves the choice alone. With no edits left, M4 returns
  to the current LFO or the next assigned one if you cleared it.
- With four **–** selections, opening **Shift + M4** from another page
  uses LFO 1 for the stock fallback. Even one assigned LFO prevents this,
  including one that's off.
- Outside the menu, press **M4** to enter the editor. With zero or one
  assigned LFO, stock handles the usual M4 tap. With two or more assigned, each additional
  press cycles through them in order, even while you hold notes or chords.
  The cycle includes switched-off slots and skips empty ones. A small gray
  **lfo** label and four numbers appear on the right only when cycling.
  The rounded off-white box marks the current editor. Active numbers
  use the same off-white as the stock LFO page. A dark number means off.
  An X over a dark number means the slot is empty.
- **On the M4 editor**, hold **Shift** and click **knob 1** to toggle
  whichever LFO is on screen. With Shift held, turn knob 1 left for off
  or right for on. This replaces the shifted turn on knob 1 for assigned
  LFOs. The editor stays on that slot. In the menu, each knob still
  controls its own column.

A controller machine that owns M4 keeps it. Keep the matching .xy and .oxy
files together. As in Four LFOs, stock saves the front slot. The companion
keeps the remaining slots and their locks. An explicit assignment in the
companion distinguishes a bypassed Tremolo or Aux LFO with all controls
at zero from an empty slot. Older projects without this information treat
that combination as empty.

## Development

Use the matching Open-XY SDK with the three-callback `lfoPage` interface.
The controller chooses edits, factory defaults and the empty-entry slot.
`Feedback.hpp` tracks warning times, off fades and heading highlights,
then packs all four columns into the 28 bits supplied to the display.
The controller and display share no writable menu state. From the SDK checkout
with this repository next to it, run

```sh
python3 sdk.py test --extension ../open-xy-four-lfos-menu
```

In a native build, replace the Four LFOs extension path with
`--extension ../open-xy-four-lfos-menu`. For a loadable build, the file requires
loader interface 1.9 with the three-callback editor. Rebuild the base and
extension together when upgrading from the two-callback development build. See [QA.md](QA.md) before testing.

## Display

The four columns follow the [projects folder](https://teenage.engineering/guides/op-xy/project#project-folder)
list. Each row is 20 pixels high with a five-pixel text inset. A 105-pixel
cursor leaves a 15-pixel gutter between encoder columns. Each column shows
up to nine choices, including the dash. Longer lists scroll independently.
With nine visible rows, the headings and dots move up two pixels and
the last row and scrollbar end two pixels above the bottom edge.
The current instrument and Aux lists fit without scrolling.
Only a selected name wider than 95 pixels scrolls sideways. It pauses at
each end before reversing. Shift pauses movement, and picking a different
type starts that name at the beginning. The cursor and scrollbar stay still.
Encoder 1 uses a thin off-white outline.
Encoders 2, 3 and 4 use medium gray, light gray and off-white fills. Each
heading has a fixed dot on the right in its encoder's shade. An empty
column dims its heading, list and dot. The boxed X stays visible with
or without Shift.

An assigned LFO that's switched off shows a boxed **off** over the dimmed
list. Turn its knob to see the list while choosing another type. The box
stays hidden for 200 ms after the last turn, then fades in over 300 ms.
If the display falls behind, the fade takes at least six draws to finish.
Each knob has its own timer. Holding Shift restores the **off** box
immediately and shows an inverted **on** box over each active LFO.
Both use the same centered 61 × 41 pixel frame. All four lists and their
highlights dim equally. Assigned headings brighten and empty headings
stay dim. Release Shift to clear the **on** boxes. The **off** and **X**
boxes stay in place.

The OP-XY renders the small **lfo** heading as a stock parameter label
aligned with the left edge of the number box. It stays gray when you
enter M4 or leave the menu. Cycle to another LFO with M4 to light
the heading for one second. It fades back to the resting parameter gray
over half a second. Each cycle restarts the highlight. Turning a knob
still lights only its own label. The GUI prepares the heading once and
reuses it across all six pages. The native renderer uses the same text and spacing on all six pages.
The menu captions, numbers and overlays use `Labels.hpp` and `Popup.hpp`.
The label generator reads the instrument IDs and captions
together from the SDK factory catalog's `lfo_types` array. When a new SDK
adds types, regenerate the header, update the defaults in `extension.cpp` and rebuild. Ordinary builds use the
checked-in headers. Only the native heading uses the device's own font at runtime.
Keep the font outside the repository.

On macOS, set `SDK` to the matching SDK checkout and use a local copy of
Univers Next Pro Light.

```sh
xcrun swift tools/labels.swift /path/to/UniversNextPro-Light.otf \
  "$SDK/profiles/opxy-1.2.1/content/op1_factory.json" > Labels.hpp.new && mv Labels.hpp.new Labels.hpp
xcrun swift tools/popup.swift /path/to/UniversNextPro-Light.otf > Popup.hpp
```

Check that the target SDK supports each type in the editor, audio engine
and saved projects. The current page transport uses three bits for a type
and reserves 7 for an empty slot. Adding IDs beyond 6 requires updating
that transport. The menu itself sizes and scrolls from the generated count.

Based on the Open-XY contributors’ Four LFOs capability. MIT licensed.
