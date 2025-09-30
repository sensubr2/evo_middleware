/*
	metaobj.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAOBJECT_H
#define SLIM_METAOBJECT_H

SLIM_BEGIN_C_LINKAGE

/* MetaObject */

enum {
	SLIM_METAOBJ_TYPE_OBJECT = 0,
	SLIM_METAOBJ_TYPE_CONTENT,
	SLIM_METAOBJ_TYPE_DOCUMENT,
	SLIM_METAOBJ_TYPE_IMAGE,
	SLIM_METAOBJ_TYPEs
};

enum {
	SLIM_METAOBJ_CHECK_REQUESTED = 0,
	SLIM_METAOBJ_CHECK_TYPEAVAIL,
	SLIM_METAOBJ_CHECK_DONE,
	SLIM_METAOBJ_CHECK_COMPLETE,
	SLIM_METAOBJ_CHECK_ABORTED,
	SLIM_METAOBJ_CHECK_ERROR,
	SLIM_METAOBJ_CHECKs
};

typedef struct iTMetaObject_ iTMetaObject;
typedef struct iTMetaObject_ **TMetaObject;

typedef slim_bool (*InitMetaObjProc)(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content);
typedef void (*TidyMetaObjProc)(TMetaObject in_self, iTMetaObject *in_iself);
typedef slim_int (*ProgressMetaObjProc)(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep);
typedef void (*AbortMetaObjProc)(TMetaObject in_self, iTMetaObject *in_iself);
typedef slim_bool (*CheckMetaObjClassProc)(slim_int in_classname);
typedef slim_bool (*CheckMetaObjProc)(TMetaObject self, iTMetaObject *iself, slim_int in_which);

struct TMetaObjectClass_ {
	slim_int fType;
	slim_int fInstanceSize;
	TContentClass *fContentClass;
	TDataArena *fArena;
	slim_pix fProcessorRoot;
	InitMetaObjProc fInitProc;
	TidyMetaObjProc fTidyProc;
	ProgressMetaObjProc fProgressProc;
	AbortMetaObjProc fAbortProc;
	CheckMetaObjClassProc fCheckClassProc;
	CheckMetaObjProc fCheckProc;
};
typedef struct TMetaObjectClass_ TMetaObjectClass;

struct iTMetaObject_ {
	TMetaObjectClass *fClass;
	slim_int fFlag;
	slim_int fState;
	TContentRequest *fRequest;
	slim_opaque fUserData;
};

#define TMetaObject_IsKindOfContent(self)	(TMetaObject_CheckClass((self), SLIM_METAOBJ_TYPE_CONTENT))
#define TMetaObject_IsKindOfDocument(self)	(TMetaObject_CheckClass((self), SLIM_METAOBJ_TYPE_DOCUMENT))
#define TMetaObject_IsKindOfImage(self)		(TMetaObject_CheckClass((self), SLIM_METAOBJ_TYPE_IMAGE))

#define TMetaObject_CheckRequested(self)	(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_REQUESTED))
#define TMetaObject_CheckTypeAvail(self)	(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_TYPEAVAIL))
#define TMetaObject_CheckDone(self)			(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_DONE))
#define TMetaObject_CheckComplete(self)		(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_COMPLETE))
#define TMetaObject_CheckAborted(self)		(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_ABORTED))
#define TMetaObject_CheckError(self)		(TMetaObject_Check((self), SLIM_METAOBJ_CHECK_ERROR))

/* MetaObjectPool */

struct TMetaObjectPoolItem_ {
	TMetaObject fMetaObject;
	slim_opaque fUserData;
};
typedef struct TMetaObjectPoolItem_ TMetaObjectPoolItem;

struct TMetaObjectPool_ {
	TContentClass *fContentClass;
	TDataArena *fArena;
	slim_pix fMetaObjectList;
	slim_int fMetaObjects;
};
typedef struct TMetaObjectPool_ TMetaObjectPool;

#define TMetaObjectPool_MetaObjects(self)	((self)->fMetaObjects)

/* MetaContent */

struct TMetaContentClass_ {
	slim_int fType;
	slim_int fInstanceSize;
	TContentClass *fContentClass;
	TDataArena *fArena;
	slim_pix fProcessorRoot;
	InitMetaObjProc fInitProc;
	TidyMetaObjProc fTidyProc;
	ProgressMetaObjProc fProgressProc;
	AbortMetaObjProc fAbortProc;
	CheckMetaObjClassProc fCheckClassProc;
	CheckMetaObjProc fCheckProc;
};
typedef struct TMetaContentClass_ TMetaContentClass;

