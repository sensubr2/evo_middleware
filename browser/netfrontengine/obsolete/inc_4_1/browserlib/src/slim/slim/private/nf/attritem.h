/*
	attritem.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_ATTRITEM_H___PRIVATE
#define SLIM_LIBNF_ATTRITEM_H___PRIVATE

SLIM_BEGIN_C_LINKAGE

struct TAttrItemPool_ {
	TProfile *fProfile;

	slim_int fnAttribute;
};
typedef struct TAttrItemPool_ TAttrItemPool;

SLIM_END_C_LINKAGE

#endif /* SLIM_LIBNF_ATTRITEM_H__ */
