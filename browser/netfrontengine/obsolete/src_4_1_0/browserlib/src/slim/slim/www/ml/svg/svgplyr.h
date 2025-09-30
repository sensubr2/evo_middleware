/*
	svgplyr.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_PLAYER_H
#define SLIM_WWW_SVG_PLAYER_H


#include <slim/libcore.h>
#include <slim/libcodec.h>
#include <slim/libxml.h>
#include <slim/libeagle.h>
#include <slim/www/ml/svg/svgbase.h>
#include <slim/www/ml/svg/svg.h>
#include <slim/www/ml/svg/svgtypes.h>


SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 *
 * Player API
 *
 */

/* entity is defined in private header */
typedef struct TSVGPlayerClass_  TSVGPlayerClass;
typedef struct TSVGPlayer_ TSVGPlayer;

/* 
 * class initialize / finalize / class injection
 */
SLIM_API TSVGPlayerClass *SVGPlayer_ClassNew(void);
SLIM_API void             SVGPlayer_ClassDelete(TSVGPlayerClass* in_cls);
SLIM_API slim_bool        SVGPlayer_HasQuota(TSVGPlayerClass* in_cls);
SLIM_API slim_int         SVGPlayer_Instances(TSVGPlayerClass* in_cls);

SLIM_API void SVGPlayer_SetPrefSet(TSVGPlayerClass *in_cls, TSVGPrefSet *in_pref);
SLIM_API void SVGPlayer_PrefSet(TSVGPlayerClass *in_cls, TSVGPrefSet *out_pref);
SLIM_API void SVGPlayer_SetXMLReaderClass(TSVGPlayerClass* in_cls, TTextXMLReaderClass* in_cls_given);
SLIM_API void SVGPlayer_SetTextDraw(TSVGPlayerClass* in_cls, TSVGTextDraw* in_draw);
SLIM_API void SVGPlayer_SetWWWImageClass(TSVGPlayerClass* in_cls, TWWWImageClass *in_www_image_class);
SLIM_API void SVGPlayer_SetWWWPixelMapClassPool(TSVGPlayerClass* in_cls, TWWWPixelMapClassPool* in_pool);
SLIM_API slim_bool SVGPlayer_RegisterImageDecoderClass(TSVGPlayerClass* in_cls, slim_int in_content_type, TImageDecoderClass *in_decoder_class);

/* 
 * object initialize / finalize 
 */
SLIM_API TSVGPlayer *SVGPlayer_New(TSVGPlayerClass* in_cls);
SLIM_API void       TSVGPlayer_Delete(TSVGPlayer *self);
SLIM_API void       TSVGPlayer_SetTextDrawContext(TSVGPlayer *self, TSVGTextDrawContext in_dc);
SLIM_API slim_int   TSVGPlayer_SetRootSource(TSVGPlayer *self, TContentSource in_src);

/*
 * state accessors 
 */
SLIM_API slim_int  TSVGPlayer_SetWindowSize(TSVGPlayer *self, slim_int in_width, slim_int in_height, slim_bool in_specified);
SLIM_API void      TSVGPlayer_SetTime(TSVGPlayer *self, slim_int in_time);
SLIM_API void      TSVGPlayer_InvalidateArea(TSVGPlayer *self, TRect* in_rect);
SLIM_API void      TSVGPlayer_InvalidateAreaWhole(TSVGPlayer *self);
SLIM_API void      TSVGPlayer_InvalidArea(TSVGPlayer *self, TRect* out_rect);
SLIM_API slim_bool TSVGPlayer_HasInvalidArea(TSVGPlayer *self);
SLIM_API slim_int  TSVGPlayer_SleepTime(TSVGPlayer *self);
SLIM_API void      TSVGPlayer_ViewportProperties(TSVGPlayer* self, slim_bool* out_fill, TColor* out_color, slim_int* out_opacity);
SLIM_API slim_bool TSVGPlayer_IsTimeProcessing(TSVGPlayer *self);
/* svg main progress */
SLIM_API slim_int TSVGPlayer_Progress(TSVGPlayer *self);

