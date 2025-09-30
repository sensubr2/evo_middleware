/*
	metapmak.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_META_PAGEMAKE_H
#define SLIM_WWW_META_PAGEMAKE_H

SLIM_BEGIN_C_LINKAGE

/*
 * MetaPageMaker
 */

struct TMetaPageMakerClass_ {
	TPageMakerClass fBase;
};
typedef struct TMetaPageMakerClass_ TMetaPageMakerClass;

struct TMetaPageMaker_ {
	TPageMaker fBase;
	slim_int fFlag;
	slim_pix fElementPix;
	TPageOutlineTraverse fTrav;
};
typedef struct TMetaPageMaker_ TMetaPageMaker;

SLIM_END_C_LINKAGE

#endif
