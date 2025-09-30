/*
	svgnpp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVGNPP_H
#define SLIM_WWW_SVGNPP_H

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/www/ml/svg/svg.h> /* for TSVGTextDraw */
#include <slim/www/npglue.h>
#include <slim/www/ml/svg/svgdec.h> /* for TSVGDecoderClass */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

#define SLIM_SVG_CONTENT_TYPE_CS SLIM_T("image/svg+xml")
#define SLIM_SVG_DEFAULT_SUFFIXES_CS SLIM_T("svg, svgz")
#define SLIM_SVG_DEFAULT_FILE_OPEN_NAME_CS SLIM_T("SVG(*.svg)")

/*
 * TNFSVGPluginPref
 * SVG plugin pref data
 */
struct TNFSVGPluginPref_ {
	TString fSystemLanguage;
	/* more will come */
};
typedef struct TNFSVGPluginPref_ TNFSVGPluginPref;

#define TNFSVGPluginPref_Set(self,name,val) ((self)->name = (val))
SLIM_API void TNFSVGPluginPref_Initialize(TNFSVGPluginPref *self);
SLIM_API void TNFSVGPluginPref_Finalize(TNFSVGPluginPref *self);


/*
 * NSPlug-in API
 */

#ifdef SLIM_CONFIG_USE_NSPLUGIN
SLIM_API slim_bool TNSPlugin_RegisterSVGClass(TNSPlugin *self, TSVGTextDraw* in_draw, TNFSVGPluginPref *in_pref);
slim_bool TNSPlugin_RegisterSVGClassByName(TNSPlugin *self, TSVGTextDraw* in_draw, TNFSVGPluginPref *in_pref, slim_char* in_mimetype, slim_char* in_suffixes, slim_char* in_file_open_name);
#else
#define TNSPlugin_RegisterSVGClass(self, in_draw, in_pref) (slim_true)
#define TNSPlugin_RegisterSVGClassByName(self, in_draw, in_pref, in_mimetype, in_suffixes, in_file_open_name) (slim_ture)
#endif

/*
 * decoder related APIs
 */
SLIM_API slim_bool TBrowser_InitSVGDecoder(TBrowser* self, TSVGDecoderClass* in_class);
SLIM_API void TBrowser_TidySVGDecoder(TBrowser* self, TSVGDecoderClass* in_class);
SLIM_API slim_bool TBrowser_RegisterSVGDecoder(TBrowser* self, TSVGDecoderClass* in_class);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVGNPP_H*/

