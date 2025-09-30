/*
	ihist.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBNF_IHIST_H___PRIVATE
#define SLIM_LIBNF_IHIST_H___PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TINPUTHISTORY_HASHSIZE		31
#define	TINPUTHISTORY_DEFAULT_STRINGSINKEYLIMIT			8
#define	TINPUTHISTORY_DEFAULT_SIZELIMIT			1024
#define	TINPUTHISTORY_DEFAULT_TOTALKEYLIMIT		256
#define	TINPUTHISTORY_DEFAULT_TOTALSIZELIMIT	32*1024

struct TInputHistoryString_ {
	slim_pix fPrevPix;
	slim_pix fNextPix;
	slim_short fPrevIndex;
	slim_short fNextIndex;
	TString fString;
};
typedef struct TInputHistoryString_ TInputHistoryString;

struct TInputHistoryKey_ {
	struct TInputHistoryKey_ *fHashNext;
	TString fKeyName;
	slim_int fHolderSize;
	slim_pix fStringHolder;
};
typedef struct TInputHistoryKey_ TInputHistoryKey;

struct TInputHistory_ {
	THash fHash;
	slim_opaque fHashTable[TINPUTHISTORY_HASHSIZE];
	TSpecList fKeyList;

	slim_pix fLatestStringPix;
	slim_short fLatestStringIndex;
	TVarBag fStringHolders;

	slim_int fSizeLimit;			/* size limit in each keys */
	slim_int fStringsInKeyLimit;	/* # of strings limit in each keys */
	slim_int fTotalSizeLimit;		/* size limit overall keys */
	slim_int fTotalKeyLimit;			/* # of keys limit */
};
typedef struct TInputHistory_ TInputHistory;

SLIM_END_C_LINKAGE

#endif /* SLIM_LIBNF_IHIST_H__ */
