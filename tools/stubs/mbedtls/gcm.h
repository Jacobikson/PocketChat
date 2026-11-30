#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { int x; } mbedtls_gcm_context;
enum { MBEDTLS_GCM_ENCRYPT = 1, MBEDTLS_GCM_DECRYPT = 0 };
#define MBEDTLS_CIPHER_ID_AES 2
static inline void mbedtls_gcm_init(mbedtls_gcm_context *) {}
static inline void mbedtls_gcm_free(mbedtls_gcm_context *) {}
static inline int mbedtls_gcm_setkey(mbedtls_gcm_context *, int, const unsigned char *, unsigned) { return 0; }
static inline int mbedtls_gcm_crypt_and_tag(mbedtls_gcm_context *, int, size_t, const unsigned char *, size_t, const unsigned char *, size_t, const unsigned char *, unsigned char *, size_t, unsigned char *) { return 0; }
static inline int mbedtls_gcm_auth_decrypt(mbedtls_gcm_context *, size_t, const unsigned char *, size_t, const unsigned char *, size_t, const unsigned char *, size_t, const unsigned char *, unsigned char *) { return 0; }
