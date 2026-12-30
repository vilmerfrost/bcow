# bcow development

## Rule #1 — run `blood guide` first

Before editing Blood or FFI code, run `blood guide`, `blood guide ffi`,
`blood guide std`, `blood guide packages` and `blood guide list`. Inspect the
affected symbols with `blood show` and check `blood map --hotspots`.

Use Blood 0.0.28 for all logic and tests. Restrict C11 to missing syscall
bindings. Keep each function at or below 450 lines. Supply `std.sys.Host`
only in test blocks in this library. Keep the public effect rows explicit.

Preserve no-follow traversal, exclusive publication and strict native mode.
Keep `CowSys` a public shareable extern service. File clones and probes
need only `.Fs` in the caller's caps. Only `clone_tree` and `clone_dir_fast`
require `std.tasks.Tasks` in the public API. Provide a scheduler once at
the program or test boundary. Return native `EEXIST` and reject strict
`EXDEV` before walking. Normalize macOS `EOPNOTSUPP` to `ENOTSUP` for
clones and publication. Keep `<stdio.h>` in the macOS branch.
Keep `clone_dir_fast` opt-in for trusted, immutable trees. Never
select it from `clone_tree`, even when the exclusion set is empty.
Keep the open-file type check for `DT_REG` and fold parallel results in
sorted name order. Check APFS and Linux with the README commands.
Update the README and relevant tests with every behavior or API change.
Keep local paths, private names and credentials out of tracked files.
Run the verification commands in README.md directly. Require zero lint
findings and zero scan hazards. Check the native counters on APFS.
