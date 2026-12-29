# LFO Bank device check

The host tests cover gestures, all enable masks, the two page layouts and
drawing bounds. The device checks below are pending. Use backed-up test projects.
Record the OS hash, extension commit, SDK commit and build layout for each run.

1. Start on M1, press Shift + M4 and release both keys in each order. Confirm
   that the four columns stay visible. Try M2, M3 and M4 as starting pages.
   Compare the lowercase labels, row spacing, highlight corners and text inset
   with Shift + Project. Check that there are no scroll bars or dividers.
   Check the numbered headings and a white outline for the first selection.
   The next three selections should have medium gray, light gray and white fills.
2. Try every knob. Check the dash at the top, the five instrument types,
   the limits at each end and one step per turn. Listen for the correct type.
3. Edit a nonzero amount and rate. Shift-click the knob twice. Verify that the
   heading and list dim together, only this modulation stops, and it resumes unchanged.
   Select the dash and confirm the slot no longer cycles.
4. Use slots 1 and 3, then 2 and 4. Check the wrap, the white number box just
   above M4, dim numbers for the skipped slots and no left-edge dots. Test
   all four slots. Check the bottom of each stock page for overlap.
5. Click a bypassed column and edit it. Reduce the running set to one and
   confirm the number row disappears and stock M4 toggles the remaining LFO.
   Clear the last slot, then add a new one.
6. Check FX I, FX II and a shared Aux page. Confirm the Aux choice and
   destination controls. Verify that a controller with its own M4 stays in charge.
7. Change tabs and tracks while a column is open. Check Shift turns in the
   editor, keyboard play, held steps and any other installed menu shortcuts.
8. Play a loop with several LFOs and locks. Switch slots, change patterns,
   save and reopen. Verify the selection, bypass flags, controls, locks and
   sound. Check for audio dropouts or slow redraw during menu use.
