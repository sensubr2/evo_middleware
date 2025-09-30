/*
	bondi_policyvlid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_BONDI_POLICYVLID_H
#define SLIM_TOKEN_BONDI_POLICYVLID_H


SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_TKID_BONDI_POLICYVL_deny_overrides = 0,
	SLIM_TKID_BONDI_POLICYVL_permit_overrides,
	SLIM_TKID_BONDI_POLICYVL_first_matching_target,
	SLIM_TKID_BONDI_POLICYVL_first_applicable,
	SLIM_TKID_BONDI_POLICYVL_permit,
	SLIM_TKID_BONDI_POLICYVL_prompt_blanket,
	SLIM_TKID_BONDI_POLICYVL_prompt_session,
	SLIM_TKID_BONDI_POLICYVL_prompt_oneshot,
	SLIM_TKID_BONDI_POLICYVL_deny,
	SLIM_TKID_BONDI_POLICYVL_and,
	SLIM_TKID_BONDI_POLICYVL_or,
	SLIM_TKID_BONDI_POLICYVL_equal,
	SLIM_TKID_BONDI_POLICYVL_glob,
	SLIM_TKID_BONDI_POLICYVL_regexp,
	SLIM_TKID_BONDI_POLICYVL_ENUMS
};

#define SLIM_TOKEN_BONDI_POLICYVL_TOKENS SLIM_TKID_BONDI_POLICYVL_ENUMS
#define SLIM_TOKEN_BONDI_POLICYVL_ENUMS SLIM_TKID_BONDI_POLICYVL_ENUMS


SLIM_END_C_LINKAGE
#endif
