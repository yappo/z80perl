# B6 browser check (in progress, 2026-09-30)

- Actual IAB at http://127.0.0.1:8080/, ABI24 image27e7bd42de9b.
- Initial metadata/image hash preflight succeeded.
- Original source `print "hello Z80\n";` (20bytes).
- Compile pause 4,315,754T, 4OP, parser96/512B, no stdout.
- Instruction boundary 4,315,756T; save enabled, CPU2440, physical801C:440, MACHINE32_PHASE+5.
- Machine save JSON is visible in the UI, format z80perl-machine-snapshot, 3,766,726chars.
- The first download attempt had no visible success. A second visible link download did not produce a download event in the selected IAB within5seconds. No JavaScript errors were reported. Do not claim browser download succeeded.
- The saved JSON was read from the visible readonly textarea into build/bank/b6-browser-snapshot.json for evidence. No runtime internals were read by browser evaluation.
- Original continuation succeeded with stdout hello Z80 + newline, 5,361,890T.
- The attempted file-chooser upload for browser restore was denied by the user in the browser permission flow. The action was stopped; no indirect upload/paste/alternate-browser workaround. Browser file-restore round trip is unverified. Node codec/full continuation tests do pass, but are separate evidence.
- User asked what the file operation does. Explained it restores registers, physicalmemory, selectors and inputposition, uses only local page JS and does not send to server; apologized for requesting file selection before explaining it.

## Additional verified UI behavior

- Two input frames with the same name case.pl: `$n=4;sub old {++$n}` and `print old();`. Output5, normal exit, 16,168,779T. Hashes 8bc014716181897c859a4cde1287f36c554aa217d110eca46931a0a496721f16 and 97395c8544383466298cdc677890e974dac9f9950bac26536f04e62c98698741 associated with unit1 and2.
- Selected old unit1: 10OP displayed. CPU raw memory E000 and bank/window table rendered. Reset returned T-state0.
- Source-name dropdown initially retained its old display label after rename. Fixed and reloaded; both options now show case.pl, and output remains5.
- `warn "note\n"; die "stop\n";`: abnormal exit35, stderr `note\nstop\n`.
- `while(1){}` with a5,000,000T budget: timeout at exactly5,000,000T. Not called normal completion.
- Final screenshot web-multiple.png captures the corrected input names, successful multiple-input output, old unit OPs and raw memory.
- Browser error/warn log was empty after these checks.
- The denied file-upload/restore action remains unperformed. No subsequent action attempted that upload by another route.

## Evidence extraction and manual pause

The first textarea extraction was truncated by the browser tool after200,000characters. The collector rejected it before creating a manifest. That partial extraction remains in build/bank/b6-browser-snapshot-truncated.txt; it was not mistaken for a complete snapshot. Reading the visible textarea in100,000-character chunks produced the full3,766,726characters; JSON parsing and envelope SHA-256 validation succeeded. The envelope digest is f483f327a6fbfeec24efe1d78a8c82e5bc6602c4f279862ca1ea51f5fdf09f4d.

Manual pause after resume stopped at5,040,756T. The 1 T-state control advanced to5,040,757T. This is arbitrary-step observation, not a claim of persistent restore at an instruction interior.
