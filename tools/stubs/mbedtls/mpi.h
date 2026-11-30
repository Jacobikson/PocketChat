#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { int x; } mbedtls_mpi;
static inline void mbedtls_mpi_init(mbedtls_mpi *) {}
static inline void mbedtls_mpi_free(mbedtls_mpi *) {}
static inline int mbedtls_mpi_read_binary(mbedtls_mpi *, const unsigned char *, size_t) { return 0; }
static inline int mbedtls_mpi_write_binary(const mbedtls_mpi *, unsigned char *, size_t) { return 0; }
