# lf-upload — headless Littlefoot uploader for ROLI BLOCKS

A small macOS command-line tool that compiles a `.littlefoot` file and uploads
it to a connected Block, **without ROLI Dashboard**. With `--save` the program
is burned to the Block's flash, so it keeps running with no host attached — the
"Dashboard isn't installed / doesn't work anymore" insurance policy.

It's built on the open-source [BLOCKS SDK](https://github.com/WeAreROLI/BLOCKS-SDK)
(`roli_blocks_basics`) — the same `Block::setProgram()` machinery Dashboard uses
internally — wrapped in ~200 lines (`lf-upload.cpp` + `main.mm`).

## Usage

```sh
lf-upload ../impsy-8dim-quad-pads.littlefoot          # compile + upload (temporary)
lf-upload ../impsy-8dim-quad-pads.littlefoot --save   # ...and persist to flash
lf-upload --reset                                     # factory-reset the block
```

Options:

| Flag | Meaning |
|------|---------|
| `--save` | `saveProgramAsDefault()` — persist to flash, survives power-cycle |
| `--block N` | target block index in the topology (default `0` = master) |
| `--no-metadata-vars` | skip the metadata→globals injection (see below) |
| `--reset` | factory-reset instead of uploading |

Exit codes: `0` success, `1` upload/compile error, `2` no block found, `64` bad args.

## Building

Requires the Xcode command-line tools (`clang++`, `xcodebuild`) and `git`.

```sh
cd cli
make            # clones the BLOCKS SDK into extern/, builds its static lib, then lf-upload
```

`make` clones `extern/BLOCKS-SDK` (with submodules), builds `libBLOCKS-SDK.a`
via the SDK's bundled Xcode project, then links `lf-upload`. `make clean` removes
build artifacts; `make distclean` also removes the cloned SDK. `extern/` and
build output are git-ignored.

## How metadata variables are handled

Littlefoot's `/* <metadata><variables> … </variables></metadata> */` block is a
**Dashboard convention** — the SDK's Littlefoot compiler does *not* parse it.
Dashboard turns each `<variable>` into a global declaration and prepends it
before compiling. Scripts in this repo (and ROLI's own factory scripts) rely on
this: they reference `inputBaseCC`, `channel`, `enableFeedback`, etc. in code but
declare them only in metadata.

So `lf-upload` replicates that step (`injectMetadataGlobals()`): it parses the
metadata block and prepends `int inputBaseCC = 13;`, `bool enableFeedback = true;`,
`int touchColour = 0xFFFF3030;` and so on, using each variable's default `value`.
Pass `--no-metadata-vars` to disable this (e.g. for a script that declares its
own globals in code, which would otherwise be a redefinition).

This means the uploaded patch uses the **metadata default values** — there's no
interactive editor to change them. To use different values headlessly, edit the
`value=` attributes in the `.littlefoot` file (or the globals in code) and
re-upload.

## Status / caveats

- **Builds and runs on macOS 26 / Xcode 26.5 (Apple Silicon).** Verified here:
  `make` builds the SDK static lib and links `lf-upload`; the binary
  initialises JUCE, runs the topology source, and reports cleanly when no Block
  is connected.
- **The actual upload is NOT hardware-tested** (no Block was attached). The
  discovery → `setProgram` → `saveProgramAsDefault` path is written against the
  real SDK API but has not pushed bytes to a device. Treat the first real upload
  as the remaining unknown.
- **Two fixes the Makefile applies automatically** (noted in case they bite a
  future SDK revision):
  - The 2017 Mac Xcode project references the blocks module under its old name
    `juce_blocks_basics`; the submodule now checks out as `roli_blocks_basics`,
    so the Makefile adds a `juce_blocks_basics -> roli_blocks_basics` symlink
    after cloning.
  - BLOCKS types (`Block`, `PhysicalTopologySource`, `TopologySource`) moved
    into the `roli::` namespace since the old `juce::`-namespaced examples.
- **Upload completion is timed, not confirmed.** `setProgram()` compiles
  synchronously (so compile errors *are* reported), but the bytecode transfer is
  async; we pump the message loop for 3 s to flush it rather than waiting on an
  explicit ack.
- **Block selection** uses topology index `0` as "master"; with multiple blocks
  connected, use `--block N`.
