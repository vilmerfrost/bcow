# bcow 0.3.0

A Blood 0.0.28 library for independent file and directory copies on macOS and Linux.
Blood handles traversal, permissions, fallback, accounting and cleanup. A C11 shim
calls the native clone and no-replace rename operations.

## Link from Blood

For a standalone package, pin a commit from GitHub, keep any existing FFI
settings, and run `blood pkg lock`. Both the consuming package and the `bcow`
dependency must grant `caps: [.Fs, .Scheduler]` (matching `bcow/package.blood`).
At call sites, `clone_file` and `probe_cow_support` need only `std.os.Libc`,
`CowSys`, and `std.sys.Fs`; tree and pool operations also require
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
`clone_dir_at` on macOS, `reflink` on Linux, and `publish` on both.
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

pub fn clone_dir_fast(src_dir: str, dst_dir: str, allow_fallback: bool) -> DirClone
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
  can report `AlreadyExists`. A link in a parent path can report `InvalidPath`.

## Choosing a directory operation

Use `clone_tree` for filtering, per-file counts, or any tree that needs
screening. Even an empty skip list keeps these checks.

Use `clone_dir_fast` only for a trusted, immutable tree whose entire contents
you want. Prefer regular files and directories only. The native operation
can retain symlinks and other entries the walker would skip. On macOS it
tries one `clonefileat` call relative to the open source and destination
parent. `DirClone.Native` means that call succeeded. There is no user-space
walk or per-entry count. [Apple describes directory cloning](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/man/man2/clonefile.2)
as cloning each entry and discourages it for general use. Kernel work can
grow with tree size.

Linux uses the same walker as `clone_tree`. On macOS, a native `EEXIST`
immediately raises `AlreadyExists`. A native `EXDEV` with fallback disabled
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

`CloneResult` contains five `u64` fields. `files_cloned_cow` and
`files_copied_fallback` count successful files by mode. `dirs_created` includes
the destination root. `bytes_logical` adds source file lengths. `skipped`
counts excluded entries. Regular permission bits, including executable bits,
are preserved. The portable contract excludes ownership, ACLs, timestamps,
extended attributes and special mode bits.

The destination tree must be outside the source. Existing destinations are
never replaced. A tree failure can leave completed files and directories.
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

## Verify

Run these commands from the package root with Blood 0.0.28 and a C11 compiler.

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
parallel failure order and a 256-file nested tree.

MIT licensed.
