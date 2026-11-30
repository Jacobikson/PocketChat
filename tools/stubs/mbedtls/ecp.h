#pragma once
#include <stdint.h>
#include <stddef.h>
#include <mbedtls/mpi.h>
typedef struct { int x; } mbedtls_ecp_group;
typedef struct { int x; } mbedtls_mpi_stub;
typedef struct { mbedtls_mpi_stub X, Y, Z; } mbedtls_ecp_point;
static inline void mbedtls_ecp_group_init(mbedtls_ecp_group *) {}
static inline void mbedtls_ecp_point_init(mbedtls_ecp_point *) {}
static inline void mbedtls_ecp_group_free(mbedtls_ecp_group *) {}
static inline void mbedtls_ecp_point_free(mbedtls_ecp_point *) {}
static inline int mbedtls_ecp_group_load(mbedtls_ecp_group *, int) { return 0; }
static inline int mbedtls_ecp_point_read_binary(const mbedtls_ecp_group *, mbedtls_ecp_point *, const unsigned char *, size_t) { return 0; }
static inline int mbedtls_ecp_check_pubkey(const mbedtls_ecp_group *, const mbedtls_ecp_point *) { return 0; }
static inline int mbedtls_ecp_point_write_binary(const mbedtls_ecp_group *, const mbedtls_ecp_point *, int, size_t *, unsigned char *, size_t) { return 0; }
#define MBEDTLS_ECP_DP_SECP256R1 3
#define MBEDTLS_ECP_PF_UNCOMPRESSED 0
