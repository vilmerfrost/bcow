# bcow development

## Rule #1 — run `blood guide` first

Before editing Blood or FFI code, run `blood guide`, `blood guide ffi`,
`blood guide std`, `blood guide packages` and `blood guide list`. Inspect the
affected symbols with `blood show` and check `blood map --hotspots`.

Use Blood 0.0.28 for all logic and tests. Restrict C11 to missing syscall
bindings. Keep each function at or below 450 lines. Supply `std.sys.Host`
only in test blocks in this library. Keep the public effect rows explicit.

Preserve no-follow traversal, exclusive publication and strict native mode.
Keep `CowSys` a public shareable extern service. Consuming packages declare
`caps: [.Fs, .Scheduler]` on both the package and the `bcow` `Dep` (matching
`package.blood`); at call sites, `clone_file` and `probe_cow_support` do not
require `std.tasks.Tasks`, while `clone_tree`, `clone_dir_fast`, `seed_slot`,
`acquire_checkout`, and `clone_cache_isolated` require `std.tasks.Tasks`.
Provide a scheduler once at the program or test boundary. Return native `EEXIST`
and reject strict `EXDEV` before walking. Normalize macOS `EOPNOTSUPP` to
`ENOTSUP` for clones and publication. Keep `<stdio.h>` in the macOS branch.
Keep `clone_dir_fast` opt-in for trusted, immutable trees. Never
select it from `clone_tree`, even when the exclusion set is empty.
Keep the open-file type check for `DT_REG` and fold parallel results in
sorted name order. Keep `caps: [.Fs, .Scheduler]` strict in `package.blood`:
pool helpers in `src/pool.blood` accept caller-supplied `now_ms: u64`
timestamps rather than requiring `.Clock`, `.Env`, or `.Process`.
Keep `.bcow-slot.meta` writes durable with BLAKE3 `integrity_tag` validation,
reject traversal in `cache_key`, `slot_id`, and directory paths, refuse
existing non-empty `dest_dir` targets, and verify cross-checkout write
isolation (`file_id` and `nlink <= 1`).
Check APFS and Linux with the README commands.
Update the README and relevant tests with every behavior or API change.
Keep local paths, private names and credentials out of tracked files.
Run the verification commands in README.md directly. Require zero lint
findings (`blood lint`, `blint --pack blood`, `blint --pack docs`) and zero
scan hazards (`bsynth`). Check the native counters on APFS.
