# Four LFOs + Menu device check

The host tests cover gestures, all 81 empty, bypassed and active combinations, the two page layouts and
drawing bounds. The frame tests check both packed layouts, independent timers,
wraparound and cycling. Compare this revision with v0.1.3 on the same screen
and project. Start with the heading, off fade and empty clicks. The device
checks below are pending. Use backed-up test projects.
Record the OS hash, extension commit, SDK commit and build layout for each run.

1. Start on M1, press Shift + M4 and release both keys in each order. Confirm
   that the four columns stay visible. Try M2, M3 and M4 as starting pages.
   Compare the lowercase labels, row spacing, highlight corners and text inset
   with Shift + Project. Check that neither stock list shows a scrollbar
   or dividers. In the long-list preview, check that the headings and dots
   move up two pixels together. Only the column being turned should scroll.
   Check that the ninth row and scrollbar leave two pixels clear at the bottom.
   For longer names, check that only a selected name scrolls sideways.
   Watch it pause at each end, reverse and stay inside the cursor. Hold
   Shift to pause it and select another type to restart at the beginning.
   Check that low letters such as p and g stay inside the row.
   Check the fixed solid dots to the right of the headings, starting with
   dark gray for the first knob. Check the first off-white selection outline.
   The next three selections should have medium gray, light gray and off-white fills.
2. Try every knob. Check the dash at the top, the five instrument types,
   the limits at each end and one row per detent. Compare a quick three-click
   turn from Tremolo to Element with three slow clicks, then reverse it.
   Watch the highlight pass Value and Random. Compare quick turns with
   Shift + M3. Reverse mid-turn and try two knobs at once. Click during
   a quick turn to check that the editor opens the destination type.
   Repeat with the slot off and while holding a chord. Check that the
   highlight catches up within two more redraws. Hold Shift to snap to
   the current type immediately.
   A longer sweep should stop at Duck or the dash. Listen for the correct type.
3. Set a nonzero amount and rate. In the menu, Shift-click the knob.
   The menu should stay open with a centered boxed **off** over the dimmed
   text and selection. Only this modulation should stop. Shift-click again
   and check it resumes unchanged. Release Shift and the knob in both
   orders and check that no extra toggle occurs. Shift-turn left twice to
   switch off and right twice to resume.
   Switch off again and turn the knob without Shift. Confirm the type changes
   while modulation stays off. The box should disappear, stay hidden for
   200 ms after the last turn and fade back in over about 300 ms. Watch
   for intermediate shades even while playing a busy project. Turn again
   during the fade and check it clears immediately. Try two knobs at once
   and check that each box returns independently.
   With a mix of active, switched-off and empty slots, hold Shift. Each
   active slot should show dark **on** text on a filled off-white box.
   Each switched-off slot should immediately show the outlined **off** box.
   Check the boxes line up and share the same size, corners and baseline.
   The lists and selections should dim equally and all assigned headings
   should be bright. While holding Shift, turn left and right or click a
   knob. Only its badge should change. Release Shift and check that only
   the **on** boxes disappear. Repeat on an Aux track.
   Select the dash and check the entire column, including the dot, stays dim
   with Shift held. A centered boxed X should appear as soon as the dash is
   selected and stay there after several seconds, including when reopening
   the menu. Without Shift, turn left past the dash repeatedly. The
   outline should stay gray, even if you immediately press Shift.
   Release Shift and click the empty knob. Only its outline should light
   for 440 ms. The slot stays empty and the menu stays open. Turning
   left during the flash should not extend it. Edit another LFO, click
   the empty knob and press M4. Expect the LFO you edited. Reopen the menu.
   Shift-turn either way or Shift-click. Only that outline should brighten
   for 440 ms after the last attempt. The X stays steady and the slot stays
   empty. Try two columns in succession to check independent timing.
   Release Shift during a flash. The outline should turn gray immediately
   and stay gray if you press Shift again. Turn right without Shift to
   assign and enable the first type. Check the X disappears and turning
   back to the dash restores the X with its gray outline.
