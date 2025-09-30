/*
	queryfmt.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_QUERY_FORMATTER_H
#define SLIM_NF_QUERY_FORMATTER_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

struct TQueryFormatter_ {
	TTree fTree;
	slim_pix fPix;
	TURLSchemeInfoClass *fURLSchemeInfoClass;
	slim_bool fActionFlag;
	slim_bool fQueryFlag;
};
typedef struct TQueryFormatter_ TQueryFormatter;

struct TQueryFormatSite_ {
	TString fName;
	TURLString fUrl;
	slim_int fQuerycharset;
	slim_int fCharset;
	slim_int fMethod;
	slim_int fEnctype;
};
typedef struct TQueryFormatSite_ TQueryFormatSite;

struct TQueryFormatIterator_ {
	TQueryFormatSite fBase;
	TQueryFormatter *fQfmt;
	slim_pix fPix;
};
typedef struct TQueryFormatIterator_ TQueryFormatIterator;

struct TQueryFormatInput_ {
	TString fName;
	TString fValue;
	slim_int fFlag;
};
typedef struct TQueryFormatInput_ TQueryFormatInput;

#define TQueryFormatter_TreeInitialize(self)	(TTree_Initialize(&(self)->fTree))
#define TQueryFormatter_TreeFinalize(self)		(TTree_Finalize(&(self)->fTree))
#define TQueryFormatter_MakeEmpty(self)			(TTree_MakeEmpty(&(self)->fTree))
#define TQueryFormatter_Root(self)				(TTree_Root(&(self)->fTree))
#define TQueryFormatter_SetRoot(self,pix)		(TTree_SetRoot(&(self)->fTree,(pix)))
#define TQueryFormatter_ParentItem(self,pix)	(TTree_Parent(&(self)->fTree,(pix)))
#define TQueryFormatter_FirstChild(self,pix)	(TTree_FirstChild(&(self)->fTree,(pix)))
#define TQueryFormatter_LastChild(self,pix)		(TTree_LastChild(&(self)->fTree,(pix)))
#define TQueryFormatter_NextItem(self,pix)		(TTree_Next(&(self)->fTree,(pix)))
#define TQueryFormatter_PrevItem(self,pix)		(TTree_Prev(&(self)->fTree,(pix)))
#define TQueryFormatter_NewItem(self,size)		(TTree_ZeroNewItem(&(self)->fTree,(size)))
#define TQueryFormatter_ZeroNewItem(self,size)	(TTree_ZeroNewItem(&(self)->fTree,(size)))
#define TQueryFormatter_RemoveItem(self,pix)	(TTree_Remove(&(self)->fTree,(pix)))
#define TQueryFormatter_LockItem(self,pix)		(TTree_LockItem(&(self)->fTree,(pix)))
#define TQueryFormatter_UnlockItem(self,pix)	(TTree_UnlockItem(&(self)->fTree,(pix)))
#define TQueryFormatter_LocateItem(self,pix)	(TTree_LocateItem(&(self)->fTree,(pix)))
#define TQueryFormatter_UnlocateItem(self,pix)	(TTree_UnlocateItem(&(self)->fTree,(pix)))
#define TQueryFormatter_UnchainItem(self,pix)	(TTree_Unchain(&(self)->fTree,(pix)))
#define TQueryFormatter_ChainChildLast(self,parent,pix)	(TTree_ChainChildLast(&(self)->fTree,(parent),(pix)))
#define TQueryFormatter_ChainChildFirst(self,parent,pix)	(TTree_ChainChildFirst(&(self)->fTree,(parent),(pix)))
#define TQueryFormatter_ChainChildAfter(self,parent,pix)	(TTree_ChainChildAfter(&(self)->fTree,(parent),(pix)))
#define TQueryFormatter_ChainChildBefore(self,parent,pix)	(TTree_ChainChildBefore(&(self)->fTree,(parent),(pix)))

/* flag for user input text */
#define SLIM_QUERY_FLAG_NONE 0x00
#define SLIM_QUERY_FLAG_USER 0x01

/* for splitted attribute name and value */
enum {
	SLIM_SPLIT_QFMT_ATTR_VALUE = 1,
	SLIM_SPLIT_QFMT_ATTR_NAME,
	SLIM_SPLIT_QFMT_SPLITS
};

/* TQueryFormatIterator method */
#define TQueryFormatIterator_SiteName(self)		((self)->fBase.fName)
#define TQueryFormatIterator_SiteCharset(self)	((self)->fBase.fCharset)
#define TQueryFormatIterator_SiteUrl(self)		((self)->fBase.fUrl)
#define TQueryFormatIterator_SiteMethod(self)	((self)->fBase.fMethod)
#define TQueryFormatIterator_SiteEnctype(self)	((self)->fBase.fEnctype)
#define TQueryFormatIterator_SiteID(self)		(slim_opaque)((self)->fPix)

SLIM_END_C_LINKAGE

#endif
