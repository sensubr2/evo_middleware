/*
	visit.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VISIT_H
#define SLIM_WWW_VISIT_H

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_VISIT_DEBUG
#endif

SLIM_BEGIN_C_LINKAGE

/*					*/
/* Configuration	*/
/*					*/
#define SLIM_CONFIG_VISIT_MAX_ENTRIES	100
#define SLIM_CONFIG_VISIT_DAYS_TO_EXPIRE -1
#define SLIM_CONFIG_VISIT_HASHSIZE 16

struct TBrowserVisitEntry_ {
	slim_opaque fHashNext;
	TURLString fURL;
	TString fTitle;
	slim_int fCharSet;
	slim_time fLastVisitTime;
	slim_bool fRootDoc;
};
typedef struct TBrowserVisitEntry_ TBrowserVisitEntry;




/* API */
#define TBrowserVisitEntry_URL(self) ((self)->fURL)
#define TBrowserVisitEntry_Title(self) ((self)->fTitle)
#define TBrowserVisitEntry_CharSet(self) ((self)->fCharSet)
#define TBrowserVisitEntry_LastVisitedTime(self, time) (*(time) = (self)->fLastVisitTime)
#define TBrowserVisitEntry_IsRootDocument(self) ((self)->fRootDoc)



typedef struct TBrowserVisit_ TBrowserVisit;

struct TBrowserVisitClass_ {
	slim_int fMaxEntries;
	slim_int fDaysToExpire;
	slim_bool fInhibit;
#ifdef SLIM_CONFIG_VISIT_DEBUG
	void (*fNotifyProc)(TBrowserVisit *in_visit);	/* notify procedure	*/
#endif
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	void (*fNotifySyncProc)(TBrowserVisit *in_visit);	/* notify procedure	*/
#endif	
};
typedef struct TBrowserVisitClass_ TBrowserVisitClass;

enum {
	SLIM_BRVISIT_NOTIFY_ADD = 0,
	SLIM_BRVISIT_NOTIFY_UPDATE,
	SLIM_BRVISIT_NOTIFY_REMOVE
};

struct TBrowserVisitInfo_ {
	slim_int fFlag;
	TURLString fURL;
	slim_int fRequestFlag;
	TURLString fReferer;
	TString fTitle;
	slim_int fTitleCharSet;
	slim_time fVisitTime;
	TContentSpec fContentSpec;
};
typedef struct TBrowserVisitInfo_ TBrowserVisitInfo;

#define SLIM_BRVISIT_FLAG_BROWSER	0x00000001
#define SLIM_BRVISIT_FLAG_ROOT_DOC	0x00000002
#define SLIM_BRVISIT_FLAG_REDIRECT	0x00000004

typedef slim_int (*TBrowserVisit_NotifyProc)(TBrowserVisit *self, slim_int in_type,
	slim_pix in_pix, TBrowserVisitInfo *in_info, slim_opaque in_aux);
typedef void (*TBrowserVisit_GetSerializableProc)(TBrowserVisit *self, TSerializable *out_serializable);
typedef void (*TBrowserVisit_GetDeserializableProc)(TBrowserVisit *self, TDeserializable *out_deserializable);

struct TBrowserVisit_ {
	TBrowserVisitClass *fClass;
	TSpecList fList;
	THash fHash;
	slim_opaque fHashTable[SLIM_CONFIG_VISIT_HASHSIZE];
	slim_opaque fSerializationCtx;
	TBrowserVisit_NotifyProc fNotifyProc;
#ifdef ASE_SLIM_CONFIG_VISIT_SYNC
	TBrowserVisit_NotifyProc fNotifySyncProc;
#endif
	slim_opaque fNotifyAux;
	TBrowserVisit_GetSerializableProc fGetSerializableProc;
	TBrowserVisit_GetDeserializableProc fGetDeserializableProc;
};

SLIM_END_C_LINKAGE

#endif
