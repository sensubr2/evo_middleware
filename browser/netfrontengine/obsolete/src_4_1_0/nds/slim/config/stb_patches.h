/*
	stb_patches.h
	Copyright(c) 2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef STB_PATCHES_H
#define STB_PATCHES_H

/** 
	Sample define 
  	DO NOT USE !
*/
#define STB_PATCHES_xax

#define STB_PATCHES_LINUX_OPTIMIZATION

/** Numpad text entry patch */
/*#define STB_PATCHES_099*/

/** Add eblcmd.c file in ebl librairies */
#define STB_PATCHES_100

/** Patch that allows to use Finish EventHandlingCallbacks */
#define STB_PATCHES_101

/** Use pop up dialogbox from an older Project */
/* LP20090529 Currently disabled - not fully implemented */
/* #define STB_PATCHES_102 */

/** Fixed some compilations and link errors */
#define STB_PATCHES_103

/** Avoid compilation errors when we desactivate BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
#define STB_PATCHES_104

/** Use the WAVE INDIRECT MODE */
#define STB_PATCHES_105

/** Enable the possibility to use custom focus handler */
#define STB_PATCHES_106

/** Password  Skin fix */
#define STB_PATCHES_107

/** Allow us to use an external decoder.
	Add the peers slim_decoder_gfx_xxx.c, they will communicate with the external decoder peers.
	If this patche is not activated you may have some error at the compilation
	Don't forget to activate in config.h the following MACROS:
	SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */
#define STB_PATCHES_108 


/** Customize Focus outlinewidth POLICY <FocusOutlineInside> replace old patch name SLIM_CONFIG_USE_FOCUSOUTLINE_POLICY */
#define STB_PATCHES_111

/** Customize Focus outlinewidth POLICY <FocusOutlineCSSOverwrite> new patch for focus outline policy */
#define STB_PATCHES_112

/** EBL library trace replace old name SLIM_EMBED_NETFRONT_VERSION patch*/
#define STB_PATCHES_113

/** Pixmap patches.
	Fix some problem of refreshing background when scrolling. */
/* LP20090615 Currently disabled - needs additional testing - causes scrolling problems */

/* Add some Macro definitions from rev. 900 of A-7P-014 trunk */
/* rev. 3685 Set correct flag when the pixels are reallocated */
#define STB_PATCHES_114

/* rev. 3445 2008030610000058 Limit the redrawing of the screen */
/* rev. 3533 2008031310000017 Scrolling of a page/ Alphablending problem on scrolling */
#define STB_PATCHES_135

/* rev .3649 2008040410000078 Scrolling of page/slowness on frame context */
#define STB_PATCHES_137





/** Fix compiler problem for the ST40 platforms - center tag position of an element is calculated wrongly
	Already defined in makefile, don't define anymore*/
/* #define SLIM_MHA_STM40_CENTERTAG_PATCH */

/** [Revision 3140 A-7P-014] Fixed the external GIF image decoder so that NetFront builtin Image loading and image corrupted icons can be displayed (ticket# 2008012210000012) */
/* LP20090610 Not needed anymore - also causing a crash */
/* #define STB_PATCHES_116 */

/** [Revision 3155 A-7P-014] Fixed the external PNG image decoder so that NetFront builtin Image loading and image corrupted icons can be displayed (ticket# 2008012210000012)  */
/* LP20090610 Not needed anymore - also causing a crash */
/* #define STB_PATCHES_117 */

/** [Revision 3307 A-7P-014] Added 2 preference entries (and related APIs) to fix ticket #2008012210000012 - Set rectangle and image. */
#define STB_PATCHES_118

/** [Revision 3610 from A-7P-014] Use new preferences to control the display of the frame around an image, the alt text and the loading icon. Fix tickets #2008012210000012 & #2008013110000022 */
#define STB_PATCHES_119

/**DOM Set, get and update attribute value for a button form issue fix*/
#define STB_PATCHES_120