4. Use slots 1 and 3, then 2 and 4. Hold a note and press M4 repeatedly,
   then try a chord. Check that M4 cycles and wraps once per press, without
   changing power or interrupting notes. Release M4 and the notes in both
   orders. Try Shift + M4 while holding notes. Check the numbers run from
   1 to 4 down the right margin. Check that “lfo” starts at the left
   edge of the number box and shares the baseline, size, spacing and
   weight of “speed” and “amount”. Let the controls settle and compare
   the gray with “vol” on Tremolo and “amount” on Value and Duck. The
   “o” and “l” in “vol” should match those in “lfo”. With two or more
   assignments, enter M4 from another page. “lfo” should stay gray.
   Press M4 again to cycle. Each successful cycle should light “lfo”
   in the same off-white as the number box for one second, then fade
   back to the resting gray over half a second. Press again mid-fade
   to check it lights up immediately. Leave and return while it is still
   bright and check that it returns gray. Turn a knob after it settles and
   check that only its own caption brightens. Opening a slot with a
   knob or leaving the menu with Shift held should leave “lfo” at rest.
   Try an Aux track and check a track change clears the highlight.
   Tap Bar and release it on M4 with two or more slots assigned.
   The heading and numbers should stay hidden until Bar disappears
   and return together on the first M4 frame. Try a long hold and
   repeated taps on both instrument and Aux tracks. Confirm that the
   selected slot and its power state stay the same.
   Compare the box and active numbers to the stock LFO graphics.
   They should share the same off-white with no brighter fringe around the
   dark digit. Check for stray dots on the left. Switch slot 3 off and confirm M4 still
   visits it. Its unselected number should be dark gray. Empty numbers
   should have an X over them. Switch all assigned LFOs off
   and repeat the cycle. Test all four slots. Check the right side of every
   instrument and Aux editor for overlap and the bottom for stray numbers.
5. Click a bypassed LFO and check its M4 editor opens with the LFO
   still off. Repeat with an active LFO and check it stays on.
   On each M4 editor, Shift-click knob 1 and confirm only the displayed
   LFO changes power. Release Shift and the knob in both orders. Try
   Shift-turn left twice, then right twice. Check the page stays put,
   parameters and other slots stay unchanged and the second turn has no
   extra effect. Check the center off box, the current number highlight,
   and the dim number after cycling away. Repeat while holding a note.
   Reduce the assigned set to one and confirm the label and numbers disappear
   and stock M4 toggles the remaining LFO, including while playing notes.
   Verify the same knob 1 shortcut with that single LFO.
   Clear the last slot. Close the menu and press M4 both on and off the LFO
   page. Expect stock operation with no selector or numbers. Open the
   menu with Shift + M4 and add a new slot.
   Clear all four slots to **–** after editing LFO 4. Press M3, then
   Shift + M4. Stock should bring up LFO 1, with 2–4 still empty. Repeat
   from LFO 2 and 3. Four assigned **off** slots should keep their order
   and settings. Opening the menu while already on M4 should keep your place.
   In a fresh menu visit, change the type in column 3 and press M4. Expect
   LFO 3. Reopen the menu, switch LFO 2 off and press M4. Expect LFO 2
   still off. Try both Shift-click and Shift-turn, including switching back on.
   Change 3, change 4, then clear 4. M4 should open 3. A turn at a list
   boundary or a repeated power command should leave the target unchanged.
   Click another assigned knob to open it directly. Reopen the menu without
   making an edit and press M4 to check it returns to that same LFO.
6. Check FX I, FX II and a shared Aux page. Confirm the Aux choice and
   destination controls. Verify that a controller with its own M4 stays in charge.
7. Change tabs and tracks while a column is open. Check Shift turns in the
   editor, keyboard play, held steps and any other installed menu shortcuts.
8. Play a loop with several LFOs and locks. Switch slots, change patterns,
   save and reopen. Verify the selection, bypass flags, controls, locks and
   sound. Repeat with a bypassed Tremolo or Aux LFO with every control at
   zero. Verify it stays assigned. Check for dropouts or slow redraw.
