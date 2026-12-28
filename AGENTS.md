# bcow development

## Rule #1 — run `blood guide` first

Before editing Blood or FFI code, run `blood guide`, `blood guide ffi`,
`blood guide std`, `blood guide packages` and `blood guide list`. Inspect the
affected symbols with `blood show` and check `blood map --hotspots`.

Use Blood 0.0.25 for all logic and tests. Restrict C11 to missing syscall
bindings. Keep each function at or below 450 lines. Supply `std.sys.Host`
only in test blocks in this library. Keep the public effect rows explicit.

Preserve no-follow traversal, exclusive publication and strict native mode.
Update the README and relevant tests with every behavior or API change.
Keep local paths, private names and credentials out of tracked files.
Run the verification commands in README.md directly. Require zero lint
findings and zero scan hazards. Check the native counters on APFS.
