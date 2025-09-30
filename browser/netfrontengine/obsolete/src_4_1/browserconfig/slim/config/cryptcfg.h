/*
	cryptcfg.h
	Copyright(c) 1996-2004 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /v3.2/package/wave/slim/config/cryptcfg.h 1     04/05/07 18:14 Tada $ */

#ifndef SLIM_CRYPTCFG_H
#define SLIM_CRYPTCFG_H

#define SLIM_CONFIG_CRYPT_USE_PRBG

#define SLIM_CONFIG_CRYPT_USE_MD2
#define SLIM_CONFIG_CRYPT_USE_MD5
#define SLIM_CONFIG_CRYPT_USE_SHA1
#define SLIM_CONFIG_CRYPT_USE_MD
#ifdef SLIM_CONFIG_CRYPT_USE_MD
#define SLIM_CONFIG_CRYPT_USE_HMAC
#endif

#define SLIM_CONFIG_CRYPT_USE_RC4
#define SLIM_CONFIG_CRYPT_USE_RC2
#define SLIM_CONFIG_CRYPT_USE_DES
#define SLIM_CONFIG_CRYPT_USE_DES3
#define SLIM_CONFIG_CRYPT_USE_CBC_MODE
#define SLIM_CONFIG_CRYPT_USE_STRM
#define SLIM_CONFIG_CRYPT_USE_BLK
#if (defined(SLIM_CONFIG_CRYPT_USE_STRM) && defined(SLIM_CONFIG_CRYPT_USE_BLK))
#define SLIM_CONFIG_CRYPT_USE_SYM
#endif

#define SLIM_CONFIG_CRYPT_USE_RSA

#endif /* SLIM_CRYPTCFG_H */
