/*
	jsutil.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSUTIL_H_PRIVATE
#define SLIM_JSUTIL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* js handle */

#define js_handle_alloc(size)	(slim_handle_alloc(size))
#define js_handle_free(handle)	(slim_handle_free(handle))
#define js_handle_lock(handle)	(slim_handle_lock(handle))
#define js_handle_unlock(handle) (slim_handle_unlock(handle))
#define js_handle_locate(handle) (slim_handle_locate(handle))
#define js_handle_unlocate(handle) (slim_handle_unlocate(handle))

/* ID array */

#define TJSIDList_Initialize(self, container) (TFastArray_Initialize(&(self)->fBase,sizeof(TFixedString)))
#define TJSIDList_Finalize(self) {TFastArray_Finalize(&(self)->fBase);}
#define TJSIDList_MakeEmpty(self) {TFastArray_MakeEmpty(&(self)->fBase);}
#define TJSIDList_IsEmpty(self) (TFastArray_IsEmpty(&(self)->fBase))
#define TJSIDList_Length(self) (TFastArray_Length(&(self)->fBase))
#define TJSIDList_Append(self,item) (TFastArray_AppendOpaque(&(self)->fBase,(slim_opaque)(item)))
#define TJSIDList_GetItem(self,pix) ((TFixedString)TFastArray_GetOpaque(&(self)->fBase,(pix)))
#define TJSIDList_SetItem(self,pix,item) (TFastArray_SetOpaque(&(self)->fBase,(pix),(slim_opaque)(item)))

#define TJSIDList_BeginVisit(self,pix,visit) (TFastArray_BeginVisit(&(self)->fBase,(pix),(visit)))
#define TJSIDList_EndVisit(self,visit) {TFastArray_EndVisit(&(self)->fBase,(visit));}
#define TJSIDList_VisitAt(self,index, visit) ((TFixedString*)TFastArray_VisitAt(&(self)->fBase,(index),(visit)))

/* TJSFunctionList */

#define TJSFunctionList_Initialize(self, container) (TFastArray_Initialize(&(self)->fBase,sizeof(TJSFunction)))
#define TJSFunctionList_Finalize(self) {TFastArray_Finalize(&(self)->fBase);}
#define TJSFunctionList_MakeEmpty(self) {TFastArray_MakeEmpty(&(self)->fBase);}
#define TJSFunctionList_IsEmpty(self) (TFastArray_IsEmpty(&(self)->fBase))
#define TJSFunctionList_Length(self) (TFastArray_Length(&(self)->fBase))
#define TJSFunctionList_Append(self,item) (TFastArray_AppendOpaque(&(self)->fBase,(slim_opaque)(item)))
#define TJSFunctionList_GetItem(self,pix) ((TJSFunction)TFastArray_GetOpaque(&(self)->fBase,(pix)))
#define TJSFunctionList_SetItem(self,pix,item) (TFastArray_SetOpaque(&(self)->fBase,(pix),(slim_opaque)(item)))

#define TJSFunctionList_BeginVisit(self,pix,visit) (TFastArray_BeginVisit(&(self)->fBase,(pix),(visit)))
#define TJSFunctionList_EndVisit(self,visit) {TFastArray_EndVisit(&(self)->fBase,(visit));}
#define TJSFunctionList_VisitAt(self,index, visit) ((TJSFunction*)TFastArray_VisitAt(&(self)->fBase,(index),(visit)))

/* stack structure */

#define TJSSpecStack_Initialize(self, size) (TSpecStack_Initialize(&(self)->fBase, size))
#define TJSSpecStack_Finalize(self) {TSpecStack_Finalize(&(self)->fBase);}
#define TJSSpecStack_Length(self) (TSpecStack_Length(&(self)->fBase))
#define TJSSpecStack_Append(self, item) (TSpecStack_Append(&(self)->fBase, (item)))
#define TJSSpecStack_RemoveLast(self) (TSpecStack_RemoveLast(&(self)->fBase))
#define TJSSpecStack_LockItem(self, i) (TSpecStack_LockItem(&(self)->fBase, (i)))
#define TJSSpecStack_UnlockItem(self, i) (TSpecStack_UnlockItem(&(self)->fBase, (i)))
#define TJSSpecStack_LocateItem(self, i) (TSpecStack_LocateItem(&(self)->fBase, (i)))
#define TJSSpecStack_UnlocateItem(self, i) (TSpecStack_UnlocateItem(&(self)->fBase, (i)))
#define TJSSpecStack_BeginVisit(self,index,visit) (TSpecStack_BeginVisit(&(self)->fBase,(index),&(visit)->fBase))
#define TJSSpecStack_EndVisit(self,visit) (TSpecStack_EndVisit(&(self)->fBase,&(visit)->fBase))
#define TJSSpecStack_VisitAt(self,index,visit) (TSpecStack_VisitAt(&(self)->fBase,(index),&(visit)->fBase))
#define TJSSpecStack_Push(self, item) TSpecStack_Push(&(self)->fBase,(item))
#define TJSSpecStack_Pop(self) TSpecStack_Pop(&(self)->fBase)
#define TJSSpecStack_PeekTop(self) TSpecStack_PeekTop(&(self)->fBase)

/* utility functions for js. */

#define js_abs(x)		SLIM_ABS(x)
#define js_fabs(dbl)	(((dbl) >= 0) ? (dbl) : -(dbl))
#define js_negabs(i)	(((i) > 0) ? -(i) : (i))
#define js_sign(x)		(((x) > 0) ? 1 : (((x) < 0) ? -1 : 0))

#define JS_RAND_MAX			(0x3fffffff)
#define js_random()			(slim_random(JS_RAND_MAX  + 1))

/* i18n */

#define JS_CTYPE_Zs 0x00000001
#define JS_CTYPE_LINETERMINATOR	0x00000002

#define js_i18n_ucs2_isZs(value) (js_i18n_ucs2_ctype(value) & JS_CTYPE_Zs)
#define js_i18n_ucs2_iswhitespace(value) (js_i18n_ucs2_ctype(value) & (JS_CTYPE_Zs|JS_CTYPE_LINETERMINATOR))






SLIM_END_C_LINKAGE
#endif