struct iTMetaContent_ {
	TMetaContentClass *fClass;
	slim_int fFlag;
	slim_int fState;
	TContentRequest *fRequest;
	slim_opaque fUserData;
	TContent fContent;
};
typedef struct iTMetaContent_ iTMetaContent;
typedef struct iTMetaContent_ **TMetaContent;

#define MetaContent_NewWithRequest(cls,url,l,ch,flg,ref,ud,obj)	(MetaObject_NewWithRequest((TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(TMetaObject *)(obj)))
#define MetaContent_NewWithContent(cls,cont,ud,obj)				(MetaObject_NewWithContent((TMetaObjectClass *)(cls),(cont),(ud),(TMetaObject *)(obj)))
#define TMetaContent_AddHTTPHeader(self,nam,nlen,val,vlen)		(TMetaObject_AddHTTPHeader((TMetaObject)(self), (nam), (nlen), (val), (vlen)))
#define TMetaContent_Delete(self)								(TMetaObject_Delete((TMetaObject)(self)))
#define TMetaContent_Progress(self,sleep)						(TMetaObject_Progress((TMetaObject)(self),(sleep)))
#define TMetaContent_Abort(self)								(TMetaObject_Abort((TMetaObject)(self)))
#define TMetaContent_Check(self,which)							(TMetaObject_Check((TMetaObject)(self), (which)))
#define TMetaContent_UserData(self)								(TMetaObject_UserData((TMetaObject)(self)))

#define TMetaContent_CheckRequested(self)	(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_REQUESTED))
#define TMetaContent_CheckTypeAvail(self)	(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_TYPEAVAIL))
#define TMetaContent_CheckDone(self)		(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_DONE))
#define TMetaContent_CheckComplete(self)	(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_COMPLETE))
#define TMetaContent_CheckAborted(self)		(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_ABORTED))
#define TMetaContent_CheckError(self)		(TMetaContent_Check((self), SLIM_METAOBJ_CHECK_ERROR))

#define TMetaObjectPool_RequestMetaContent(self,cls,url,l,ch,flg,ref,ud,pix)	(TMetaObjectPool_RequestMetaObject((self),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(pix)))
#define TMetaObjectPool_AppendMetaContent(self,cls,cont,ud,pix)					(TMetaObjectPool_AppendMetaObject((self),(TMetaObjectClass *)(cls),(cont),(ud),(pix)))
#define TMetaObjectPool_RedirectMetaContent(self,pix,cls,url,l,ch,flg,ref)		(TMetaObjectPool_RedirectMetaObject((self),(pix),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref)))
#define TMetaObjectPool_ReplaceMetaContent(self,pix,cls,cont)					(TMetaObjectPool_ReplaceMetaObject((self),(pix),(TMetaObjectClass *)(cls),(cont)))

/* MetaDocument */

struct TMetaDocumentClass_ {
	slim_int fType;
	slim_int fInstanceSize;
	TContentClass *fContentClass;
	TDataArena *fArena;
	slim_pix fProcessorRoot;
	InitMetaObjProc fInitProc;
	TidyMetaObjProc fTidyProc;
	ProgressMetaObjProc fProgressProc;
	AbortMetaObjProc fAbortProc;
	CheckMetaObjClassProc fCheckClassProc;
	CheckMetaObjProc fCheckProc;

	TNetDocClass fNetDocClass;
	TNetDocChainClass fNetDocChainClass;
};
typedef struct TMetaDocumentClass_ TMetaDocumentClass;

struct iTMetaDocument_ {
	TMetaDocumentClass *fClass;
	slim_int fFlag;
	slim_int fState;
	TContentRequest *fRequest;
	slim_opaque fUserData;
	TContent fContent;
	TNetDocChain fNetDocChain;
};
typedef struct iTMetaDocument_ iTMetaDocument;
typedef struct iTMetaDocument_ **TMetaDocument;