/* rendering */
SLIM_API slim_int  TSVGPlayer_PrepareRendering(TSVGPlayer *self);
SLIM_API slim_int  TSVGPlayer_Render(TSVGPlayer *self, TWWWPixelMap* in_screen, TRect* in_clip, TRect* out_dirty);
SLIM_API void      TSVGPlayer_AbortRendering(TSVGPlayer *self);
SLIM_API slim_bool TSVGPlayer_IsRendering(TSVGPlayer *self);

/* message */
SLIM_API slim_bool TSVGPlayer_HasMessage(TSVGPlayer *self);
SLIM_API void      TSVGPlayer_PeekMessage(TSVGPlayer *self, TSVGMessageItem* out_msg);
SLIM_API void      TSVGPlayer_GetMessage(TSVGPlayer *self, TSVGMessageItem* out_msg);
SLIM_API void      TSVGPlayer_TidyMessage(TSVGPlayer *self, TSVGMessageItem* in_msg);
SLIM_API slim_bool TSVGPlayer_RemandMessage(TSVGPlayer *self, TSVGMessageItem* in_msg);

SLIM_API slim_int  TSVGPlayer_RespondMessage(TSVGPlayer* self, TSVGMessageResponse* in_resp);

/*
 * user interaction
 */

/* uri fragment handling */
SLIM_API slim_int   TSVGPlayer_SetURLFragment(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_svg_request in_req);

/* view */
SLIM_API slim_int  TSVGPlayer_ViewTranslate(TSVGPlayer *self, slim_int in_dx, slim_int in_dy);
SLIM_API void      TSVGPlayer_ViewRotate(TSVGPlayer *self, slim_int in_deg, slim_int in_x, slim_int in_y);
SLIM_API slim_int  TSVGPlayer_ViewScale(TSVGPlayer *self, slim_int in_scale, slim_int in_x, slim_int in_y);
SLIM_API void      TSVGPlayer_ViewIdentity(TSVGPlayer *self);
SLIM_API void      TSVGPlayer_ViewSetTransformFXPH(TSVGPlayer *self, slim_fxp_h in_m00, slim_fxp_h in_m01, slim_fxp_h in_m02, slim_fxp_h in_m10, slim_fxp_h in_m11, slim_fxp_h in_m12);
SLIM_API slim_bool TSVGPlayer_IsViewControllable(TSVGPlayer *self);

/* focus */
enum {
	SLIM_SVG_NAV_UP,
	SLIM_SVG_NAV_UP_RIGHT,
	SLIM_SVG_NAV_RIGHT,
	SLIM_SVG_NAV_DOWN_RIGHT,
	SLIM_SVG_NAV_DOWN,
	SLIM_SVG_NAV_DOWN_LEFT,
	SLIM_SVG_NAV_LEFT,
	SLIM_SVG_NAV_UP_LEFT,
	SLIM_SVG_NAVIGATIONS
};
SLIM_API slim_pix   TSVGPlayer_FindCurrentFocus(TSVGPlayer *self);
SLIM_API slim_pix   TSVGPlayer_FindFirstFocus(TSVGPlayer *self);
SLIM_API slim_pix   TSVGPlayer_FindNextFocus(TSVGPlayer *self, slim_pix in_focus);
SLIM_API slim_pix   TSVGPlayer_FindPrevFocus(TSVGPlayer *self, slim_pix in_focus);
SLIM_API slim_pix	TSVGPlayer_FindTargetFocus(TSVGPlayer *self, slim_pix in_focus, slim_int in_direction);
SLIM_API void       TSVGPlayer_FocusBound(TSVGPlayer *self, slim_pix in_focus, TRect *out_rect);
SLIM_API void       TSVGPlayer_SetCurrentFocus(TSVGPlayer *self, slim_pix in_focus);

/* activation */
SLIM_API slim_int   TSVGPlayer_ActivateFocus(TSVGPlayer *self, slim_pix in_focus);
SLIM_API slim_int   TSVGPlayer_ActivateAccessKey(TSVGPlayer *self, slim_int in_key);

/* ui event notification */
SLIM_API slim_int  TSVGPlayer_PostUIEvent(TSVGPlayer *self, TSVGUIEvent* in_evt);

/*
 * accessors for handle objects 
 */
