/*
	csstk.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_CSSTOKEN_H
#define SLIM_WWW_CSSTOKEN_H

SLIM_BEGIN_C_LINKAGE

struct TCSSPseudoInfo_ {
	TToken fBase;	/* must be the first field */
	slim_int fPseudoType;
};
typedef struct TCSSPseudoInfo_ TCSSPseudoInfo;

SLIM_END_C_LINKAGE
#endif
