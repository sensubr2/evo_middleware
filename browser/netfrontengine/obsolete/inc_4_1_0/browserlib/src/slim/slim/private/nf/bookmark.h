/*
	bookamrk.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_BOOKMARK_H___PRIVATE
#define SLIM_LIBNF_BOOKMARK_H___PRIVATE

SLIM_BEGIN_C_LINKAGE

enum {
	BOOKMARK_ATTR_TITLE,
	BOOKMARK_ATTR_URL,
	BOOKMARK_ATTR_GROUP,
	BOOKMARK_ATTR_FLAG,

	BOOKMARK_ATTRIBUTES
};

enum {
	BOOKMARK_FLAG_NORMALITEM=0,
	BOOKMARK_FLAG_PROTECT=1,
	BOOKMARK_FLAG_FOLDER=2
};

struct TBookmark_{
	TAttrItemPool fItemPool;
	slim_bool	fExclusion;
};
typedef struct TBookmark_	TBookmark;

#define TBookmark_Finalize(ap) TAttrItemPool_Finalize(&(ap)->fItemPool)
#define	TBookmark_SetExclusion(self, exclustion)	((self)->fExclusion = (exclustion))

#define TBookmark_ItemNew(ap) TAttrItemPool_ItemNew(&(ap)->fItemPool)
#define TBookmark_ItemDeleteX(ap, idx) TAttrItemPool_ItemDelete(&(ap)->fItemPool, idx)
#define TBookmark_Items(ap) TAttrItemPool_Items(&(ap)->fItemPool)
#define	TBookmark_ItemAttribute(ap, idx, attridx, out_attr) TAttrItemPool_ItemAttribute(&(ap)->fItemPool, idx, attridx, out_attr)
#define	TBookmark_ItemSetAttribute(ap, idx, attridx, attr) TAttrItemPool_ItemSetAttribute(&(ap)->fItemPool, idx, attridx, attr)
#define TBookmark_Find(ap, start, attridx, attr) TAttrItemPool_ItemFind(&(ap)->fItemPool, start, attridx, attr)
#define	TBookmark_ItemSwap(ap, item0, item1) TAttrItemPool_ItemSwap(&(ap)->fItemPool, item0, item1)

SLIM_END_C_LINKAGE

#endif /* SLIM_LIBNF_BOOKMARK_H__ */
