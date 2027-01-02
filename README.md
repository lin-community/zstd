# zstd

English | [简体中文](README.zh-CN.md)

Zstandard (`libzstd`) FFI bindings and idiomatic compression/decompression wrapper for [Lin](https://github.com/linlang-dev/lin) (`>=0.22.0`), built on `core.ffi` C ABI types, `core.alloc`, `std.ffi` C-string helpers, and runtime dynamic loading via [`lin-community/dynload`](https://github.com/lin-community/dynload) (`>=0.1.5`).

---

## Features

- **Generated dynamic FFI bindings**: `src/raw.lin` is generated directly from `headers/zstd.h` using `bindgen --mode dynamic`, backed by `dynload.SafeRegistry`, `dynload.LoaderLock`, and `dynload.ResolveCandidates` (migrated in `0.1.3` along with `core.alloc`).
- **One-shot compression & decompression**: `Compress`, `CompressLevel`, `CompressString`, `CompressStringLevel`, `Decompress`, `DecompressWithLimit`, `DecompressWithCapacity`, `DecompressToString`.
- **Decode OOM budgets**: Default decompression budget is `DEFAULT_MAX_DECOMPRESS_BYTES` (256 MiB). Header-declared `Frame_Content_Size` is validated before any allocation; frames with unknown content size are decompressed via streaming with cumulative truncation, aborting with `ERR_DECOMPRESS_LIMIT` as soon as output exceeds `maxBytes` (use `DecompressWithLimit`; `maxBytes <= 0` is rejected).
- **Zero-copy List buffers**: Native compression/decompression writes directly into pre-sized `List[U8]` buffers via `WithCapacity` + `SetLen` + `fixed(slice) { unsafe slice.AsPtr() }` (never on empty slices), with no private list-layout ABI.
- **Reusable contexts**: `Compressor` (`ZSTD_CCtx`) and `Decompressor` (`ZSTD_DCtx`) with `defer`-friendly idempotent `Close()` / `Free()`, including `Decompressor.DecompressWithLimit`.
- **Safe buffer sizing & diagnostics**: Automatic buffer sizing via `ZSTD_compressBound` / `ZSTD_getFrameContentSize`, structured `ZstdError` with `ZSTD_isError` / `ZSTD_getErrorName`.
- **Flexible library discovery**: Runtime discovery with `LIN_ZSTD_LIB` environment variable override and `LoadLibraryFrom(path)`.

---

## Binding Generation

`src/raw.lin` is generated from [headers/zstd.h](headers/zstd.h) using [`bindgen`](https://github.com/lin-community/bindgen):

```bash
bindgen --mode dynamic \
  --input headers/zstd.h \
  --output src/raw.lin \
  --lib zstd \
  --libs libzstd.so.1,libzstd.1.dylib \
  --env LIN_ZSTD_LIB \
  --allow-prefix ZSTD_ \
  --strip-prefix ZSTD_ \
  --rename pascal
```

---

## Installing libzstd Shared Library

This package loads `libzstd` at runtime. If not already on your system's default library search path, install it or set `LIN_ZSTD_LIB`:

### Windows (`zstd.dll` / `libzstd.dll`)

- **MSYS2 / UCRT64**: `pacman -S mingw-w64-ucrt-x86_64-zstd`
- **vcpkg**: `vcpkg install zstd:x64-windows`
- **Explicit path**:
  ```powershell
  $env:LIN_ZSTD_LIB = "C:\path\to\libzstd.dll"
  ```

### Linux (`libzstd.so.1` / `libzstd.so`)

- **Debian / Ubuntu**:
  ```bash
  sudo apt-get update && sudo apt-get install -y libzstd1
  ```
- **Fedora / RHEL**: `sudo dnf install -y libzstd`
- **Arch Linux**: `sudo pacman -S zstd`
- **Alpine Linux**: `apk add zstd-libs`

### macOS (`libzstd.1.dylib` / `libzstd.dylib`)

```bash
brew install zstd
```

---

## Quick Start

Requires **Lin `>=0.22.0`**. Add to `lin.toml`:

```toml
[dependencies]
"lin-community/zstd" = "^0.1.6"
```

Example:

```lin
import zstd

fun Main() -> Unit ! zstd.ZstdError {
	// One-shot string compression & decompression
	let compressed = try zstd.CompressString("Hello Zstandard from Lin!")
	let restored = try zstd.DecompressToString(compressed)
	Println(restored)

	// Budgeted decompression (rejects output larger than maxBytes)
	let bounded = try zstd.DecompressWithLimit(compressed, 1024)
	Println(bounded.Len().ToString())

	// Reusable Compressor & Decompressor contexts
	let comp = try zstd.Compressor.NewWithLevel(6)
	defer { _ = comp.Close() }

	let decomp = try zstd.Decompressor.New()
	defer { _ = decomp.Close() }

	let frame = try comp.CompressString("Reusable context payload")
	let text = try decomp.DecompressToString(frame)
	Println(text)
	.Ok(.())
}
```

---

## Development & Testing

```bash
lin fmt --check .
lin check --deny-warnings .
lin test --no-cache -v .
```

- Offline unit tests (constants, error handling, candidate library path resolution, availability checks) always run without requiring `libzstd`.
- End-to-end compression/decompression tests automatically run whenever `libzstd` is available on the host (or via `LIN_ZSTD_LIB`).

## License

[Apache-2.0](LICENSE)