/**Fix the HTTP stream MAX issue, when fMaxStream > SLIM_HTTP_STREAM_MAX_STREAMS, fMaxStream is set to SLIM_HTTP_STREAM_MAX_STREAMS*/
/*#define STB_PATCHES_121*/

/** Added a EZBFront_getCurrentPanel() function to the EBL compatibility code */
#define STB_PATCHES_122

/** Introduced new EBL APIs: EBL_setUserStyleSheet and EBL_loadUserStyleSheet according to OTRS ticket 2008020510000016*/
#define STB_PATCHES_123

/** If we want to load an icon we set in_browser->fPref.fSimpleImagePlaceHolder to 0 in slim_browser_windows.c */
#define STB_PATCHES_124

/** ARGB4444 support */
/*#define STB_PATCHES_125*/

/** Fix pb with SSL: Several Close */
#define STB_PATCHES_126

/** Added a EBL_SetDrawFocusOutlineColor(hEBL self, TColor in_color) function to the EBL code */
#define STB_PATCHES_127

/** Fix use of codetype on plugin declaration, replace SLIM_CONFIG_SUPPORT_CODETYPE in NF34 
	when you activate this patch only (not STB_PATCHES_129) CODETYPE and TYPE are working for html/text and codetype only works for simple-plugin*/
#define STB_PATCHES_128

/** Allow use of external plugin whose mime type is unknown to Netfront
	This patch is specific to STB profile.
	Such problem doesn't appear on EBL standard trunk
	It is a temporary solution. */
#define STB_PATCHES_129

/** [Ticket id 2007101010000011] Alpha color support should be added for font color - Desactivation of SLIM_CONFIG_SUPPORT_ALPHA_HTML inside config.h in order to have the same font color display that in Firefox and IE for the html code : font color="#0FF000F0" Text to display /font - For information SLIM_CONFIG_SUPPORT_ALPHA_HTML is only used in slim_www_util.c where the font color is transformed. */
/* LP20090529 Currently disabled - not fully tested */
/* #define STB_PATCHES_130 */

/** Fix various compilation errors on some compilers with stronger syntax checking like ST20
	additional commas, missing EOF, etc
	sometimes the macro is used are only as place indicator */
#define STB_PATCHES_131

/** [2008021110000022] Focus management --> plug-in
Supporting use atribute tabbable in tags (embed and object). Developed focus handling functionality for Plug-ins. */
#define STB_PATCHES_132

/** Disabling Netfront's internal DNS peer code from slim_peer_dns.c when SLIM_USE_DNSPEER is defined 
    Therefore both STB_PATCHES_133 here and SLIM_USE_DNSPEER in config.h must be defined to disable the Netfront internal DNS peer code.
*/
#define STB_PATCHES_133

/** Disable EBLUtil_FocusHandler_Initialize from compilation so that the client can define its own EBLUtil_FocusHandler_Initialize routine.
	Not elegant solution to be replaced when the EBL */
#ifdef STB_PATCHES_106
#define STB_PATCHES_134
#endif /* STB_PATCHES_106 */ 

/** Activation of flag EZB_USE_HISTORY_MANAGER */
#define STB_PATCHES_138

/** Improve performance when loading pages by increasing the number of decoders and giving some higher minimum sleep time */
#define STB_PATCHES_139

/** Patches for fixed 28 Memory leaks */
#define STB_PATCHES_140

/** Adding TIMING capability to the core - see Makfile.inc USE_TIMING variable */
#define STB_PATCHES_141

/** Improving the performance of the for loop in the JSThread_Progress */
#define STB_PATCHES_142

/** Improving performance by avoiding a realloc when loading content from the socket when content size is smaller than the TCP-Window size */
#define STB_PATCHES_143

/** Improving performance by disabling the DRM checks in the Content check functions.
	This is patch macro just a mere place holder.
	The DRM checks will be enabled automatically if BROWSERLIB_CONFIG_USE_DRM is declared */
#define STB_PATCHES_144

/** Use default skin with flag SLIM_CONFIG_COLOR_ALPHA_OPAQUE - obsolete */
/*#define STB_PATCHES_145*/

/** Use logging functionality */
#define STB_PATCHES_146

