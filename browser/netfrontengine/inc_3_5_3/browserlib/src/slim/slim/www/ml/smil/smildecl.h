/*
	smildecl.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef _SMIL_DECL_H_
#define _SMIL_DECL_H_


typedef struct TSMILElementInfo_ TSMILElementInfo;
struct TSMILElementInfo_{
	TToken fBase;
	slim_bool fIsSupported;
};

typedef struct TSMILAttrInfo_ TSMILAttrInfo;
struct TSMILAttrInfo_ {
	TToken fBase;
};


#endif
