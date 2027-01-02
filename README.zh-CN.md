# zstd

[English](README.md) | 简体中文

基于 `core.ffi` C ABI 类型、`core.alloc`、`std.ffi` C 字符串辅助函数以及 [`lin-community/dynload`](https://github.com/lin-community/dynload)（`>=0.1.5`）运行时动态加载的 [Lin](https://github.com/linlang-dev/lin)（`>=0.22.0`）Zstandard (`libzstd`) FFI 绑定与惯用压缩/解压封装库。

---

## 特性

- **自动生成的动态 FFI 绑定**：`src/raw.lin` 由 `bindgen --mode dynamic` 直接从 `headers/zstd.h` 生成；`0.1.3` 已迁移至 `dynload.SafeRegistry`、`dynload.LoaderLock`、`dynload.ResolveCandidates` 与 `core.alloc`。
- **一次性压缩与解压**：提供 `Compress`、`CompressLevel`、`CompressString`、`CompressStringLevel`、`Decompress`、`DecompressWithLimit`、`DecompressWithCapacity`、`DecompressToString`。
- **解码内存预算**：默认解压预算为 `DEFAULT_MAX_DECOMPRESS_BYTES`（256 MiB）。文件头声明的 `Frame_Content_Size` 会在任何分配前校验；未知内容长度的帧采用流式解压并累计截断，一旦输出超过 `maxBytes` 立即返回 `ERR_DECOMPRESS_LIMIT`（使用 `DecompressWithLimit`；`maxBytes <= 0` 会被拒绝）。
- **零拷贝 List 缓冲区**：原生压缩/解压通过 `WithCapacity` + `SetLen` + `fixed(slice) { unsafe slice.AsPtr() }` 直接写入预分配 `List[U8]`（空切片永不取指针），不依赖私有 List 布局 ABI。
- **可复用上下文**：`Compressor`（`ZSTD_CCtx`）与 `Decompressor`（`ZSTD_DCtx`）提供适合 `defer` 的幂等 `Close()` / `Free()`，并支持 `Decompressor.DecompressWithLimit`。
- **安全缓冲区计算与诊断**：通过 `ZSTD_compressBound` / `ZSTD_getFrameContentSize` 自动计算缓冲大小，并以结构化 `ZstdError` 封装 `ZSTD_isError` / `ZSTD_getErrorName`。
- **灵活的动态库发现**：支持 `LIN_ZSTD_LIB` 环境变量覆盖与 `LoadLibraryFrom(path)` 显式加载。

---

## 绑定生成命令

`src/raw.lin` 由 [`bindgen`](https://github.com/lin-community/bindgen) 从 [headers/zstd.h](headers/zstd.h) 生成：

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

## 安装 libzstd 动态库

本包在运行时动态加载 `libzstd`。若系统默认动态库搜索路径尚未包含它，请先安装或设置 `LIN_ZSTD_LIB`：

### Windows（`zstd.dll` / `libzstd.dll`）

- **MSYS2 / UCRT64**：`pacman -S mingw-w64-ucrt-x86_64-zstd`
- **vcpkg**：`vcpkg install zstd:x64-windows`
- **显式路径**：
  ```powershell
  $env:LIN_ZSTD_LIB = "C:\path\to\libzstd.dll"
  ```

### Linux（`libzstd.so.1` / `libzstd.so`）

- **Debian / Ubuntu**：
  ```bash
  sudo apt-get update && sudo apt-get install -y libzstd1
  ```
- **Fedora / RHEL**：`sudo dnf install -y libzstd`
- **Arch Linux**：`sudo pacman -S zstd`
- **Alpine Linux**：`apk add zstd-libs`

### macOS（`libzstd.1.dylib` / `libzstd.dylib`）

```bash
brew install zstd
```

---

## 快速上手

要求 **Lin `>=0.22.0`**。在 `lin.toml` 中添加：

```toml
[dependencies]
"lin-community/zstd" = "^0.1.6"
```

示例：

```lin
import zstd

fun Main() -> Unit ! zstd.ZstdError {
	// 一次性字符串压缩与解压
	let compressed = try zstd.CompressString("Hello Zstandard from Lin!")
	let restored = try zstd.DecompressToString(compressed)
	Println(restored)

	// 带上限保护的解压（超出 maxBytes 时报错）
	let bounded = try zstd.DecompressWithLimit(compressed, 1024)
	Println(bounded.Len().ToString())

	// 复用 Compressor 与 Decompressor 上下文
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

## 开发与测试

```bash
lin fmt --check .
lin check --deny-warnings .
lin test --no-cache -v .
```

- 离线单元测试（常量、错误处理、候选库路径解析、可用性检测）无需安装 `libzstd` 即可运行。
- 当宿主机存在 `libzstd`（或设置了 `LIN_ZSTD_LIB`）时，自动运行端到端压缩/解压测试。

## 许可证

[Apache-2.0](LICENSE)
