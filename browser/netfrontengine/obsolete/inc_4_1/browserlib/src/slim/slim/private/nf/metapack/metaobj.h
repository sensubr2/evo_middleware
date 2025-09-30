/*
	metaobj.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_METAOBJECT_H_PRIVATE
#define SLIM_METAOBJECT_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* MetaObject */

#define SLIM_CONTENT_AVAILMASK	(SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL)

enum {
	SLIM_METAOBJ_STATE_WAITREQ = 0,
	SLIM_METAOBJ_STATE_WAITTYPE,
	SLIM_METAOBJ_STATE_WAITDONE,
	SLIM_METAOBJ_STATE_COMPLETE,
	SLIM_METAOBJ_STATE_ABORTED,
	SLIM_METAOBJ_STATE_ERROR,
	SLIM_METAOBJ_STATEs
};

#define MetaObject_New0(sz)				((TMetaObject)slim_handle_zeroalloc(sz))
#define TMetaObject_Delete0(self)		(slim_handle_free((slim_handle)(self)))
#define TMetaObject_Lock(self)			((iTMetaObject *)slim_handle_lock((slim_handle)(self)))
#define TMetaObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TMetaObject_Locate(self)		((iTMetaObject *)slim_handle_locate((slim_handle)(self)))
#define TMetaObject_Unlocate(self)		(slim_handle_unlocate((slim_handle)(self)))

/* MetaObjectPool */

#define TMetaObjectPool_Arena(self)					((self)->fArena)
#define TMetaObjectPool_NewItem(self, sz)			(TDataArena_NewItem(TMetaObjectPool_Arena(self), (sz)))
#define TMetaObjectPool_RemoveItem(self, pix)		(TDataArena_RemoveItem(TMetaObjectPool_Arena(self), (pix)))
#define TMetaObjectPool_LockItem(self, pix)			(TDataArena_LockItem(TMetaObjectPool_Arena(self), (pix)))
#define TMetaObjectPool_UnlockItem(self, pix)		(TDataArena_UnlockItem(TMetaObjectPool_Arena(self), (pix)))
#define TMetaObjectPool_LocateItem(self, pix)		(TDataArena_LocateItem(TMetaObjectPool_Arena(self), (pix)))
#define TMetaObjectPool_UnlocateItem(self, pix)		(TDataArena_UnlocateItem(TMetaObjectPool_Arena(self), (pix)))
#define TMetaObjectPool_ChainLast(self, pix)		(TDataArena_ChainChildLast(TMetaObjectPool_Arena(self), (self)->fMetaObjectList, (pix)))

/* MetaContent */

#define TMetaContent_Lock(self)			((iTMetaContent *)slim_handle_lock((slim_handle)(self)))
#define TMetaContent_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TMetaContent_Locate(self)		((iTMetaContent *)slim_handle_locate((slim_handle)(self)))
#define TMetaContent_Unlocate(self)		(slim_handle_unlocate((slim_handle)(self)))

/* MetaDocument */

typedef struct TMetaDocEvaluatorSpec_ TMetaDocEvaluatorSpec;

typedef slim_bool (*TMetaDocument_DetermineUseEvaluatorProc)(TMetaDocument self, iTMetaDocument *iself);
typedef void (*TMetaDocEvaluatorSpec_TidyProc)(TMetaDocEvaluatorSpec *self);

struct TMetaDocEvaluator_ {
	TNetDocEvaluator fBase;
	TNetDocProcessorClass fProcessorClass;
};
typedef struct TMetaDocEvaluator_ TMetaDocEvaluator;

struct TMetaDocEvaluatorSpec_ {
	TMetaDocEvaluator *fEvaluator;
	TMetaDocument_DetermineUseEvaluatorProc fDetermineProc;
	TMetaDocEvaluatorSpec_TidyProc fTidyProc;
};

struct TFeedDocEvaluator_ {
	TMetaDocEvaluator fParseEvaluator;	/* base */
	TMetaDocEvaluator fTransformationEvaluator;
};
typedef struct TFeedDocEvaluator_ TFeedDocEvaluator;

#define TMetaDocument_Lock(self)		((iTMetaDocument *)slim_handle_lock((slim_handle)(self)))
#define TMetaDocument_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TMetaDocument_Locate(self)		((iTMetaDocument *)slim_handle_locate((slim_handle)(self)))
#define TMetaDocument_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define MetaDocument_RegisterEvaluator(cls, parser_cls, prc_cls, dtmn_proc)	(MetaDocument_RegisterEvaluatorX((cls),sizeof(TMetaDocEvaluatorSpec),sizeof(TMetaDocEvaluator),(TContentParserClass *)(parser_cls),(prc_cls),(dtmn_proc),slim_nil))
#define MetaDocument_RegisterFeedEvaluator(cls, parser_cls, trans_cls, trans_prc_cls, dtmn_proc)	(MetaDocument_RegisterFeedEvaluatorX((cls),sizeof(TMetaDocEvaluatorSpec),sizeof(TFeedDocEvaluator),(TContentParserClass *)(parser_cls),(TContentParserClass *)(trans_cls),(trans_prc_cls),slim_nil,(dtmn_proc),slim_nil))

/* MetaImage */

typedef struct TMetaImageDecoderClass_ TMetaImageDecoderClass;

typedef slim_bool (*TMetaImage_DetermineUseDecoderProc)(TMetaImage self, iTMetaImage *iself);
typedef void (*TMetaImageDecoderClass_TidyProc)(TMetaImageDecoderClass *self);

struct TMetaImageDecoderClass_ {
	TImageDecoderClass *fImageDecoderClass;
	TMetaImage_DetermineUseDecoderProc fDetermineProc;
	TMetaImageDecoderClass_TidyProc fTidyProc;
};

#define TMetaImage_Lock(self)			((iTMetaImage *)slim_handle_lock((slim_handle)(self)))
#define TMetaImage_Unlock(self)			(slim_handle_unlock((slim_handle)(self)))
#define TMetaImage_Locate(self)			((iTMetaImage *)slim_handle_locate((slim_handle)(self)))
#define TMetaImage_Unlocate(self)		(slim_handle_unlocate((slim_handle)(self)))

#define MetaImage_RegisterDecoder(cls, decoder_cls, dtmn_proc)	(MetaImage_RegisterDecoderX((cls),sizeof(TMetaImageDecoderClass),(TImageDecoderClass *)(decoder_cls),(dtmn_proc),slim_nil))

SLIM_END_C_LINKAGE

#endif
