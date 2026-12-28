# bcow 0.1.0

A Blood 0.0.25 library for independent file and directory copies on macOS and Linux.
Blood handles traversal, permissions, fallback, accounting and cleanup. A C11 shim
calls the native clone and no-replace rename operations.

## Link from Blood

For a standalone package, use a local Git clone and pin its full commit ID.
Replace the URL and revision below, keep any existing FFI settings and run
`blood pkg lock`. Both the library and the dependency must allow `.Fs`.
If the consuming package limits its own capabilities, include `.Fs` there too.

```blood
deps: [Dep {
    name: "bcow"
    source: .Git { url: "file:///path/to/bcow", rev: "<40-hex-digit commit>" }
    caps: [.Fs]
    allow_ffi: true
}]
ffi: Ffi {}
```

For siblings in the same Blood workspace, use these fields instead.

```blood
deps: [Dep { name: "bcow", source: .Path { path: "../bcow" }, caps: [.Fs], allow_ffi: true }]
ffi: Ffi {}
```

The caller supplies the real host filesystem, libc and the clone service at
its program or test boundary. The filesystem layer supplies temporary names.
All file operations use real OS descriptors, even if a virtual filesystem layer
is installed.

```blood
namespace demo

pub fn main() fails { bcow.CowError } {
    provide { std.sys.Host, std.os.Libc, bcow.CowSys } {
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
    needs { std.os.Libc, CowSys, std.sys.Fs } fails { CowError }

pub fn probe_cow_support(dir: str) -> bool needs { std.os.Libc, CowSys, std.sys.Fs }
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

## Tree and path rules

Use physical paths with existing parents and a new destination name without
a trailing slash. Directory components are opened one at a time without
following symbolic links. On macOS, use the physical temporary directory
instead of a symlink alias. Paths may be absolute or relative. Callers must
choose trusted roots and destination parents. The API accepts parent components
and does not confine arbitrary caller paths to a sandbox.

Directory traversal checks each child with no-follow metadata. Skip rules match
an exact basename at any depth or an exact slash-separated path relative to
the source root. No glob expansion occurs. Symlinks, special files and names
outside UTF-8 count as skipped. A skipped directory counts once.

`CloneResult` contains five `u64` fields. `files_cloned_cow` and
`files_copied_fallback` count successful files by mode. `dirs_created` includes
the destination root. `bytes_logical` adds source file lengths. `skipped`
counts excluded entries. Regular permission bits, including executable bits,
are preserved. The portable contract excludes ownership, ACLs, timestamps,
extended attributes and special mode bits.

The destination tree must be outside the source. Existing destinations are
never replaced. A tree failure can leave completed files and directories.
Use a stable source when you need a consistent snapshot across files.

## Verify

Run these commands from the package root with Blood 0.0.25 and a C11 compiler.

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -fsyntax-only src/cow_shim.c
blood check && blood lint && blood test --show-output
bsynth scan --repo . --json
```

The macOS tests require an APFS temporary directory and exercise copying from
the system volume to the data volume. Linux tests use the filesystem probe to
check strict refusal and fallback on filesystems without reflinks.

MIT licensed.