/** Change some functions in macros for some performance reasons */
#define STB_PATCHES_147

/** Opaque skins load in file default_style_resolve_le.h */
#define STB_PATCHES_148

/** Fix bug 785, always return parent panel on linuxdfb version if _blank attribute is sent to NF */
#define STB_PATCHES_149

/** Improve Performance */
/*#define STB_PATCHES_150*/

/** Initialize some new parameters in TAWSControlInfo structure */
#define STB_PATCHES_151

/** Add EBL_registerPluginMIMEInfo() function to the EBL Library */
#define STB_PATCHES_152

/** 
	Fix Ticket#: 2009081210000017
	This macro duplicates the data attribute to src attribute 
	in order to be compliant with the Customer Plugin.
*/
/* #define STB_PATCHES_153 */

/** Fix Ticket#: 2009061810000019
	a CDATA section is not parsed and no node is created out of it if the section includes only spaces
*/
#define STB_PATCHES_154

/** Fix memory copy problems in TWWWPixelMap_CopyPartialToSameType()
*/
#define STB_PATCHES_155

/** Prevent compiler warnings about statement with no effect when using SLIM_NSP_DP 
*/
#define STB_PATCHES_156

/** Enables using platform memcpy, memmove, memset, memchr and imemchr(2xmemchr) for better performance*/
#define STB_PATCHES_157

/** Prevent warning about SLIM_CORE_CURRENT_VERSION undefined in brwlib.h - defined later */
#define STB_PATCHES_158

/** Prevent link errors when linking a custom plate library for some targets */
#define  STB_PATCHES_160

/** This patch sets default width and heigth to 0 for embedded objects */
#define  STB_PATCHES_161

/** Fix problem when moving a panel to -x, -y with EBLPanel_move */
#define STB_PATCHES_162

/**
	Fix Global context issue:
	fPlateGlobalContext field is null when it is called at line 1559.
*/
#define STB_PATCHES_163

/** Fix warning in eblglue.h:121 - uninitialized constant values */
#define STB_PATCHES_164

/**	Allow to use the debugJS code when compiling for the release version.*/
#define STB_PATCHES_165

/** Fix User script issue BZ ID 1196 */
#define STB_PATCHES_166

/** This Patch will associate to backspace button a set back history call by default */
#define STB_PATCHES_167

/** Fix for opacity issue (z-index) */
#define STB_PATCHES_168

/** Parameter fHighlightLinkFocused to choose to have a highlight on link focused or not */
#define STB_PATCHES_169

/** Enable a transparent canvas so that the video plane can be seen when the background is transparent */
#define STB_PATCHES_170

/**	This patch prevents multiple definition of some sii_peer time APIs */
#define STB_PATCHES_170a

 /** Support drawing a transparent background */
#define STB_PATCHES_171

/**	Fix for javascript hidden input when a setAttribut occurs */
#define STB_PATCHES_171a

/** Enable the UserScript loading automatically during EBL_initialization*/
#define STB_PATCHES_172

/** Fixes the panel show/hide when the canvas is transparent for the Linux targets */
#define STB_PATCHES_173

/** Improves filling rectangle with TWWWPixmap_FillRectARGB32 using SLIM_COLOR_TRANSPARENT on Linux targets */
#define STB_PATCHES_174 /* should be used with STB_PATCHES_173 */

/** Adds canvas repainting even if the canvas is transparent for the DirectFB targets */
#define STB_PATCHES_175 /* should be used with STB_PATCHES_173 and only on DirectFB targets */


/** Fixes opacity/transparency issue in indirect mode internal offscreen*/
#define STB_PATCHES_176 

/** Reduce the invalidated area on some CSS change operations - performance improvement */
#define STB_PATCHES_179

/** Initial canvas drawing set to fully-transparent black */
#define STB_PATCHES_183

/** Fixing two timers issue - updating in_class->fLastTick when new timer is registered */
#define STB_PATCHES_185

/** Include a header to rename all the pngxxx functions in order to avoid conflicts with the platform's libpng*/
#define STB_PATCHES_186