#define MetaDocument_NewWithRequest(cls,url,l,ch,flg,ref,ud,obj)	(MetaObject_NewWithRequest((TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(TMetaObject *)(obj)))
#define MetaDocument_NewWithContent(cls,cont,ud,obj)				(MetaObject_NewWithContent((TMetaObjectClass *)(cls),(cont),(ud),(TMetaObject *)(obj)))
#define TMetaDocument_AddHTTPHeader(self,nam,nlen,val,vlen)			(TMetaObject_AddHTTPHeader((TMetaObject)(self), (nam), (nlen), (val), (vlen)))
#define TMetaDocument_Delete(self)									(TMetaObject_Delete((TMetaObject)(self)))
#define TMetaDocument_Progress(self,sleep)							(TMetaObject_Progress((TMetaObject)(self),(sleep)))
#define TMetaDocument_Abort(self)									(TMetaObject_Abort((TMetaObject)(self)))
#define TMetaDocument_Check(self,which)								(TMetaObject_Check((TMetaObject)(self), (which)))
#define TMetaDocument_UserData(self)								(TMetaObject_UserData((TMetaObject)(self)))

#define TMetaDocument_Content(self)				(TMetaContent_Content((TMetaContent)(self)))
#define TMetaDocument_ContentType(self)			(TMetaContent_ContentType((TMetaContent)(self)))
#define TMetaDocument_HeaderMIMEType(self)		(TMetaContent_HeaderMIMEType((TMetaContent)(self)))
#define TMetaDocument_ContentDate(self)			(TMetaContent_ContentDate((TMetaContent)(self)))
#define TMetaDocument_ContentETag(self)			(TMetaContent_ContentETag((TMetaContent)(self)))

#define TMetaDocument_CheckRequested(self)	(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_REQUESTED))
#define TMetaDocument_CheckTypeAvail(self)	(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_TYPEAVAIL))
#define TMetaDocument_CheckDone(self)		(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_DONE))
#define TMetaDocument_CheckComplete(self)	(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_COMPLETE))
#define TMetaDocument_CheckAborted(self)	(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_ABORTED))
#define TMetaDocument_CheckError(self)		(TMetaDocument_Check((self), SLIM_METAOBJ_CHECK_ERROR))

#define TMetaDocument_MakeFirstEnclosureURL(self,item,incl,url)		(TMetaDocument_MakeEnclosureURL((self),(item),slim_pix_nil,(incl),(url)))
#define TMetaDocument_MakeNextEnclosureURL(self,item,prev,incl,url)	(TMetaDocument_MakeEnclosureURL((self),(item),(prev),(incl),(url)))

#define TMetaObjectPool_RequestMetaDocument(self,cls,url,l,ch,flg,ref,ud,pix)	(TMetaObjectPool_RequestMetaObject((self),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(pix)))
#define TMetaObjectPool_AppendMetaDocument(self,cls,cont,ud,pix)				(TMetaObjectPool_AppendMetaObject((self),(TMetaObjectClass *)(cls),(cont),(ud),(pix)))
#define TMetaObjectPool_RedirectMetaDocument(self,pix,cls,url,l,ch,flg,ref)		(TMetaObjectPool_RedirectMetaObject((self),(pix),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref)))
#define TMetaObjectPool_ReplaceMetaDocument(self,pix,cls,cont)					(TMetaObjectPool_ReplaceMetaObject((self),(pix),(TMetaObjectClass *)(cls),(cont)))

/* MetaImage */

struct TMetaImageClass_ {
	slim_int fType;
	slim_int fInstanceSize;
	TContentClass *fContentClass;
	TDataArena *fArena;
	slim_pix fProcessorRoot;
	InitMetaObjProc fInitProc;
	TidyMetaObjProc fTidyProc;
	ProgressMetaObjProc fProgressProc;
	AbortMetaObjProc fAbortProc;
	CheckMetaObjClassProc fCheckClassProc;
	CheckMetaObjProc fCheckProc;

	TWWWImageClass *fWWWImageClass;
};
typedef struct TMetaImageClass_ TMetaImageClass;

struct iTMetaImage_ {
	TMetaImageClass *fClass;
	slim_int fFlag;
	slim_int fState;
	TContentRequest *fRequest;
	slim_opaque fUserData;
	TContent fContent;

	slim_int fRequestedWidth;
	slim_int fRequestedHeight;
	TImageDecoder fDecoder;
	slim_int fWidth, fHeight;
	TWWWImage fImage;
};
typedef struct iTMetaImage_ iTMetaImage;
typedef struct iTMetaImage_ **TMetaImage;

#define MetaImage_NewWithRequest(cls,url,l,ch,flg,ref,ud,obj)	(MetaObject_NewWithRequest((TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(TMetaObject *)(obj)))
#define MetaImage_NewWithContent(cls,cont,ud,obj)				(MetaObject_NewWithContent((TMetaObjectClass *)(cls),(cont),(ud),(TMetaObject *)(obj)))
#define TMetaImage_AddHTTPHeader(self,nam,nlen,val,vlen)		(TMetaObject_AddHTTPHeader((TMetaObject)(self), (nam), (nlen), (val), (vlen)))
#define TMetaImage_Delete(self)									(TMetaObject_Delete((TMetaObject)(self)))
#define TMetaImage_Progress(self,sleep)							(TMetaObject_Progress((TMetaObject)(self),(sleep)))
#define TMetaImage_Abort(self)									(TMetaObject_Abort((TMetaObject)(self)))
#define TMetaImage_Check(self,which)							(TMetaObject_Check((TMetaObject)(self), (which)))
#define TMetaImage_UserData(self)								(TMetaObject_UserData((TMetaObject)(self)))

#define TMetaImage_Content(self)			(TMetaContent_Content((TMetaContent)(self)))
#define TMetaImage_ContentType(self)		(TMetaContent_ContentType((TMetaContent)(self)))
#define TMetaImage_HeaderMIMEType(self)		(TMetaContent_HeaderMIMEType((TMetaContent)(self)))
#define TMetaImage_ContentDate(self)		(TMetaContent_ContentDate((TMetaContent)(self)))
#define TMetaImage_ContentETag(self)		(TMetaContent_ContentETag((TMetaContent)(self)))

#define TMetaImage_CheckRequested(self)	(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_REQUESTED))
#define TMetaImage_CheckTypeAvail(self)	(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_TYPEAVAIL))
#define TMetaImage_CheckDone(self)		(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_DONE))
#define TMetaImage_CheckComplete(self)	(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_COMPLETE))
#define TMetaImage_CheckAborted(self)	(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_ABORTED))
#define TMetaImage_CheckError(self)		(TMetaImage_Check((self), SLIM_METAOBJ_CHECK_ERROR))

#define TMetaObjectPool_RequestMetaImage(self,cls,url,l,ch,flg,ref,ud,pix)	(TMetaObjectPool_RequestMetaObject((self),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref),(ud),(pix)))
#define TMetaObjectPool_AppendMetaImage(self,cls,cont,ud,pix)				(TMetaObjectPool_AppendMetaObject((self),(TMetaObjectClass *)(cls),(cont),(ud),(pix)))
#define TMetaObjectPool_RedirectMetaImage(self,pix,cls,url,l,ch,flg,ref)	(TMetaObjectPool_RedirectMetaObject((self),(pix),(TMetaObjectClass *)(cls),(url),(l),(ch),(flg),(ref)))
#define TMetaObjectPool_ReplaceMetaImage(self,pix,cls,cont)					(TMetaObjectPool_ReplaceMetaObject((self),(pix),(TMetaObjectClass *)(cls),(cont)))

/* MetaObjectHandler */

typedef struct TMetaObjectHandler_ TMetaObjectHandler;

typedef slim_int (*MetaObjectHandler_HandleProc)(TMetaObjectHandler *in_handler, TContent in_content, TBrowserPane *in_pane);

struct TMetaObjectHandler_ {
	TContentHandlerClass *fContentHandlerClass;
	TMetaObjectPool *fMetaObjectPool;
	TMetaObjectClass *fMetaObjectClass;
	TBrowser *fBrowser;
	MetaObjectHandler_HandleProc fHandleProc;
};

typedef TMetaObjectHandler TMetaDocumentHandler;
typedef MetaObjectHandler_HandleProc MetaDocumentHandler_HandleProc;

#define TMetaDocumentHandler_MetaObjectPool(self)				((self)->fMetaObjectPool)
#define TMetaDocumentHandler_MetaDocumentClass(self)			((TMetaDocumentClass *)(self)->fMetaObjectClass)
#define TMetaDocumentHandler_Initialize(self, br, pool, cls)	(TMetaObjectHandler_Initialize((TMetaObjectHandler *)(self),(br),(pool),(TMetaObjectClass *)(cls)))
#define TMetaDocumentHandler_Finalize(self)						(TMetaObjectHandler_Finalize((TMetaObjectHandler *)(self)))
#define TMetaDocumentHandler_SetHandleProc(self, proc)			((self)->fHandleProc = (proc))

SLIM_END_C_LINKAGE

#endif
