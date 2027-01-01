# bcow 0.3.0

A Blood 0.0.30 library for independent file and directory copies on macOS and Linux.
Blood handles traversal, permissions, fallback, accounting and cleanup. A C11 shim
calls the native clone and no-replace rename operations, sets permission bits without
following links, and asks whether a process id exists.

- **Clone** files and trees: `clone_file`, `clone_tree`, `clone_tree_where`, `clone_dir_fast`, `clone_dir_with`.
- **Pool** prewarmed snapshots: `seed_slot`, `acquire_checkout`, `prune_pool`.
- **Lease** checkouts so that a crash leaves no orphans: `acquire_leased_checkout`, `reap_dead_leases`.
- **Fork** a slot, compare it, and bring its changes back: `fork`, `diff_fork`, `splice_fork`, `discard_fork`.

## Link from Blood

For a standalone package, pin a commit from GitHub, keep any existing FFI
settings, and run `blood pkg lock`. Both the consuming package and the `bcow`
dependency must grant `caps: [.Fs, .Scheduler]` (matching `bcow/package.blood`).
At call sites, `clone_file` and `probe_cow_support` need only `std.os.Libc`,
`CowSys`, and `std.sys.Fs`; operations that clone a tree also require
`std.tasks.Tasks` (provided once via `std.tasks.PoolTasks`).
Set any toolchain pin in the consuming workspace.

```blood
deps: [Dep {
    name: "bcow"
    source: .Git { url: "https://github.com/vilmerfrost/bcow.git", rev: "<40-hex-digit commit>" }
    caps: [.Fs, .Scheduler]
    allow_ffi: true
}]
ffi: Ffi {}
```

For siblings in the same Blood workspace, use these fields instead.

```blood
deps: [Dep { name: "bcow", source: .Path { path: "../bcow" }, caps: [.Fs, .Scheduler], allow_ffi: true }]
ffi: Ffi {}
```

The caller supplies the real host filesystem, libc and `CowSys` at its
program or test boundary. The filesystem layer supplies temporary names.
All file operations use real OS descriptors, even if a virtual filesystem layer
is installed.

`bcow.CowSys` is a shareable extern service. It exposes `clone_at` and
`clone_dir_at` on macOS, `reflink` on Linux, and `publish`, `chmod_at` and `pid_alive` on both.
`clone_tree` and `clone_dir_fast` also need `std.tasks.Tasks` for the walker.
Use your existing provider or supply `std.tasks.PoolTasks` once as shown below.

```blood
namespace demo

pub fn main() fails { bcow.CowError } {
    provide { std.sys.Host, std.os.Libc, bcow.CowSys, std.tasks.PoolTasks } {
        let result = bcow.clone_tree("source", "snapshot", [".git", ".env"], true)?
        std.sys.Stdio.eprintln("cloned=${result.files_cloned_cow} copied=${result.files_copied_fallback}")
    }
}
```

## API

All types and functions are in the `bcow` namespace.

