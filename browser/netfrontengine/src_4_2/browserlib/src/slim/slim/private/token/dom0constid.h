/*
	dom0constid.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_DOM0CONSTID_H
#define SLIM_TOKEN_DOM0CONSTID_H


SLIM_BEGIN_C_LINKAGE

	#ifdef SLIM_CONFIG_DOM
enum {
	SLIM_TKID_DOM0Const_POSITION_UNAVAILABLE = 0,
	SLIM_TKID_DOM0Const_TIMEOUT,
	SLIM_TKID_DOM0Const_PERMISSION_DENIED,
	SLIM_TKID_DOM0Const_ENUMS
};

#define SLIM_TOKEN_DOM0Const_TOKENS SLIM_TKID_DOM0Const_ENUMS
#define SLIM_TOKEN_DOM0Const_ENUMS SLIM_TKID_DOM0Const_ENUMS

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif
