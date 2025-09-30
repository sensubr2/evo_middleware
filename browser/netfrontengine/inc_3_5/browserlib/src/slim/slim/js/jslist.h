/*
	jslist.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSLIST_H
#define SLIM_JSLIST_H

SLIM_BEGIN_C_LINKAGE

/* TJSScope API */

struct iTJSScope_ {
	TJSObject	fCar;
	TJSScope	fCdr;
	TJSDirectAccessor fAccessor;
	slim_int	fRef;
};
typedef struct iTJSScope_ iTJSScope;

#define TJSScope_Accessor(self) ((TJSDirectAccessor)slim_handle_peek_vhandle((slim_handle)(self), SLIM_OFFSETOF(iTJSScope, fAccessor)))

#define TJSScope_Delete(scope) (TJSScope_Use(scope, -1))

struct TJSScopeList_ {
	TJSScope fFirst;
	TJSScope fLast;
};
typedef struct TJSScopeList_ TJSScopeList;

/* format */


/* JSString */


#define TJSString_Delete(self) TJSString_Use(self, -1)
#define TJSString_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TJSString_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))



#ifdef JS_CONFIG_CONSOLE
#else
#define TJSString_FormatTJSRegArray(self, cookie, arg)
#endif

/* JSContainerArray */

struct iTJSContainerArray_ {
	slim_int fItemSize;		/* Size of array item */
	slim_int fBaseIndex;	/* The first index of item that can be used as array */
	slim_int fRequestBufferSize;	/* The max value of requested size of buffer */
};
typedef struct iTJSContainerArray_  iTJSContainerArray;
typedef struct iTJSContainerArray_  **TJSContainerArray;

#define TJSContainerArray_LocateBufferX(self) ((slim_byte*)slim_vhandle_locate((slim_vhandle)(self)))
#define TJSContainerArray_UnlocateBufferX(self) (slim_vhandle_unlocate((slim_vhandle)(self)))
#define TJSContainerArray_LockBufferX(self) ((slim_byte*)slim_vhandle_lock((slim_vhandle)(self)))
#define TJSContainerArray_UnlockBufferX(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TJSContainerArray_BaseIndex(self) (slim_vhandle_peek_int((slim_vhandle)(self), SLIM_OFFSETOF(iTJSContainerArray, fBaseIndex)))

/* JSCompoArray */

struct TJSCompoArray_ {
	TJSContainerArray fContainer;
	slim_int fItemSize;		/* The same value as iTJSContainerArray::fItemSize */
	slim_int fStartIndex;	/* The first index of item that compo array uses */
	slim_int fEndIndex;		/* The last index + 1 of item that compo array uses */
};
typedef struct TJSCompoArray_ TJSCompoArray;

struct TJSCompoArrayVisit_ {
	slim_byte *fStartBuffer;
};
typedef struct TJSCompoArrayVisit_ TJSCompoArrayVisit;

#define TJSCompoArray_Finalize(self) (SLIM_ASSERT(TJSCompoArray_Length(self) >= 0), (self)->fEndIndex = (self)->fStartIndex)
#define TJSCompoArray_Length(self) ((self)->fEndIndex - (self)->fStartIndex)
#define TJSCompoArray_LockBuffer(self) ((void*)(TJSContainerArray_LockBufferX((self)->fContainer) + (self)->fItemSize * (self)->fStartIndex))
#define TJSCompoArray_UnlockBuffer(self) (TJSContainerArray_UnlockBufferX((self)->fContainer))
#define TJSCompoArray_LocateBuffer(self) ((void*)(TJSContainerArray_LocateBufferX((self)->fContainer) + (self)->fItemSize * (self)->fStartIndex))
#define TJSCompoArray_UnlocateBuffer(self) (TJSContainerArray_UnlocateBufferX((self)->fContainer))
#define TJSCompoArray_LockBufferEnd(self) ((void*)(TJSContainerArray_LockBufferX((self)->fContainer) + (self)->fItemSize * (self)->fEndIndex))
#define TJSCompoArray_UnlockBufferEnd(self) (TJSContainerArray_UnlockBufferX((self)->fContainer))
#define TJSCompoArray_LocateBufferEnd(self) ((void*)(TJSContainerArray_LocateBufferX((self)->fContainer) + (self)->fItemSize * (self)->fEndIndex))
#define TJSCompoArray_UnlocateBufferEnd(self) (TJSContainerArray_UnlocateBufferX((self)->fContainer))
#define TJSCompoArray_LockItem(self, ix) ((void*)(TJSContainerArray_LockBufferX((self)->fContainer) + (self)->fItemSize * ((self)->fStartIndex + (ix))))
#define TJSCompoArray_UnlockItem(self, ix) (TJSContainerArray_UnlockBufferX((self)->fContainer))
#define TJSCompoArray_LocateItem(self, ix) ((void*)(TJSContainerArray_LocateBufferX((self)->fContainer) + (self)->fItemSize * ((self)->fStartIndex + (ix))))
#define TJSCompoArray_UnlocateItem(self, ix) (TJSContainerArray_UnlocateBufferX((self)->fContainer))

#define TJSCompoArray_RemoveLast(self) (SLIM_ASSERT(TJSCompoArray_Length(self) > 0), (void)((self)->fEndIndex--))
#define TJSCompoArray_RemoveLastN(self, n) (SLIM_ASSERT(TJSCompoArray_Length(self) >= (n)), (void)((self)->fEndIndex -= (n)))
#define TJSCompoArray_Append(self, item) (TJSCompoArray_AppendN(self, item, 1))
#define TJSCompoArray_VisitAt(self, ix, visit) ((void*)((visit)->fStartBuffer + (self)->fItemSize * (ix)))
#define TJSCompoArray_EndVisit(self, visit) (TJSCompoArray_UnlockBuffer(self))