```blood
pub fn clone_file(src: str, dst: str, allow_fallback: bool) -> CloneMode
    needs { std.os.Libc, CowSys, std.sys.Fs } fails { CowError }

pub fn clone_tree(src_dir: str, dst_dir: str, skip_names: Vec<str>, allow_fallback: bool) -> CloneResult
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn clone_tree_where(src_dir: str, dst_dir: str, allow_fallback: bool,
    keep: (str, bool) -> bool) -> CloneResult
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn clone_dir_fast(src_dir: str, dst_dir: str, allow_fallback: bool) -> DirClone
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn clone_dir_with(src_dir: str, dst_dir: str, links: SymlinkPolicy, allow_fallback: bool) -> DirClone
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn probe_cow_support(dir: str) -> bool needs { std.os.Libc, CowSys, std.sys.Fs }

pub fn seed_slot(spec: PoolSpec, source_dir: str, fingerprint: str, now_ms: u64) -> PoolSlot
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn acquire_checkout(spec: PoolSpec, fingerprint: str, dest_dir: str,
    fallback_source_dir: str, now_ms: u64) -> AcquireReceipt
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn clone_cache_isolated(src_cache_dir: str, dest_cache_dir: str) -> AcquireReceipt
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn prune_pool(spec: PoolSpec, now_ms: u64) -> PoolStats
    needs { std.os.Libc, std.sys.Fs } fails { CowError }

pub fn inspect_pool(spec: PoolSpec, now_ms: u64) -> PoolStats
    needs { std.os.Libc } fails { CowError }

pub fn lease_checkout(dir: str, now_ms: u64) -> CheckoutLease
    needs { std.os.Libc, std.sys.Fs } fails { CowError }

pub fn acquire_leased_checkout(spec: PoolSpec, fingerprint: str, dest_dir: str,
    fallback_source_dir: str, now_ms: u64) -> LeasedCheckout
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn CheckoutLease.renew(mut lease: CheckoutLease, now_ms: u64) needs { std.os.Libc } fails { CowError }
pub fn CheckoutLease.detach(move lease: CheckoutLease) needs { std.os.Libc } fails { CowError }
pub fn CheckoutLease.release(move lease: CheckoutLease)
    needs { std.os.Libc, CowSys, std.sys.Fs } fails { CowError }

pub fn reap_dead_leases(dir: str, now_ms: u64, max_age_ms: u64) -> ReapStats
    needs { std.os.Libc, CowSys, std.sys.Fs } fails { CowError }

pub fn fork(base_slot: PoolSlot, dest: str) -> AcquireReceipt
    needs { std.os.Libc, CowSys, std.sys.Fs, std.tasks.Tasks } fails { CowError }

pub fn diff_fork(base_slot: PoolSlot, fork_dir: str) -> ForkDelta
    needs { std.os.Libc } fails { CowError }

pub fn splice_fork(base_slot: PoolSlot, fork_dir: str, target_dir: str, check_conflicts: bool) -> SpliceReceipt
    needs { std.os.Libc, CowSys, std.sys.Fs } fails { ForkError }

pub fn discard_fork(fork_dir: str) needs { std.os.Libc, CowSys, std.sys.Fs } fails { CowError }
```

- `CloneMode.NativeCow` requires a successful `fclonefileat` with `CLONE_NOFOLLOW`
  on macOS or `FICLONE` on Linux. Both use a checked, open regular file.
- With fallback disabled, an unsupported clone raises `CowError.Unsupported`.
  Enabling fallback allows `CloneMode.ByteCopy` on unsupported operations,
  cross-device clones and missing clone syscalls. Linux also treats `EINVAL`
  and `ENOTTY` from the ioctl as unsupported. Permission and storage failures
  propagate. A byte copy streams through a 64 KiB buffer to an exclusive sibling
  file, closes it, then publishes it with no-replace rename. On systems without
  that rename operation, a hard link publishes the completed temporary file.
- `probe_cow_support` writes a small file in the given directory, requires a
  strict clone and removes both files. Failure, including failed cleanup, returns
  `false`. A successful local probe cannot predict a cross-volume clone.
- Other errors are `NotFound`, `AlreadyExists`, `Symlink`, `InvalidPath` and
  `Io { code: i32 }` for the underlying errno. An existing destination link
  can report `AlreadyExists`. A link in a parent path reports `Symlink` on both
  platforms. That includes `/tmp` and `/var` on macOS.

## Choosing a directory operation

Use `clone_tree` for filtering, per-file counts, or any tree that needs
screening. Even an empty skip list keeps these checks.

Use `clone_tree_where` to decide per entry. It calls `keep(rel_path, is_dir)` once
for each regular file and directory, in name order within a directory, files first.
A refused directory is never opened and counts as one skip. This is the place to
apply a path policy such as `bsafe.fence`:

```blood
bcow.clone_tree_where(source, snapshot, true) { rel, is_dir => is_dir || fence.is_allowed(rel) }?
```

