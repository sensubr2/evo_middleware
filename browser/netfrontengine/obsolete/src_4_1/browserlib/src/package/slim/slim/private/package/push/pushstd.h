/*
	pushstd.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUSH_STD_H_PRIVATE
#define SLIM_PUSH_STD_H_PRIVATE

#define TPushStore_CurID(self) ((self)->fCurID)

#define TPushStandardList_Initialize(list)	(TSpecList_Initialize(&(list)->fBase, sizeof(TPushStandardItem)))
#define TPushStandardList_Finalize(list)		{TSpecList_Finalize(&(list)->fBase);}
#define TPushStandardList_MakeEmpty(list)		{TSpecList_MakeEmpty(&(list)->fBase);}
#define TPushStandardList_Last(list)		(TSpecList_Last(&(list)->fBase))
#define TPushStandardList_Prev(list, pix)		(TSpecList_Prev(&(list)->fBase,(pix)))
#define TPushStandardList_Nth(list, n)		(TSpecList_Nth(&(list)->fBase, (n)))
#define TPushStandardList_Prepend(list, item)			(TSpecList_Prepend(&(list)->fBase, (item)))
#define TPushStandardList_InsertBefore(list, pix, item)	(TSpecList_InsertBefore(&(list)->fBase, (pix), (item)))
#define TPushStandardList_InsertAfter(list, pix, item)	(TSpecList_InsertAfter(&(list)->fBase, (pix), (item)))
#define TPushStandardList_Append(list, item)			(TSpecList_Append(&(list)->fBase, (item)))
#define TPushStandardList_Remove(list, pix)				(TSpecList_Remove(&(list)->fBase, (pix)))
#define TPushStandardList_ChainLast(list, pix)   (TSpecList_ChainLast(&(list)->fBase, (pix)))
#define TPushStandardList_Unchain(list, pix)     (TSpecList_Unchain(&(list)->fBase, (pix)))
#define TPushStandardList_IsChained(list, pix)   (TSpecList_IsChained(&(list)->fBase, (pix)))

#define TPushStandardList_VisitAt(list, pix, visit)		((TPushStandardItem *)(TSpecList_VisitAt(&(list)->fBase, (pix), (visit))))
#define TPushStandardList_Length(list)		(TSpecList_Length(&(list)->fBase))
#define TPushStandardList_IsEmpty(list)		(TSpecList_IsEmpty(&(list)->fBase))
#define TPushStandardList_First(list)		(TSpecList_First(&(list)->fBase))
#define TPushStandardList_Next(list, pix)		(TSpecList_Next(&(list)->fBase,(pix)))
#define TPushStandardList_LockItem(list, pix)	((TPushStandardItem *)(TSpecList_LockItem(&(list)->fBase, (pix))))
#define TPushStandardList_UnlockItem(list, pix)			(TSpecList_UnlockItem(&(list)->fBase, (pix)))
#define TPushStandardList_LocateItem(list, pix)			((TPushStandardItem *)(TSpecList_LocateItem(&(list)->fBase, (pix))))
#define TPushStandardList_UnlocateItem(list, pix)		(TSpecList_UnlocateItem(&(list)->fBase, (pix)))

#define TPushStandardList_BeginVisit(list, pix, visit)	(TSpecList_BeginVisit(&(list)->fBase, (pix), (visit)))
#define TPushStandardList_EndVisit(list, visit)			(TSpecList_EndVisit(&(list)->fBase, (visit)))
#define TPushStandardList_VisitFirst(list, visit)		((TPushStandardItem *)(TSpecList_VisitFirst(&(list)->fBase, (visit))))
#define TPushStandardList_VisitNext(list, visit)		((TPushStandardItem *)(TSpecList_VisitNext(&(list)->fBase, (visit))))

#define TPushStandard_StartTOTCP(self, type, addr, port) TPush_StartTOTCP(&(self)->fPush, (type), (addr), (port))
#define TPushStandard_BeginVisit(self, pix, visit) TPushStandardList_BeginVisit(&(self)->fItemList, pix, visit)
#define TPushStandard_EndVisit(self, visit) TPushStandardList_EndVisit(&(self)->fItemList, visit)
#define TPushStandard_VisitFirst(self, visit) TPushStandardList_VisitFirst(&(self)->fItemList, visit)
#define TPushStandard_VisitNext(self, visit) TPushStandardList_VisitNext(&(self)->fItemList, visit)
#define TPushStandard_VisitAt(self, pix, visit) TPushStandardList_VisitAt(&(self)->fItemList, pix, visit)
#define TPushStandard_LocateItem(self, pix) TPushStandardList_LocateItem(&(self)->fItemList, pix)
#define TPushStandard_UnlocateItem(self, pix) TPushStandardList_UnlocateItem(&(self)->fItemList, pix)
#define TPushStandard_PushHandler(self) (&(self)->fPush.fPushHandler)
#define TPushStandard_PostEntity(self, entity, entity_len, from) THTTPDEntityHandler_PostEntity(&(self)->fPush.fEntityHandler, (entity), (entity_len), (from))

#endif
