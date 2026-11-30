#pragma once
#include <mbedtls/ecp.h>
typedef struct { mbedtls_ecp_group grp; mbedtls_ecp_point Q; } mbedtls_ecdh_context;
static inline void mbedtls_ecdh_init(mbedtls_ecdh_context *) {}
static inline void mbedtls_ecdh_free(mbedtls_ecdh_context *) {}
static inline int mbedtls_ecdh_gen_public(mbedtls_ecp_group *, void *, void *, int (*)(void *, unsigned char *, size_t), void *) { return 0; }
static inline int mbedtls_ecdh_compute_shared(mbedtls_ecp_group *, void *, const mbedtls_ecp_point *, const void *, int (*)(void *, unsigned char *, size_t), void *) { return 0; }
