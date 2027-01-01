# bcow development

## Rule #1 — run `blood guide` first

Before editing Blood or FFI code, run `blood guide`, `blood guide ffi`,
`blood guide std`, `blood guide packages` and `blood guide list`. Inspect the
affected symbols with `blood show` and check `blood map --hotspots`.

Use Blood 0.0.30 for all logic and tests. Restrict C11 to missing syscall
bindings. Keep each function at or below 450 lines. Supply `std.sys.Host`
only in test blocks in this library. Keep the public effect rows explicit.

Preserve no-follow traversal, exclusive publication and strict native mode.
Keep `CowSys` a public shareable extern service. Consuming packages declare
`caps: [.Fs, .Scheduler]` on both the package and the `bcow` `Dep` (matching
`package.blood`); at call sites, `clone_file` and `probe_cow_support` do not
require `std.tasks.Tasks`, while `clone_tree`, `clone_dir_fast`, `seed_slot`,
`clone_tree_where`, `clone_dir_with`, `acquire_checkout`, `acquire_leased_checkout`,
`fork` and `clone_cache_isolated` require `std.tasks.Tasks`.
Provide a scheduler once at the program or test boundary. Return native `EEXIST`
and reject strict `EXDEV` before walking. Normalize macOS `EOPNOTSUPP` to
`ENOTSUP` for clones and publication. Keep `<stdio.h>` in the macOS branch.
Keep `clone_dir_fast` opt-in for trusted, immutable trees. Never
select it from `clone_tree`, even when the exclusion set is empty.
Use the native directory call only when `walker_keeps_all` says that the walker
would keep every entry, so macOS and Linux give the same tree. Never scrub links
after a native clone: `bsap` reads `DirClone.Native` as "all links are there".
List a borrowed `DirFd` through `reopen`, because a second pass over one descriptor
finds nothing. Remove the partial destination when a walk fails, but only through
`drop_partial` with the identity of the directory that the walk made.
Do not add variants to `CowError`; downstream code matches it exhaustively. Put new
failures in their own type, as `ForkError` does.
Publish checkouts only through `publish_staged_dir`. It gives each destination one
winner and may replace only the empty directory pinned by `check_dest_available`.
Treat a fork file as untouched only on a full manifest row. Compare bytes otherwise.
A directory is a fork only if its root file `.bcow-fork-id` holds the `fork_id` of the
manifest. Device and inode never prove it, because ext4 recycles inode numbers and nobody
keeps a fork open. Remove forks only through `trash_fork`, which checks the id under the
`.bcow-held-*` name. Hide that file only as a regular file in the root (`is_own_marker`).
Create directories that bcow fills through `make_private_dir` or `make_dir`, which survive any
umask. Both open and check the directory under `.bcow-stage-*` and only then publish it with
the no-replace rename. Never `mkdir` a final name and open it afterwards, and never remove or
chmod a final name because an open failed: the entry there can be a stranger by then.
Before any lease operation, `require_lease` must match device, inode and `lease_id`.
Remove directories only through `trash_entry` with the identity that you checked. It
checks the identity again under a `.bcow-held-*` name before the entry becomes trash,
and puts a stranger back with the no-replace rename. `reap_dead_leases` must skip that
name before it looks at leftovers or leases: a held stranger can carry a ripe lease.
A lease whose lock cannot be taken is `.Contested`. Skip it, and never count it as live.
A name alone never makes an entry ours: check its kind too. Lease markers are regular
files in the root, and staging and trash entries are directories.
In a splice, a blocked parent path is an error, not a missing entry. Ask the directory
listing for the real spelling before you call an occupied name a conflict, before you
accept a path as unchanged, and before you record an undo step.
Keep the open-file type check for `DT_REG` and fold parallel results in
sorted name order. Keep `caps: [.Fs, .Scheduler]` strict in `package.blood`:
pool helpers in `src/pool.blood` accept caller-supplied `now_ms: u64`
timestamps rather than requiring `.Clock`, `.Env`, or `.Process`. Leases ask the
shim's `bcow_pid_alive` (signal 0) and never send a signal.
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