Use `clone_dir_fast` only for a trusted, immutable tree whose entire contents
you want. It leaves out symbolic links, special files and names outside UTF-8 on
both platforms. On macOS it lists the source first. If the walker would keep every
entry, it tries one `clonefileat` call relative to the open source and destination
parent. Otherwise the walker runs. `DirClone.Native` means that the native call
succeeded, and there are no per-entry counts. `clone_dir_with` takes the link policy
as an argument. `SymlinkPolicy.Preserve` recreates each link with the same target
text, without following it, and keeps the native call for trees with links. [Apple describes directory cloning](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/man/man2/clonefile.2)
as cloning each entry and discourages it for general use. Kernel work can
grow with tree size.

Linux uses the same walker as `clone_tree`. On macOS, a native `EEXIST`
immediately raises `AlreadyExists`. A clone across volumes with fallback disabled
raises `Unsupported` before the walker can create the destination. With
fallback enabled, a cross-volume clone uses the walker. An unsupported or
missing directory syscall also selects the walker with the same open directories.
`DirClone.Walked(result)` carries the usual `CloneResult`. In either API,
`allow_fallback` controls byte copies. Set it to `false` to require native
clones for every file even if the directory operation is unavailable.

## Tree and path rules

Use physical paths with existing parents and a new destination name without
a trailing slash. Directory components are opened one at a time without
following symbolic links. On macOS, use the physical temporary directory
instead of a symlink alias. Paths may be absolute or relative. Callers must
choose trusted roots and destination parents. The API accepts parent components
and does not confine arbitrary caller paths to a sandbox.

The walker builds one set of exclusions per call. Skip rules match
an exact basename at any depth or an exact slash-separated path relative to
the source root. No glob expansion occurs. Symlinks, special files and names
outside UTF-8 count as skipped. A skipped directory counts once.

For `DT_REG`, the walker goes directly to a no-follow open and verifies the
open file with `fstat`. Other types, including `DT_UNKNOWN`, get a no-follow
`fstatat` first. The walker sorts file names in each directory, clones them
with `std.tasks.par_map` and checks results in name order. It then visits
subdirectories in name order and restores directory permissions. Workers
can complete other files before the first error is reported. Each hard-linked
source name gets an independent destination file.

`CloneResult` contains six `u64` fields and `fallback_errno`. `files_cloned_cow` and
`files_copied_fallback` count successful files by mode. `dirs_created` includes
the destination root. `bytes_logical` adds source file lengths. `skipped`
counts excluded entries. `symlinks_preserved` counts links that `clone_dir_with`
recreated. `fallback_errno` is the errno that forced the first byte copy, or `.None`
if no file was copied by bytes. Regular permission bits, including executable bits,
are preserved. The portable contract excludes ownership, ACLs, timestamps,
extended attributes and special mode bits.

The destination tree must be outside the source. Existing destinations are
never replaced. A tree clone that fails removes everything it created, including
read-only directories. Cleanup checks the device and inode of the directory that the
clone made. If another process moved that directory away and put a different one at the
destination, the replacement stays, and so does the partial tree at its new place.
Apart from that, only a crash can leave a partial destination. If the cleanup finds the
replacement only after its own rename, the `.bcow-held-*` rule for leases below applies.
Each new directory starts under a private name `.bcow-stage-<pid>-<nonce>` beside its final
name. It moves to the final name only when it is open and its identity is checked. That move
never replaces anything, so an entry that takes the final name first stays as it is, and the
clone fails with `AlreadyExists`. New directories get full access for their owner while the
walker fills them, so a umask that takes permissions from the owner does no harm.
Filesystems without a no-replace rename reserve the final name with an empty directory.
There, a umask that takes read permission makes the clone fail with `Io { code: EACCES }`,
and that empty directory can stay. A crash can leave an empty `.bcow-stage-*` directory.
Use a stable source when you need a consistent snapshot across files.

## Prewarmed CoW pool and isolated cache helpers

The pool helpers in `src/pool.blood` accept caller-supplied `now_ms: u64`
timestamps and keep package `caps: [.Fs, .Scheduler]` unchanged (no `.Clock`,
`.Env`, or `.Process` capabilities).

