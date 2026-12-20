/*
 * Minimal core C API header for libzstd (v1.3.0+ ABI compatible).
 * Used as input to `bindgen --mode dynamic` to generate `src/raw.lin`.
 */

#ifndef ZSTD_H_LIN_BINDGEN
#define ZSTD_H_LIN_BINDGEN

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Default compression level */
#define ZSTD_CLEVEL_DEFAULT 3

/* Frame magic numbers */
#define ZSTD_MAGICNUMBER           0xFD2FB528
#define ZSTD_MAGIC_DICTIONARY      0xEC30A437
#define ZSTD_MAGIC_SKIPPABLE_START 0x184D2A50
#define ZSTD_MAGIC_SKIPPABLE_MASK  0xFFFFFFF0

/* Block size limits */
#define ZSTD_BLOCKSIZELOG_MAX 17
#define ZSTD_BLOCKSIZE_MAX    (1 << 17)

/* Frame content size sentinel values */
#define ZSTD_CONTENTSIZE_UNKNOWN (0ULL - 1)
#define ZSTD_CONTENTSIZE_ERROR   (0ULL - 2)

/* Version */
ZSTDLIB_API unsigned ZSTD_versionNumber(void);
ZSTDLIB_API const char* ZSTD_versionString(void);

/* Simple Core API */
ZSTDLIB_API size_t ZSTD_compress(void* dst, size_t dstCapacity, const void* src, size_t srcSize, int compressionLevel);
ZSTDLIB_API size_t ZSTD_decompress(void* dst, size_t dstCapacity, const void* src, size_t compressedSize);

/* Decompression & Compression Helpers */
ZSTDLIB_API unsigned long long ZSTD_getFrameContentSize(const void* src, size_t srcSize);
ZSTDLIB_API size_t ZSTD_compressBound(size_t srcSize);

/* Error & Level Helpers */
ZSTDLIB_API unsigned ZSTD_isError(size_t result);
ZSTDLIB_API const char* ZSTD_getErrorName(size_t result);
ZSTDLIB_API int ZSTD_maxCLevel(void);

/* Explicit Reusable Contexts */
typedef struct ZSTD_CCtx_s ZSTD_CCtx;
ZSTDLIB_API ZSTD_CCtx* ZSTD_createCCtx(void);
ZSTDLIB_API size_t ZSTD_freeCCtx(ZSTD_CCtx* cctx);
ZSTDLIB_API size_t ZSTD_compressCCtx(ZSTD_CCtx* cctx, void* dst, size_t dstCapacity, const void* src, size_t srcSize, int compressionLevel);

typedef struct ZSTD_DCtx_s ZSTD_DCtx;
ZSTDLIB_API ZSTD_DCtx* ZSTD_createDCtx(void);
ZSTDLIB_API size_t ZSTD_freeDCtx(ZSTD_DCtx* dctx);
ZSTDLIB_API size_t ZSTD_decompressDCtx(ZSTD_DCtx* dctx, void* dst, size_t dstCapacity, const void* src, size_t srcSize);

#ifdef __cplusplus
}
#endif

#endif /* ZSTD_H_LIN_BINDGEN */
