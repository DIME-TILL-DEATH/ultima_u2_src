# Menu API migration

## IR browser

`IrBrowserMenu` implements the former `browser_menu` state through
`AbstractMenu`. The legacy entry in CabSim opens it with `showChild()`.
The parent is still the legacy Cab screen; the GUI dispatcher redraws it
at item 2 after the child returns and consumes that event before processing
the legacy switch. The old browser initialization and event handler are
retained as comments in `gui.cc` for comparison.

- Rotation uses the existing filesystem browser notifications and auditions the
  selected file via `wav_read()`. The initial file and files reached after
  entering a directory are also auditioned before they can be selected.
- Click enters a directory or confirms a valid file (`load_i = 1`). Invalid
  files stay in the browser and display the existing WAV error.
- Edit/Esc restores the saved preset impulse (`load_imp()`, `load_i = 0`).
- The existing filesystem API, WAV format requirements, preset save logic,
  and folded path presentation remain unchanged. The audio mute/processing
  handshake protects preview and restore. The root parent entry is skipped.

Hardware regression checklist: open CabSim > browser, move both directions,
enter/leave directories (including an empty directory), preview a supported
48 kHz/24-bit mono WAV, reject an invalid WAV, confirm and save/reload the
preset, cancel a preview, and verify that the closing click/Edit event does
not affect the Cab screen. Check the footswitch tuner transition while the
browser is open.

The next migration step is to make the Cab screen itself an AbstractMenu
descendant, removing the remaining legacy return bridge.