- `PoolSpec { pool_root, cache_key, max_entries, ttl_ms }` scopes slots under
  `<pool_root>/<cache_key>/`. `cache_key` and `slot_id` reject empty strings,
  `.` / `..`, `/`, `\`, NUL, and control characters with `CowError.InvalidPath`.
  `fingerprint` must be non-empty, `<= 4096` bytes, and free of NUL/CR/LF.
  `pool_root` and its ancestors are traversed no-follow before creating any
  directories so symlinked pool roots fail with `CowError.Symlink`.
- `seed_slot(spec, source_dir, fingerprint, now_ms)` screens `source_dir` into
  a timestamped `.stage-<created_ms>-<pid>-<nonce>` directory via `clone_tree`,
  writes an atomic, durable `.bcow-slot.meta` manifest with a BLAKE3
  `integrity_tag`, syncs the staging directory, and publishes the slot
  atomically via `CowSys.publish`.
- `acquire_checkout(spec, fingerprint, dest_dir, fallback_source_dir, now_ms)`
  selects the newest verified, non-expired slot matching `(cache_key, fingerprint)`
  (`now_ms - created_ms <= ttl_ms`). Published slots are reusable immutable
  snapshots: multiple callers and parallel workers may acquire from the same
  pool slot concurrently, and each checkout receives an independent isolated
  tree. Every checkout is staged beside `dest_dir`, verified across all regular
  files (actual file count matching the slot manifest, `dst.file_id() != src.file_id()`,
  `dst.nlink <= 1`, and source slot still intact), and atomically published into
  `dest_dir`. If a pool slot disappears or is pruned mid-clone, staging is
  cleaned up and `acquire_checkout` falls back cleanly to `fallback_source_dir`
  (`hit_pool: false`). Existing non-empty directories, files, and symlinks at
  `dest_dir` fail with `CowError.AlreadyExists` untouched; existing empty
  directories are atomically replaced without leaving partial files on failure.
- One destination has one winner. Any number of threads or processes may race for
  the same `dest_dir` with `acquire_checkout`, `clone_cache_isolated` and `fork`.
  One publishes, the others fail with `CowError.AlreadyExists` and remove their
  staging directory. Only the very directory that was empty before the call can be
  replaced. A published checkout without any entries carries a marker in the
  sub-second part of its modification time, so nobody takes it for a free empty
  directory until its owner changes it.
- `AcquireReceipt.method` is the typed `CowMethod { Clonefile, Ficlone, ByteCopy }`.
  `cow_method` stays as its text form (`clonefile`, `ficlone`, `copy`). Older receipt
  JSON without `method` still decodes, and `method` then follows `cow_method`.
  `fallback_errno` is the errno that forced the first byte copy, for example
  `EXDEV` across volumes or `EOPNOTSUPP` on a filesystem without reflinks.
- `clone_cache_isolated(src_cache_dir, dest_cache_dir)` stages a clone of a
  build cache or virtual environment tree via `clone_tree` (breaking hardlinks
  and skipping symlinks), verifies runtime write isolation across every cloned
  file (`dst.file_id() != src.file_id()` and `dst.nlink <= 1`), and publishes
  it atomically into `dest_cache_dir`.
- `inspect_pool(spec, now_ms)` reads slot counts without modifying disk.
- `prune_pool(spec, now_ms)` only ever touches `slot-*` entries and genuinely
  stale `.stage-*` leftovers (`now_ms > stage_ms + ttl_ms`, or unparseable; when
  `ttl_ms == 0`, active stages within a 5000 ms grace window are preserved).
  Unrelated files and directories inside `<pool_root>/<cache_key>/` are never
  modified or removed. Pruned entries are atomically renamed to a private
  `.trash-*` name before recursive removal so concurrent readers never observe
  a partially deleted slot.

## Crash-safe checkout leases

A lease marks a checkout as in use by one process. The mark is a file
`.bcow-lease.<pid>.<epoch_ms>` in the root of the checkout.

```blood
let got = bcow.acquire_leased_checkout(spec, "deps-v1", "work/job-1", "repo", now_ms)?
// ... use work/job-1 ...
bcow.CheckoutLease.release(move got.lease)?
let swept = bcow.reap_dead_leases("work", now_ms, 3600000)?
```

- `acquire_leased_checkout` writes the marker before the checkout appears, so a
  crash cannot leave a checkout without one. `lease_checkout` leases a directory
  that exists already, such as a fork. A second lease fails with `AlreadyExists`.
- `release` renames the checkout to a private trash name, which takes it away in
  one step, and then removes it. `detach` keeps the checkout and ends the lease.
  `renew` moves the timestamp. All three fail with `NotFound` if the lease is gone,
  and so does a `renew` to the same timestamp.
- A lease fits one directory only. `CheckoutLease` records the device and inode of the
  checkout and a random `lease_id` that is also inside the marker. An old lease cannot
  renew, detach or remove a later checkout at the same path, even if process id and
  timestamp are the same.
- Removal checks the identity again after the rename. If another process swapped in a
  different directory in between, that directory goes back to its path and the call
  fails with `NotFound`. If the path is taken again by then, nothing is replaced or
  deleted: the call fails with `AlreadyExists`, and the directory stays beside the path
  as `.bcow-held-<pid>-<nonce>`. The reaper never removes a directory with that name, even
  if it carries a dead or expired lease, so look inside and remove or rename it yourself.
  A crash at that moment can leave one too.
- `reap_dead_leases(dir, now_ms, max_age_ms)` looks at the directories directly
  below `dir`. It removes a leased checkout if its process is gone or its lease is
  older than `max_age_ms`, even if that process still runs. Renew long jobs, or pass
  `std.u64.MAX` to ignore age. It also removes `.bcow-acq-*`, `.bcow-stage-*` and
  `.bcow-trash-*` directories of dead processes. Files and links with such names stay, and so do
  directories without a valid lease. It skips `.bcow-held-*` and does not count them.
  Several reapers can run at once. A checkout that another one removes first is not
  counted and is not an error. A dead or expired checkout that someone else has locked,
  such as another reaper or a `renew`, stays for a later pass and is not counted either.
  `live` counts only leases whose process runs and whose age is within the limit.
- The marker holds the inode of its directory and the `lease_id`. A copy of a leased
  checkout is therefore not leased, and pool slots and cache clones leave markers out.
- Process ids mean something only inside one PID namespace. Do not run the reaper
  on a directory that containers with separate namespaces share.

## Forks: try changes, then bring them back

`fork` gives an isolated copy of a pool slot. `splice_fork` applies what changed
there to another tree that came from the same slot.

```blood
let slot = bcow.seed_slot(spec, "repo", "base-v1", now_ms)?
let _ = bcow.fork(slot, "attempt")?
// ... let an agent or a build edit attempt/ ...
let delta = bcow.diff_fork(slot, "attempt")?
let done = bcow.splice_fork(slot, "attempt", "repo", true)?
bcow.discard_fork("attempt")?
```

- `fork(base_slot, dest)` checks the slot against its manifest, clones it under the
  `acquire_checkout` rules and writes a fork manifest `.bcow-fork.<hash>` beside
  `dest`. The same random 128-bit `fork_id` is in the manifest and in the regular file
  `.bcow-fork-id` in the root of the fork. Leave that file alone. Slot age does not
  matter. A missing slot fails with `NotFound`. The time grows with the number of files.
  On an Apple silicon Mac with APFS, the best of 20 release-build runs took 1.6 ms for
  26 files and 2.7 ms for 100. That was measured before forks had an id file.
  Filesystems without reflinks copy bytes and take longer.
- `diff_fork` returns `added`, `modified` and `deleted` entries with kind, size, mode
  and modification time, parents before children. The manifest proves most files
  untouched by inode, size, modification time and change time. Every other file of
  equal size is compared byte by byte, so an edit that restores the old size and time is
  found too. Permission bits count as changes. Times, ownership and lease markers do not.
  Neither does `.bcow-fork-id`. Only a regular file in the root of the fork counts as a
  lease marker or a fork id. Directories and nested entries with such a name are ordinary
  content. Pool slots, fallback checkouts and cache clones leave a root file
  `.bcow-fork-id` out, as they do with lease markers. `clone_tree` copies it like any file.
  If the root of a slot has another entry of that name, `fork` fails with `Unsupported`.
- `splice_fork(.., check_conflicts: true)` first compares every path in the delta with
  the slot. If the target differs anywhere, it fails with `ForkError.Conflict { paths }`
  and changes nothing. Changes to paths that the fork did not touch never conflict.
  With `false`, the fork wins over changed files. Entries that the slot never had are
  kept (`dirs_retained`). A link in a parent path still fails: with `Conflict` for an
  added or changed entry, and with `Cow { error: Symlink }` for a deleted one. A file in
  place of a parent directory fails with `Conflict`. An entry that is already gone is fine.
- A rename that changes only the case of a name (`item` to `Item`) is no conflict on a
  filesystem that ignores case, such as the default APFS. The old entry moves into the
  private stage before the new name appears.
- Names are compared letter for letter with the directory listing, on every filesystem.
  If the target renamed `item` to `Item`, or a directory above it, a checked splice that
  touches `item` fails with `Conflict` and deletes nothing. Without checks, the fork wins,
  a replaced file keeps the target's spelling, and an undo restores that spelling. If
  several hard links make the spelling ambiguous, the splice fails with `Conflict`.
- Each file changes in one atomic rename, and any failure undoes the earlier steps.
  The splice as a whole is not one atomic step for a reader, and it does not sync to
  stable storage. Keep the fork quiet during a splice, and do not write to the same
  target files at the same moment. If the process is killed or the undo itself fails
  (`RollbackIncomplete`), the replaced files are in `.bcow-splice-*` in the target.
- New directories in the target are usable by their owner during the splice, whatever the
  umask says, and get the mode from the fork at the end. A parent directory that the target
  lost comes back with mode `0755` minus the umask, but the owner always keeps full access.
- Links that the fork added are recreated verbatim. Sockets, pipes, devices and names
  outside UTF-8 count as `unsupported`, and `splice_fork` refuses such a fork.
- `discard_fork` renames the fork away in one step and then removes it, including
  read-only and unreadable directories. It refuses any directory without a matching
  fork manifest with `InvalidPath`, so it cannot remove a project by mistake.
- A manifest can outlive its fork, and filesystems such as ext4 give a free inode number
  to the next directory. So device and inode are not enough. After the rename,
  `discard_fork` also needs `.bcow-fork-id` to be a regular file with one link that holds
  exactly the `fork_id` from the manifest. Otherwise the directory goes back to its path
  and the call fails with `NotFound`. The `.bcow-held-*` rule for leases applies here too.
- A fork made by an earlier build has no `fork_id`. `discard_fork` refuses it with
  `InvalidPath`. Remove such a fork and its `.bcow-fork.<hash>` file yourself.

## Verify

Run these commands from the package root with Blood 0.0.30 and a C11 compiler.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -fsyntax-only src/cow_shim.c
blood check && blood lint
BLOOD_NO_VERDICT_CACHE=1 blood test --show-output
BLOOD_NO_VERDICT_CACHE=1 blood test --release --show-output
bsynth scan --repo . --json
blint check --repo . --pack blood --json
blint check --repo . --pack docs --json
```

The macOS tests require an APFS temporary directory and exercise copying from
the system volume to the data volume, including `/usr/share/dict`. Linux tests
probe for reflinks and exercise cross-device fallback when `/dev/shm` is on
a separate filesystem. Both suites verify in-place writes, repeated filters,
parallel failure order and a 256-file nested tree. Seeded property tests compare
`diff_fork` and `splice_fork` with plain snapshots of random edits, and race tests
check that every contested destination has one winner. `src/fork_id_tests.blood` replaces
removed forks by other directories and also gives them the old inode number. Run it on ext4
too, where the kernel recycles inode numbers by itself. It clones, forks and splices under
hostile umasks as well, which is why `package.blood` lists the symbol `umask`. The library
never calls it.

MIT licensed.