SLIM_API slim_svg_content TSVGPlayer_RequestContent(TSVGPlayer *self, slim_svg_request in_req);
SLIM_API slim_int         TSVGPlayer_RequestMakeURL(TSVGPlayer *self, slim_svg_request in_req, TFixedString* out_str);
SLIM_API slim_int         TSVGPlayer_RequestMakeTarget(TSVGPlayer *self, slim_svg_request in_req, TFixedString* out_str);
SLIM_API slim_int         TSVGPlayer_RequestGetElementID(TSVGPlayer *self, slim_svg_request in_req);
SLIM_API slim_svg_content TSVGPlayer_RootDocumentContent(TSVGPlayer *self);
SLIM_API TContentSource   TSVGPlayer_ContentSource(TSVGPlayer *self, slim_svg_content in_content);

/* desc */
SLIM_API slim_int TSVGPlayer_MakeDesc(TSVGPlayer *self, TString* out_title);
/* title */
SLIM_API slim_int TSVGPlayer_MakeTitle(TSVGPlayer *self, TString* out_title);

/*
 *
 * NEARLY OBSOLETE : applictions should NOT use following APIs
 *
 */

/*
 * instant model api : will be replaced in future
 */

/* root document reader */
SLIM_API slim_int  TSVGPlayer_ImageSize(TSVGPlayer *self, slim_int *out_width, slim_bool *out_is_width_percent, slim_int *out_height, slim_bool *out_is_height_percent);
SLIM_API void      TSVGPlayer_ViewportTransformFXPH(TSVGPlayer* self, slim_fxp_h* out_m00, slim_fxp_h* out_m01, slim_fxp_h* out_m02, slim_fxp_h* out_m10, slim_fxp_h* out_m11, slim_fxp_h* out_m12);


/* DOM method shortcut */
slim_int TSVGPlayer_BeginElementById(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time);
slim_int TSVGPlayer_EndElementById(TSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time);

/*
 * model api (subject to change...)
 */
struct TSVGDocumentCookie_ {
	slim_svg_content  fContent;
	slim_svg_document fDocument;
	slim_pix          fCurrent;
};
typedef struct TSVGDocumentCookie_ TSVGDocumentCookie;

slim_int TSVGPlayer_StartReadDocument(TSVGPlayer *self, slim_svg_content in_content, TSVGDocumentCookie* out_cookie);
slim_int TSVGPlayer_EndReadDocument(TSVGPlayer *self, slim_svg_content in_content, TSVGDocumentCookie* in_cookie);
slim_int TSVGPlayer_DocumentMakeTitle(TSVGPlayer *self, TSVGDocumentCookie* in_cookie, TString* out_title);

/*
 * utility 
 */
TFixedString TSVGPlayer_MakeResolvedURL(TSVGPlayer *self, slim_svg_content in_referrer, TFixedString in_url);

/*
 * extension
 */
void     TSVGPlayer_ExtContentBound(TSVGPlayer *self, TRect *out_rect);
slim_int TSVGPlayer_ExtNegotiableScreenSize(TSVGPlayer* self, slim_int in_width, slim_bool in_width_given, slim_int in_height, slim_bool in_height_given, slim_int* out_width, slim_int* out_height);

/*
 * fit
 */
enum {
	SLIM_SVG_PAR_FIT_NONE,
	SLIM_SVG_PAR_FIT_MEET,
	SLIM_SVG_PAR_FIT_SLICE,
	SLIM_SVG_PAR_FITS
};
SLIM_API slim_int TSVGPlayer_FitView(TSVGPlayer* self, slim_int in_align, slim_int in_meet_or_slice);

/*
 snaphotTime
 */
SLIM_API slim_int TSVGPlayer_SnapshotTime(TSVGPlayer* self, slim_int *out_time);
slim_int TSVGPlayer_SetCurrentDocTime(TSVGPlayer* self, slim_int in_time);

/*
 * systemLanguage
 */
SLIM_API slim_int TSVGPlayer_SetSystemLanguage(TSVGPlayer *self, slim_char *in_s, slim_int in_len);

/*
 * extensions for Scroll.
 */
slim_int  TSVGPlayer_CurrentViewBox(TSVGPlayer* self, slim_int *out_x, slim_int *out_y, slim_int *out_width, slim_int *out_height);
void	  TSVGPlayer_TransformViewBox(TSVGPlayer* self, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TRect *out_rect);
slim_bool TSVGPlayer_IsZoomedIn(TSVGPlayer *self);

#endif /*SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_PLAYER_H*/
