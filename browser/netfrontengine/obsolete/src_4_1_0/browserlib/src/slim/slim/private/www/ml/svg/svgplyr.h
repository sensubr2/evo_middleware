/*
	svgplyr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_PLAYER_H_PRIVATE
#define SLIM_WWW_SVG_PLAYER_H_PRIVATE


#include <slim/www/ml/svg/svgplyr.h>
#include <slim/private/www/ml/svg/svgdepot.h>
#include <slim/private/www/ml/svg/svgimake.h>
#include <slim/libwww.h> /* just for outline */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

struct TSVGPlayerClass_ {
	slim_bool fActivated; /* true if instance is created at least once */
	TMemQuota fInstances;
	TSVGResourceDepotClass fDepotClass;
	TSVGImageMakerClass    fMakerClass;
	TImageDecoderClassPool fImageDecoderClasses;
	TSVGPrefSet fPref;

	/* outline class can not be shared: tab-width is different. */
	TPageOutlineClass      fPageOutlineClass;

	/* external classes */
	TTextXMLReaderClass*   fXMLReaderClass;
	TWWWImageClass*        fImageClass;
	TWWWPixelMapClassPool* fPixelMapClassPool;
	TSVGTextDraw*          fTextDraw;

};

struct TSVGPlayer_ {
	/* attribute */
	TSVGPlayerClass*  fClass;
	TTree             fAllocator;
	TMessageQueue     fMessageQueue;
	TSVGResourceDepot fDepot;
	TSVGImageMaker    fMaker;
};

/* activate() is exported just for testing usage. do not use this in app. */
slim_bool SVGPlayer_Activate(TSVGPlayerClass* in_cls);
#define   SVGPlayer_IsActivated(cls) ((cls)->fActivated)
#define TSVGPlayer_Class(self) ((self)->fClass)
void      TSVGPlayer_ViewSetTransform(TSVGPlayer *self, TFXPTransform* in_tm);
slim_bool TSVGPlayer_IsProgressRequired(TSVGPlayer *self);
void      TSVGPlayer_ViewportTransform(TSVGPlayer* self, TFXPTransform* out_tm);
/* just for test ... */
slim_int slim_svg_negotiate_screen_size(slim_fxp in_ow, slim_bool in_ow_given,
										slim_fxp in_oh, slim_bool in_oh_given,
										TFXPQuantity* in_sw,
										TFXPQuantity* in_sh, 
										slim_fxp in_vw,	slim_fxp in_vh,
										slim_bool in_v_given,
										slim_fxp* out_w, slim_fxp* out_h);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_PLAYER_H_PRIVATE*/

