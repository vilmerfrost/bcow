# bcow

Rule #1 — run `blood guide` first, then `blood guide ffi` before editing the
library or its C11 syscall bindings. Follow AGENTS.md for the full Blood
0.0.28 workflow, effect boundaries and documentation requirements. Keep
`clone_dir_fast` separate from the filtered parallel walker. Run the
README.md checks on macOS and Linux. Verify the native directory result,
independent writes, strict fallback and deterministic error order.

Keep `CowSys` a public shareable extern service. File cloning and probing
work with `.Fs` alone. Supply `std.tasks.Tasks` separately for `clone_tree`
and `clone_dir_fast`. Check that native `EEXIST` and strict `EXDEV` stop
before the walker can create a destination.
