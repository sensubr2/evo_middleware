/*
	svgnpp.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVGNPP_H_PRIVATE
#define SLIM_WWW_SVGNPP_H_PRIVATE

/*
 * NOTE:
 * this headef file is special svg "private" header.
 * application can include this header file to
 * customize nspluin behaviour.
 * "pacakge" implementation uses this.
 */

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/www/ml/svg/svgnpp.h>
#include <slim/www/ml/svg/svgglue.h> /* TNFSVGPlayer, etc. */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * use SPECIAL16MASK as ARGB16 with MASK.
 * to enable this, need special care on slimPixelMapOptimizePeer().
 */
#define SLIM_SVG_CONFIG_USE_NPP_ARGB16SPECIAL

/*
 * accessors for SVG NPP instance 
 */
#define NPP_NSPlugin_Instance(npp) ((TNSPlugin_Instance *)(npp)->ndata)
#define NPP_AWSEmbedWindow(npp) (NPP_NSPlugin_Instance(npp)->fAWSEmbedWindow)
#define NPP_NPWindow(npp) (NPP_NSPlugin_Instance(npp)->fNPWindow)

/*
 *  TNFSVGPData
 *  SVG plugin instance data
 */
struct TNFSVGPDataClass_ {
	TNFSVGPlayerClass fBase;
	TNFSVGPluginPref* fPref;
};
typedef struct TNFSVGPDataClass_ TNFSVGPDataClass;

struct TNFSVGPData_Debug_ {
	slim_int fTimeLeave;
	slim_int fTimeEnter;
};
typedef struct TNFSVGPData_Debug_ TNFSVGPData_Debug;

struct TNFSVGPData_ {
	TNFSVGPlayer fBase;
	NPP   fNPP;
	uint16	fDisplayMode;
	slim_int fExpire;
#ifdef SLIM_CONFIG_DEBUG
	TNFSVGPData_Debug fDebug;
#endif
};
typedef struct TNFSVGPData_ TNFSVGPData;

/*
 * NPP callbacks : publish to be overriden
 */
NPError svgNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value);
NPError svgNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved);
NPError svgNPP_Destroy(NPP instance, NPSavedData** save);
NPError svgNPP_SetWindow(NPP instance, NPWindow* window);
NPError svgNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable, uint16* stype);
NPError svgNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason);
int32 svgNPP_WriteReady(NPP instance, NPStream* stream);
int32 svgNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer);
void svgNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname);
int16 svgNPP_HandleEvent(NPP instance, void* event);
slim_bool TNSPlugin_StartSVGClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);
void      TNSPlugin_EndSVGClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

/*
 * subclass of TNSPlugin_Class used to plug-in registation.
 */
struct TNSPlugin_SVGClass_ {
	TNSPlugin_Class fBase;
	TSVGTextDraw*   fTextDraw;
	TNFSVGPluginPref* fPref;
#ifdef SLIM_SVG_CONFIG_USE_NPP_ARGB16SPECIAL
	TWWWImageClass  fImageClass;
#endif
};
typedef struct TNSPlugin_SVGClass_ TNSPlugin_SVGClass;

slim_bool TNSPlugin_SVGClass_Init(TNSPlugin_SVGClass *in_class, slim_char* in_mimetype, slim_char* in_suffixes, slim_char* in_file_open_name, TSVGTextDraw* in_draw ,TNFSVGPluginPref* in_pref);
void      TNSPlugin_SVGClass_Tidy(TNSPlugin_SVGClass *in_class);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVGNPP_H_PRIVATE*/

