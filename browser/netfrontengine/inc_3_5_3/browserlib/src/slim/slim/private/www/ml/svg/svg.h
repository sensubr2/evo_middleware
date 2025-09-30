/*
	svg.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_H_PRIVATE
#define SLIM_WWW_SVG_H_PRIVATE

#include <slim/libcore.h>
#include <slim/www/ml/svg/svg.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

typedef struct TSVGDocument_ TSVGDocument;

/* get a SLIM_SVG_ELEMEMT_* id from a corresponding element token id */
slim_int slim_svg_public_element_id(slim_int in_tkid);

/* slim_pix<TSVGInclItem> */
struct slim_svg_content_ {
	slim_opaque fDummy;
};

/* wrapper to TRequestURLContext */
struct slim_svg_request_ {
	slim_opaque fDummy;
};

slim_svg_content slim_svg_index_content(slim_pix in_item);
slim_pix         slim_svg_content_index(slim_svg_content in_content);

/*
 * handle to TSVGDocument
 */
struct slim_svg_document_ {
	slim_int fDummy;
};

/*
 * handle to TSVGScript
 */
struct slim_svg_script_ {
	slim_int fDummy;
};
typedef struct slim_svg_script_ *slim_svg_script;

struct TSVGScope_ {
	slim_svg_document fDocument;
	slim_pix          fBox;
};
typedef struct TSVGScope_ TSVGScope;

void    TSVGScope_Set(TSVGScope* self, slim_svg_document in_doc, slim_pix in_box);
#define TSVGScope_IsEqual(s0, s1) (((s0)->fDocument == (s1)->fDocument) && ((s0)->fBox == (s1)->fBox))

enum {
	SLIM_SVG_REQUEST_TYPE_IMAGE,
	SLIM_SVG_REQUEST_TYPE_STYLESHEET,
	SLIM_SVG_REQUEST_TYPE_ANCHOR,
	SLIM_SVG_REQUEST_TYPES
};

struct iTRequestURLContext_ {
	slim_int      fRefCount;
	TSVGScope     fCaller;
	TFixedString   fHref;
	TFixedString   fTarget;
	slim_int       fType;
	slim_pix       fStyleSheetEntry;
};

typedef struct iTRequestURLContext_   iTRequestURLContext;
typedef struct iTRequestURLContext_  **TRequestURLContext;

slim_svg_request   RequestURLContext_Handle(TRequestURLContext in_req);
TRequestURLContext RequestURLContext_Entity(slim_svg_request in_handle);

TRequestURLContext RequestURLContext_New(slim_svg_document in_caller, slim_pix in_box, slim_int in_type);
void               TRequestURLContext_AddRef(TRequestURLContext self);
void               TRequestURLContext_Release(TRequestURLContext self);
slim_pix           TRequestURLContext_CallerContext(TRequestURLContext self);
slim_svg_document  TRequestURLContext_CallerDocument(TRequestURLContext self);
void       TRequestURLContext_Caller(TRequestURLContext self, TSVGScope* out_scope);
slim_bool  TRequestURLContext_HasTarget(TRequestURLContext self);
slim_bool  TRequestURLContext_HasHref(TRequestURLContext self);
TFixedString TRequestURLContext_MakeTarget(TRequestURLContext self);
TFixedString TRequestURLContext_MakeHref(TRequestURLContext self);
slim_pix TRequestURLContext_GetBoxPix(TRequestURLContext self);
slim_int TRequestURLContext_Type(TRequestURLContext self);
slim_int TRequestURLContext_CreateHref(TRequestURLContext self, TFixedString in_url);
void TRequestURLContext_SetStyleSheetEntry(TRequestURLContext self, slim_pix in_entry_pix);
slim_pix TRequestURLContext_StyleSheetEntry(TRequestURLContext self);

/*
 *  TImageDecoderClassPool 
 */

#define SLIM_SVG_MAX_IMAGE_DECODERS 8

struct TImageDecoderClassPool_ {		/* cf. TPageImageDecoder */
	TImageDecoderClass *fClass[SLIM_SVG_MAX_IMAGE_DECODERS];
	slim_int fMimeType[SLIM_SVG_MAX_IMAGE_DECODERS]; /* SLIM_MIME_* */
	slim_int fCount;
};
typedef struct TImageDecoderClassPool_ TImageDecoderClassPool;

slim_int ImageDecoder_PoolInitialize(TImageDecoderClassPool *self);
void     ImageDecoder_PoolFinalize(TImageDecoderClassPool *self);
slim_int ImageDecoder_PoolRegisterClass(TImageDecoderClassPool *self, slim_int in_mime_type, TImageDecoderClass *in_decoder_class);
TImageDecoderClass *ImageDecoder_PoolFindClass(TImageDecoderClassPool *self, slim_int in_mime_type);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_H_PRIVATE*/
