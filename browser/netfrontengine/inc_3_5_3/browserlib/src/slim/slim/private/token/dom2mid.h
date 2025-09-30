/*
	dom2mid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_DOM2MID_H
#define SLIM_TOKEN_DOM2MID_H


SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_TKID_DOM2M_append = 0,
	SLIM_TKID_DOM2M_delete,
#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_COMPUTED_STYLE
	SLIM_TKID_DOM2M_getPropertyValue,
	SLIM_TKID_DOM2M_item,
	SLIM_TKID_DOM2M_setProperty,
#else
	SLIM_TKID_DOM2M_item,
#endif
	SLIM_TKID_DOM2M_toString,
	SLIM_TKID_DOM2M_valueOf,
	SLIM_TKID_DOM2M_ENUMS
};

#define SLIM_TOKEN_DOM2M_TOKENS SLIM_TKID_DOM2M_ENUMS
#define SLIM_TOKEN_DOM2M_ENUMS SLIM_TKID_DOM2M_ENUMS


SLIM_END_C_LINKAGE
#endif
