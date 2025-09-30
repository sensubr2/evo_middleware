/*
	hpdrqstid.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_HPDRQSTID_H
#define SLIM_TOKEN_HPDRQSTID_H


SLIM_BEGIN_C_LINKAGE

struct THTTPDRequestInfo_ {
	TToken fBase;	/* must be the first field */
	slim_bool fHaveEntity;
};
typedef struct THTTPDRequestInfo_ THTTPDRequestInfo;

enum {
	SLIM_TKID_HPDRQST_GET = 0,
	SLIM_TKID_HPDRQST_HEAD,
	SLIM_TKID_HPDRQST_POST,
	SLIM_TKID_HPDRQST_OPTIONS,
	SLIM_TKID_HPDRQST_ENUMS
};

#define SLIM_TOKEN_HPDRQST_TOKENS SLIM_TKID_HPDRQST_ENUMS
#define SLIM_TOKEN_HPDRQST_ENUMS SLIM_TKID_HPDRQST_ENUMS


SLIM_END_C_LINKAGE
#endif
