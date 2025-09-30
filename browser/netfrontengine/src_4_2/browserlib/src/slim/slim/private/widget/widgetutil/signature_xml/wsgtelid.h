/*
	wsgtelid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WSGTELID_H
#define SLIM_TOKEN_WSGTELID_H


SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_TKID_WSGTEL_Signature = 0,
	SLIM_TKID_WSGTEL_SignedInfo,
	SLIM_TKID_WSGTEL_CanonicalizationMethod,
	SLIM_TKID_WSGTEL_SignatureMethod,
	SLIM_TKID_WSGTEL_Reference,
	SLIM_TKID_WSGTEL_DigestMethod,
	SLIM_TKID_WSGTEL_DigestValue,
	SLIM_TKID_WSGTEL_SignatureValue,
	SLIM_TKID_WSGTEL_KeyInfo,
	SLIM_TKID_WSGTEL_X509Data,
	SLIM_TKID_WSGTEL_X509Certificate,
	SLIM_TKID_WSGTEL_ENUMS
};

#define SLIM_TOKEN_WSGTEL_TOKENS SLIM_TKID_WSGTEL_ENUMS
#define SLIM_TOKEN_WSGTEL_ENUMS SLIM_TKID_WSGTEL_ENUMS


SLIM_END_C_LINKAGE
#endif