/* TStack */

struct TStack_ {
	void *fBuffer;
	slim_byte *fTopItem;
	slim_short fItems;
	slim_short fAllocItems;
	slim_short fItemSize;
	slim_short fHolderSize;
};
typedef struct TStack_ TStack;

struct TStackVisit_ {
	slim_int dummy;
};
typedef struct TStackVisit_ TStackVisit;

#if 0
struct TStackVisit_ {
	TArrayVisit fBase;
};
typedef struct TStackVisit_ TStackVisit;
#endif

#define TStack_Length(self) ((self)->fItems)
#define TStack_LockItem(self, i) ((void*)((slim_byte*)(self)->fBuffer + (self)->fHolderSize * (i)))
#define TStack_UnlockItem(self, i) ((void)0)
#define TStack_LocateItem(self, i) ((void*)((slim_byte*)(self)->fBuffer + (self)->fHolderSize * (i)))
#define TStack_UnlocateItem(self, i) ((void)0)
#define TStack_BeginVisit(self,index,visit) ((self)->fItems > 0)
#define TStack_EndVisit(self,visit) ((void)0)
#define TStack_VisitAt(self,i,visit) ((void*)((slim_byte*)(self)->fBuffer + (self)->fHolderSize * (i)))

/* spec stack */

struct TSpecStack_ {
	TStack fBase;
};
typedef struct TSpecStack_ TSpecStack;

#define TSpecStack_Initialize(self,size) TStack_Initialize(&(self)->fBase, (size))
#define TSpecStack_Finalize(self) TStack_Finalize(&(self)->fBase)
#define TSpecStack_Length(self) TStack_Length(&(self)->fBase)
#define TSpecStack_LockItem(self, i) TStack_LockItem(&(self)->fBase, (i))
#define TSpecStack_UnlockItem(self, i) TStack_UnlockItem(&(self)->fBase, (i))
#define TSpecStack_LocateItem(self, i) TStack_LocateItem(&(self)->fBase, (i))
#define TSpecStack_UnlocateItem(self, i) TStack_UnlocateItem(&(self)->fBase, (i))
#define TSpecStack_BeginVisit(self,index,visit) TStack_BeginVisit(&(self)->fBase,(index),(visit))
#define TSpecStack_EndVisit(self,visit)  TStack_EndVisit(&(self)->fBase,(visit))
#define TSpecStack_VisitAt(self,i,visit) TStack_VisitAt(&(self)->fBase,(i),(visit))
#define TSpecStack_Push(self, item) TStack_PushSpec(&(self)->fBase, (item))
#define TSpecStack_Pop(self) TStack_PopSpec(&(self)->fBase)
#define TSpecStack_PeekTop(self) TStack_PeekTopSpec(&(self)->fBase)

/* container list */

struct TJSOpaqueContainerList_ {
	TOpaqueList fBase;
};
typedef struct TJSOpaqueContainerList_ TJSOpaqueContainerList;

#define TJSOpaqueContainerList_Finalize(self) (TOpaqueList_Finalize(&(self)->fBase))

struct TJSOpaqueCompoList_ {
	TJSOpaqueContainerList *fContainer;
	slim_pix fFirst;
	slim_pix fLast;
	slim_int fLength;
};
typedef struct TJSOpaqueCompoList_ TJSOpaqueCompoList;

#define TJSOpaqueCompoList_MakeEmpty(self) (TJSOpaqueCompoList_Finalize(self))
#define TJSOpaqueCompoList_IsEmpty(self) ((self)->fLength == 0)
#define TJSOpaqueCompoList_Length(self) ((self)->fLength)
#define TJSOpaqueCompoList_First(self) ((self)->fFirst)
#define TJSOpaqueCompoList_Last(self) ((self)->fLast)
#define TJSOpaqueCompoList_Next(self,pix) ((self)->fLast != (pix) ? TOpaqueList_Next(&(self)->fContainer->fBase,(pix)) : slim_pix_nil)
#define TJSOpaqueCompoList_GetItem(self,pix) (TOpaqueList_GetItem(&(self)->fContainer->fBase,(pix)))
#define TJSOpaqueCompoList_SetItem(self,pix,item) (TOpaqueList_GetItem(&(self)->fContainer->fBase,(pix),(item)))
#define TJSOpaqueCompoList_BeginVisit(self,pix,visit) ((self)->fFirst?TOpaqueList_BeginVisit(&(self)->fContainer->fBase,(pix)?(pix):(self)->fFirst,(visit)):slim_false)
#define TJSOpaqueCompoList_EndVisit(self,visit) (TOpaqueList_EndVisit(&(self)->fContainer->fBase,(visit)))
#define TJSOpaqueCompoList_VisitAt(self,pix,visit) (TOpaqueList_VisitAt(&(self)->fContainer->fBase,(pix),(visit)))
#define TJSOpaqueCompoList_VisitFirst(self,visit) (TOpaqueList_VisitAt(&(self)->fContainer->fBase,(self)->fFirst,(visit)))
#define TJSOpaqueCompoList_VisitNext(self,visit) ((self)->fLast!=TListVisit_CurrentPix(visit)?TOpaqueList_VisitNext(&(self)->fContainer->fBase,(visit)):(slim_opaque *)slim_nil)

/* TJSExactTime */

#define JS_EXACTTIME_ADUST_TIME		0x00000001
#define JS_EXACTTIME_SYNCHRONIZED	0x00000002

struct TJSExactTime_ {
	slim_int fFlag;
	slim_time fTime;
	slim_int fTick;
};
typedef struct TJSExactTime_ TJSExactTime;


SLIM_END_C_LINKAGE

#endif
