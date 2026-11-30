#pragma once
#include <mbedtls/ecp.h>
static inline int mbedtls_ecdsa_verify(mbedtls_ecp_group *, const unsigned char *, size_t, const mbedtls_ecp_point *, const void *, const void *) { return 0; }
static inline int mbedtls_ecdsa_sign(mbedtls_ecp_group *, void *, mbedtls_ecp_point *, const void *, const unsigned char *, size_t, int (*)(void *, unsigned char *, size_t), void *) { return 0; }
