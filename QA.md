# LFO Bank device check

The host tests cover gestures, all 81 empty, bypassed and active combinations, the two page layouts and
drawing bounds. The device checks below are pending. Use backed-up test projects.
Record the OS hash, extension commit, SDK commit and build layout for each run.

1. Start on M1, press Shift + M4 and release both keys in each order. Confirm
   that the four columns stay visible. Try M2, M3 and M4 as starting pages.
   Compare the lowercase labels, row spacing, highlight corners and text inset
   with Shift + Project. Check that there are no scroll bars or dividers.
   With all four LFOs on, check the headings and first white outline.
   The next three selections should have medium gray, light gray and white fills.
2. Try every knob. Check the dash at the top, the five instrument types,
   the limits at each end and one step per turn. Listen for the correct type.
3. Edit a nonzero amount and rate. Shift-click the knob twice. Verify that the
   heading and list dim together, only this modulation stops, and it resumes unchanged.
   Check that the selected row uses encoder 1’s white outline while off.
   The dim caption should remain legible on black. Turn the LFO on and
   confirm its original highlight returns. Hold Shift without moving a
   knob. Filled (on) and hollow (off) circles should brighten from gray
   to white in place. Release Shift and check that both dim again.
   Shift-turn left twice to switch off and right twice to resume.
   Confirm the type and settings stay put and that empty slots ignore Shift.
   Select the dash. Check the white outline, no circle even with Shift
   held, and that the slot no longer cycles.
4. Use slots 1 and 3, then 2 and 4. Check the wrap, the white number box just
   above M4 and no left-edge dots. Switch slot 3 off and confirm M4 still
   visits it. Its unselected number should appear brighter than an empty
   number and dimmer than an active number. Switch all assigned LFOs off
   and repeat the cycle. Test all four slots. Check the bottom of each stock page for overlap.
5. Click a bypassed column and edit it. Reduce the assigned set to one and
   confirm the number row disappears and stock M4 toggles the remaining LFO.
   Clear the last slot. Close the menu and press M4 both on and off the LFO
   page. Expect stock operation with no selector or number row. Open the
   menu with Shift + M4 and add a new slot.
6. Check FX I, FX II and a shared Aux page. Confirm the Aux choice and
   destination controls. Verify that a controller with its own M4 stays in charge.
7. Change tabs and tracks while a column is open. Check Shift turns in the
   editor, keyboard play, held steps and any other installed menu shortcuts.
8. Play a loop with several LFOs and locks. Switch slots, change patterns,
   save and reopen. Verify the selection, bypass flags, controls, locks and
   sound. Repeat with a bypassed Tremolo or Aux LFO with every control at
   zero. Verify it stays assigned. Check for dropouts or slow redraw.