/** Resize only valid panels */
#define STB_PATCHES_187

/** Reload the main timer with null when the PageDepot has events to process - prevents freezes on slow platforms */
#define STB_PATCHES_189

/** fixes memory leak in EBLCookieManager */
#define STB_PATCHES_199

/** correct return value for empty content in TXMLHttpReqInfo_Status to SLIM_HTTP_CODE_Not_Found */
#define STB_PATCHES_200

/** hbbtv: parse URL for duplicate "?" and replace "?" with "&" */
#define STB_PATCHES_201

/** iplayer: enable content type video/mp4 for stream content */
#define STB_PATCHES_202

/** Crash on exiting NF */
#define STB_PATCHES_203

/** java script: correct user events */
#define STB_PATCHES_204


/** Prevent various errors and warnings for picky compilers like the ST20 one */
/** Already defined in makefile, do not set here */ 
/* #define STB_PATCHES_ST20 */

/** Externalize the offscreen graphical operations */
/* #define STB_EXT_OFFSCREEN */

/** Externalize the alpha blending of the offscreens when in direct mode and using internal offscreens */
/* #define STB_EXT_PWS_BLENDING */

/** Externalize tile blitting operations for the pixmaps when in direct mode */
/* #define STB_EXT_TILE_BLIT */

/** Fill in the avcontrol and videobroadcast plugin area with SLIM_COLOR_TRANSPARENT on paint */
#define STB_PATCH_PAINT_AVAREA_TRANSPARENT

/** Enable code for maintaining the compatibility with the NF353 HBBTV functions */
#define STB_PATCHES_HBBTV_NF353_COMPAT

/** Enable dummy peer functions to be able to compile for an NF353 HbbTV box */
#define STB_PATCHES_HBBTV_BOX_COMPAT


/** 
	Set of patches to use widgets into linux APP peers.
*/
#ifdef SLIM_CONFIG_USE_WIDGET
#define STB_PATCHES_WIDGET
#endif /* SLIM_CONFIG_USE_WIDGET */

/** text is not centralized in the searchbar, according to old NF version,change Macro PLTEXT_DEFAULT_PADDING from 2 to 1 */
#define STB_PATCHES_Bug775

/** Crash after klicking on specific link, just check point before use it ,also fix for bug 826,827, the root cause is lack of support for DIALOGBOX_TYPE_OKCANCEL_PROMPT dialog*/
#define STB_PATCHES_Bug825

/** focus is lost ,during navigation www.spiegel.de*/
#define STB_PATCHES_Bug773


/**
  Enable the wrappers into slim_http_auth.c and browserlib/src/slim/slim/private/inet/inetp.h
  The customer is able to use its own http authentication digest make cred procedure and it can call some static function of Netfront.
 */
#define STB_PATCHES_USE_EXT_DIGEST_PROC

/* Patches related to memory leak, found by Coverity */
#define CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK
#ifdef CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK
#define CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15731_15736
#define CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15730
#define CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15726
#define CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15725

#endif

/* Patches regarding the memory crisis handling */
#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER

/** Enable the "Memory limitation and counting" feature */
#define STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER

#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
/** Fix some functions that access directly the alt memory peer creating 2 calling points to malloc() */
#define STB_PATCHES_110	
#endif /* STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER */

/** Enables the browser to call slimMemoryAltMemoryCrisisHandler() when a memory crisis occurs */
#define STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER

/** Defines various functions in the image depot for pixmap tracking and cleanup */
#define STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
/* the pixmap cleanup depends directly on the alt memory counting peer */
#define STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER
/* Memory crisis mechanism  that will delete image contents of unused/swapped invisible or out of viewport images */
#define STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
/* Disable redownloading and redecoding of images after a memory crisis with a failed cleanup  */
#define SLIM_MEM_CRISIS_FAILED_CHECK
#endif

#endif /*SLIM_CONFIG_USE_ALT_MEMORY_PEER*/
#endif /*SLIM_CONFIG_MEMORY_ALTERNATIVE*/


#endif /*STB_PATCHES_H*/
