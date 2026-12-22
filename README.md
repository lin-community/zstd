# zstd

Zstandard (`libzstd`) FFI bindings and idiomatic compression/decompression wrapper for [Lin](https://github.com/linlang-dev/lin) built on `core.ffi` C ABI types plus `std.ffi` C-string helpers and runtime dynamic loading (`LoadLibraryA` on Windows, `dlopen` on Linux/macOS/Unix).

基于 `core.ffi` C ABI 类型与 `std.ffi` C 字符串辅助函数、运行时动态加载的 Lin 语言 Zstandard (`libzstd`) 绑定与惯用压缩/解压封装库（Windows 使用 `LoadLibraryA`，Linux/macOS/Unix 使用 `dlopen`）。

---

## Features / 特性

- **Generated dynamic FFI bindings / 自动生成的动态 FFI 绑定**：`src/raw.lin` is generated directly from `headers/zstd.h` using `bindgen --mode dynamic`.
- **One-shot compression & decompression / 一次性压缩与解压**：`Compress`, `CompressLevel`, `CompressString`, `CompressStringLevel`, `Decompress`, `DecompressWithLimit`, `DecompressWithCapacity`, `DecompressToString`.
- **Decode OOM budgets / 解码内存预算**：Default decompression budget is `DEFAULT_MAX_DECOMPRESS_BYTES` (256 MiB). Header-declared `Frame_Content_Size` is validated before any allocation; frames with unknown content size are decompressed via streaming with cumulative truncation, aborting with `ERR_DECOMPRESS_LIMIT` as soon as output exceeds `maxBytes` (use `DecompressWithLimit`; `maxBytes <= 0` is rejected).
- **Zero-copy List buffers / 零拷贝缓冲区**：Native compression/decompression writes directly into pre-sized `List[U8]` buffers via `WithCapacity` + `SetLen` + `fixed(slice) { unsafe slice.AsPtr() }` (never on empty slices), with no private list-layout ABI.
- **Reusable contexts / 可复用上下文**：`Compressor` (`ZSTD_CCtx`) and `Decompressor` (`ZSTD_DCtx`) with `defer`-friendly idempotent `Close()` / `Free()`, including `Decompressor.DecompressWithLimit`.
- **Safe buffer sizing & diagnostics / 安全缓冲区与诊断**：Automatic buffer sizing via `ZSTD_compressBound` / `ZSTD_getFrameContentSize`, structured `ZstdError` with `ZSTD_isError` / `ZSTD_getErrorName`.
- **Flexible library discovery / 灵活的动态库发现**：Runtime discovery with `LIN_ZSTD_LIB` environment variable override and `LoadLibraryFrom(path)`.

---

## Binding Generation / 绑定生成命令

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

## Installing libzstd Shared Library / 安装 libzstd 动态库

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

## Quick Start / 快速上手

Add to `lin.toml`:

```toml
[dependencies]
"lin-community/zstd" = "0.1.1"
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

## Development & Testing / 开发与测试

```bash
lin fmt --check .
lin check --deny-warnings .
lin test --no-cache -v .
```

- Offline unit tests (constants, error handling, candidate library path resolution, availability checks) always run without requiring `libzstd`.
- End-to-end compression/decompression tests automatically run whenever `libzstd` is available on the host (or via `LIN_ZSTD_LIB`).

## License

[Apache-2.0](LICENSE)
