/* cic_carplay: mbed TLS configuration (the Android Auto one plus what CarPlay needs).
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 josemalm32
 * Includes src/libcicaa/cicaa_config.h (PolyForm Noncommercial, see NOTICE.md "Open licensing item").
 */
#ifndef CIC_CARPLAY_TLS_CONFIG_H
#define CIC_CARPLAY_TLS_CONFIG_H
#include "cicaa_config.h"
#define MBEDTLS_CIPHER_MODE_CTR
#define MBEDTLS_GENPRIME
#define MBEDTLS_CHACHA20_C
#define MBEDTLS_POLY1305_C
#define MBEDTLS_CHACHAPOLY_C
#define MBEDTLS_HKDF_C
#define MBEDTLS_ECDSA_C             /* software MFi signer with an EC (ACP 3.0) key */
#define MBEDTLS_X509_CREATE_C
#define MBEDTLS_X509_CRT_WRITE_C
#define MBEDTLS_PK_WRITE_C
#define MBEDTLS_PEM_WRITE_C
#endif
