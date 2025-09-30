/*
	visit.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VISIT_H_PRIVATE
#define SLIM_WWW_VISIT_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* class method */
#ifdef SLIM_CONFIG_VISIT_DEBUG
#endif	

/* method */

#define TBrowserVisitInfo_Initialize(self)	(slim_memset((self), 0, sizeof(TBrowserVisitInfo)))
#define TBrowserVisitInfo_Finalize(self)	((void)0)

#define TBrowserVisit_Visited(self, url) (TBrowserVisit_Find(self, url) != slim_pix_nil)
#define TBrowserVisit_Items(self) (TSpecList_Items(&(self)->fList))
#define TBrowserVisit_LockEntry(self, in_n) \
	(TBrowserVisitEntry *)(TSpecList_LockItem(&(self)->fList, TSpecList_Nth(&(self)->fList, (in_n))))
#define TBrowserVisit_UnlockEntry(self, in_n) \
	(TSpecList_UnlockItem(&(self)->fList, TSpecList_Nth(&(self)->fList, (in_n))))
#define TBrowserVisit_LocateEntry(self, in_n) \
	(TBrowserVisitEntry *)(TSpecList_LocateItem(&(self)->fList, TSpecList_Nth(&(self)->fList, (in_n))))
#define TBrowserVisit_UnlocateEntry(self, in_n) \
	(TSpecList_UnlocateItem(&(self)->fList, TSpecList_Nth(&(self)->fList, (in_n))))
#define TBrowserVisit_Unserialize(self,buf,len) TBrowserVisit_Deserialize((self),(buf),(len))
SLIM_END_C_LINKAGE

#endif
