#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { int x; } mbedtls_sha256_context;
static inline void mbedtls_sha256_init(mbedtls_sha256_context *) {}
static inline void mbedtls_sha256_free(mbedtls_sha256_context *) {}
static inline int mbedtls_sha256_starts_ret(mbedtls_sha256_context *, int) { return 0; }
static inline int mbedtls_sha256_update_ret(mbedtls_sha256_context *, const unsigned char *, size_t) { return 0; }
static inline int mbedtls_sha256_finish_ret(mbedtls_sha256_context *, unsigned char *) { return 0; }
static inline int mbedtls_sha256_ret(const unsigned char *, size_t, unsigned char *, int) { return 0; }
