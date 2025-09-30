/*
	svgdec.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_SVG_H
#define SLIM_CODEC_SVG_H

#include <slim/www/ml/svg/svgplyr.h>
#include <slim/www/ml/svg/svgglue.h>
#include <slim/libinet.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/* a dmmy textdraw impelentation */
struct TEmptyTextDraw_ {
	TSVGTextDraw fBase;
};
typedef struct TEmptyTextDraw_ TEmptyTextDraw;

slim_bool TEmptyTextDraw_Initialize(TEmptyTextDraw* self);
void TEmptyTextDraw_Finalize(TEmptyTextDraw* self);

/*
 * TImageDecoder subclass for svg rendering
 */
typedef struct TSVGDecoderClass_ TSVGDecoderClass;
struct TSVGDecoderClass_ {
	TImageDecoderClass fBase;
	TSVGPlayerClass *fSVGPlayerClass;
	TEmptyTextDraw fTextDraw;
	TSVGTextDrawContext fTextDrawContext;
	THandleContentSourceClass fContentSourceClass;
	TMIMEInfoClass* fMIMEInfoClass;
};

#define SLIM_SVG_DECODER_DEFAULT_WIDTH  (320)
#define SLIM_SVG_DECODER_DEFAULT_HEIGHT (240)

SLIM_API slim_int SVGDecoder_Initialize(TSVGDecoderClass *in_class);
SLIM_API void SVGDecoder_Finalize(TSVGDecoderClass *in_class);

/* these classes are to be set */
#define SVGDecoder_SetXMLReaderClass(in_cls, in_cls_given) SVGPlayer_SetXMLReaderClass((in_cls)->fSVGPlayerClass, (in_cls_given))
#define SVGDecoder_SetWWWPixelMapClassPool(in_cls, in_pool) SVGPlayer_SetWWWPixelMapClassPool((in_cls)->fSVGPlayerClass, (in_pool))
#define SVGDecoder_SetWWWImageClass(in_cls, in_www_image_class) SVGPlayer_SetWWWImageClass((in_cls)->fSVGPlayerClass, (in_www_image_class))
#define SVGDecoder_SetMIMEInfoClass(in_cls, in_mime_info_class) ((in_cls)->fMIMEInfoClass = (in_mime_info_class))
#define SVGDecoder_RegisterImageDecoderClass(in_cls, in_content_type, in_decoder_class) SVGPlayer_RegisterImageDecoderClass((in_cls)->fSVGPlayerClass, (in_content_type), (in_decoder_class))
#define SVGDecoder_SetTextDraw(in_cls, in_draw) SVGPlayer_SetTextDraw((in_cls)->fSVGPlayerClass, (in_draw))
#define SVGDecoder_SetTextDrawContext(in_cls, in_dc) ((in_cls)->fTextDrawContext = (in_dc))
#define SVGDecoder_SetPrefSet(in_cls, in_pref) SVGPlayer_SetPrefSet((in_cls)->fSVGPlayerClass, (in_pref))
#define SVGDecoder_PrefSet(in_cls, out_pref) SVGPlayer_PrefSet((in_cls)->fSVGPlayerClass, (out_pref))

/*
 * export just for testing purpose
 */

TSVGPlayer* TSVGDecoder_SVGPlayer(TImageDecoder self);

#endif /*SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE
#endif
