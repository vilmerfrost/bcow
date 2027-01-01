# bcow

Rule #1 — run `blood guide` first, then `blood guide ffi` before editing the
library or its C11 syscall bindings. Follow AGENTS.md for the full Blood
0.0.30 workflow, effect boundaries and documentation requirements. Keep
`clone_dir_fast` separate from the filtered parallel walker. Run the
README.md checks on macOS and Linux. Verify the native directory result,
independent writes, strict fallback and deterministic error order.

Keep `CowSys` a public shareable extern service and preserve
`caps: [.Fs, .Scheduler]` in `package.blood` (and in consumer `Dep` snippets).
`clone_file` and `probe_cow_support` do not require `std.tasks.Tasks` at call
sites; supply `std.tasks.Tasks` separately for `clone_tree`, `clone_tree_where`,
`clone_dir_fast`, `clone_dir_with`, `seed_slot`, `acquire_checkout`,
`acquire_leased_checkout`, `fork`, and `clone_cache_isolated`.
Pool helpers accept caller-supplied `now_ms: u64` timestamps, publish slots
atomically with BLAKE3-verified `.bcow-slot.meta` manifests, reject unsafe
keys and non-empty destinations, and verify cross-checkout write isolation.
Check that native `EEXIST` and strict `EXDEV` stop before the walker can
create a destination. Leases live in `src/lease.blood`, forks and diffs in
`src/fork.blood`, and splices in `src/splice.blood`. A fork carries its random id in
`.bcow-fork-id`, and `discard_fork` must check it before any removal. New directories
become visible only through `make_private_dir` or `make_dir`, open and checked. Keep
`CowError` closed, one winner per destination, and equal link results on macOS
and Linux (see AGENTS.md).
