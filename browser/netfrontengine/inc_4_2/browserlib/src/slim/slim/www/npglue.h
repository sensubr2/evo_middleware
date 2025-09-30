/*
	npglue.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NPGLUE_H
#define SLIM_NPGLUE_H

SLIM_BEGIN_C_LINKAGE

/* we need the TOIPFInstance for being able to fire events at plugin objects */
#include <slim/hbbtv/oipfpeer_oipfinstance.h>

/************************************************************************/
/*						Netscape Plug-in SDK							*/
/************************************************************************/

/*----------------------------------------------------------------------*/
/*                   Definition of Basic Types                          */
/*----------------------------------------------------------------------*/

#ifndef UINT16_DEFINED
#define UINT16_DEFINED

typedef unsigned long uint32;
typedef unsigned short uint16;
typedef unsigned char uint8;

typedef signed long int32;
typedef signed short int16;
typedef signed char int8;
#endif

#ifndef FALSE
#define FALSE (0)
#endif
#ifndef TRUE
#define TRUE (1)
#endif
#ifndef NULL
#define NULL (0L)
#endif

typedef unsigned char	NPBool;
typedef void*			NPEvent;
typedef int16			NPError;
typedef int16			NPReason;
typedef char*			NPMIMEType;

/*----------------------------------------------------------------------*/
/*                   Structures and definitions                         */
/*----------------------------------------------------------------------*/

/*
 *  NPP is a plug-in's opaque instance handle
 */
typedef struct _NPP
{
    void*	pdata;			/* plug-in private data */
    void*	ndata;			/* netscape private data */
} NPP_t;

typedef NPP_t*  NPP;


typedef struct _NPStream
{
    void*		pdata;		/* plug-in private data */
    void*		ndata;		/* netscape private data */
    const char*		url;
    uint32		end;
    uint32		lastmodified;
    void*		notifyData;
} NPStream;


typedef struct _NPByteRange
{
    int32	offset;			/* negative offset means from the end */
    uint32	length;
    struct _NPByteRange* next;
} NPByteRange;


typedef struct _NPSavedData
{
    int32	len;
    void*	buf;
} NPSavedData;


typedef struct _NPRect
{
    uint16	top;
    uint16	left;
    uint16	bottom;
    uint16	right;
} NPRect;

/*
 * List of variable names for which NPP_GetValue shall be implemented
 */
typedef enum {
  NPPVpluginNameString = 1,
  NPPVpluginDescriptionString,
  NPPVpluginWindowBool,
  NPPVpluginTransparentBool,
/* NF3 extension */
  NPPVpluginNF3DirectConnect = 100,
  NPPVNF3WindowBool = 102
	  /* ATTENTION: ST20 compiler does not like "," after the last struct member! */
#ifdef SLIM_CONFIG_USE_MEDIA
  ,NPPVNFBMIFuncs,
  NPPVNFBMIFuncsUserData
#endif /* SLIM_CONFIG_USE_MEDIA */
} NPPVariable;

/*
 * List of variable names for which NPN_GetValue is implemented by Mozilla
 */
typedef enum {
  NPNVxDisplay = 1,
  NPNVxtAppContext,
    NPNVnetscapeWindow,
  NPNVjavascriptEnabledBool,
  NPNVasdEnabledBool,
  NPNVisOfflineBool,
/* NF3 extension */
  NPNVNF3Funcs = 101,
  NPNVNF3WindowBool = 102	/* obsolete */
	  /* ATTENTION: ST20 compiler does not like "," after the last struct member! */
#ifdef SLIM_CONFIG_USE_MEDIA
  ,NPNVNFBMBFuncs,
  NPNVNFBMBFuncsUserData
#endif /* SLIM_CONFIG_USE_MEDIA */
} NPNVariable;

/*
 * The type of a NPWindow - it specifies the type of the data structure
 * returned in the window field.
 */
typedef enum {
    NPWindowTypeWindow = 1,
    NPWindowTypeDrawable
} NPWindowType;

typedef struct _NPWindow 
{
    void*	window;		/* Platform specific window handle */
    uint32	x;			/* Position of top left corner relative */
    uint32	y; 			/*	to a netscape page.					*/
    uint32	width;		/* Maximum window size */
    uint32	height;
    NPRect	clipRect;	/* Clipping rectangle in port coordinates */
						/* Used by MAC only.                      */
#ifdef XP_UNIX
    void *	ws_info;	/* Platform-dependent additonal data */
#endif /* XP_UNIX */
    NPWindowType type;  /* Is this a window or a drawable? */
} NPWindow;


typedef struct _NPFullPrint
{
    NPBool	pluginPrinted;	/* Set TRUE if plugin handled fullscreen */
							/*	printing							 */
    NPBool	printOne;		/* TRUE if plugin should print one copy  */
							/*	to default printer					 */
    void*	platformPrint;	/* Platform-specific printing info */
} NPFullPrint;

typedef struct _NPEmbedPrint
{
    NPWindow	window;
    void*	platformPrint;	/* Platform-specific printing info */
} NPEmbedPrint;

typedef struct _NPPrint
{
    uint16	mode;						/* NP_FULL or NP_EMBED */
    union
    {
		NPFullPrint		fullPrint;		/* if mode is NP_FULL */
		NPEmbedPrint	embedPrint;		/* if mode is NP_EMBED */
    } print;
} NPPrint;

typedef void *NPRegion;

/*
 * Values for mode passed to NPP_New:
 */
#define NP_EMBED		1
#define NP_FULL			2
#ifdef SLIM_CONFIG_USE_OBJECT_DATA_OVERWRITING
#define NP_ATTRIBUTECHANGE	4
#endif
/*
 * Values for stream type passed to NPP_NewStream:
 */
#define NP_NORMAL		1
#define NP_SEEK			2
#define NP_ASFILE		3
#define NP_ASFILEONLY		4

#define NP_MAXREADY	(((unsigned)(~0)<<1)>>1)

#ifdef STB_PATCHES_194
 /*
 * Values for state of attribute changing passed to NPP_AttributeChanging:
*/
#define NP_ACSTARTED		1
#define NP_ACFINISHED		2
#endif


/*----------------------------------------------------------------------*/
/*                   Error and Reason Code definitions                  */
/*----------------------------------------------------------------------*/

/*
 *	Values of type NPError:
 */
#define NPERR_BASE							0
#define NPERR_NO_ERROR						(NPERR_BASE + 0)
#define NPERR_GENERIC_ERROR					(NPERR_BASE + 1)
#define NPERR_INVALID_INSTANCE_ERROR		(NPERR_BASE + 2)
#define NPERR_INVALID_FUNCTABLE_ERROR		(NPERR_BASE + 3)
#define NPERR_MODULE_LOAD_FAILED_ERROR		(NPERR_BASE + 4)
#define NPERR_OUT_OF_MEMORY_ERROR			(NPERR_BASE + 5)
#define NPERR_INVALID_PLUGIN_ERROR			(NPERR_BASE + 6)
#define NPERR_INVALID_PLUGIN_DIR_ERROR		(NPERR_BASE + 7)
#define NPERR_INCOMPATIBLE_VERSION_ERROR	(NPERR_BASE + 8)
#define NPERR_INVALID_PARAM 				(NPERR_BASE + 9)
#define NPERR_INVALID_URL 					(NPERR_BASE + 10)
#define NPERR_FILE_NOT_FOUND 				(NPERR_BASE + 11)
#define NPERR_NO_DATA		 				(NPERR_BASE + 12)
#define NPERR_STREAM_NOT_SEEKABLE			(NPERR_BASE + 13)

/*
 *	Values of type NPReason:
 */
#define NPRES_BASE                      	0
#define NPRES_DONE			               	(NPRES_BASE + 0)
#define NPRES_NETWORK_ERR               	(NPRES_BASE + 1)
#define NPRES_USER_BREAK                	(NPRES_BASE + 2)


/*----------------------------------------------------------------------*/
/*                   Function Prototypes                                */
/*----------------------------------------------------------------------*/

#define NP_LOADDS

/*
 * NPP_* functions are provided by the plugin and called by the navigator.
 */

NPError               	NPP_Initialize(void);
void                  	NPP_Shutdown(void);
NPError     NP_LOADDS	NPP_New(NPMIMEType pluginType, NPP instance,
								uint16 mode, int16 argc, char* argn[],
								char* argv[], NPSavedData* saved);
NPError     NP_LOADDS	NPP_Destroy(NPP instance, NPSavedData** save);
NPError     NP_LOADDS	NPP_SetWindow(NPP instance, NPWindow* window);
NPError     NP_LOADDS	NPP_NewStream(NPP instance, NPMIMEType type,
									  NPStream* stream, NPBool seekable,
									  uint16* stype);
NPError     NP_LOADDS	NPP_DestroyStream(NPP instance, NPStream* stream,
										  NPReason reason);
int32       NP_LOADDS	NPP_WriteReady(NPP instance, NPStream* stream);
int32       NP_LOADDS	NPP_Write(NPP instance, NPStream* stream, int32 offset,
								  int32 len, void* buffer);
void        NP_LOADDS	NPP_StreamAsFile(NPP instance, NPStream* stream,
										 const char* fname);
void        NP_LOADDS	NPP_Print(NPP instance, NPPrint* platformPrint);
int16                 	NPP_HandleEvent(NPP instance, void* event);
void                 	NPP_URLNotify(NPP instance, const char* url,
									  NPReason reason, void* notifyData);


#ifdef STB_PATCHES_194
void					NPP_AttributeChange(NPP instance, uint16 state);
#endif

/*
 * NPN_* functions are provided by the navigator and called by the plugin.
 */
 
void        	NPN_Version(int* plugin_major, int* plugin_minor,
							int* netscape_major, int* netscape_minor);
NPError     	NPN_GetURLNotify(NPP instance, const char* url,
								 const char* target, void* notifyData);
NPError     	NPN_GetURL(NPP instance, const char* url,
						   const char* target);
NPError     	NPN_PostURLNotify(NPP instance, const char* url,
								  const char* target, uint32 len,
								  const char* buf, NPBool file,
								  void* notifyData);
NPError     	NPN_PostURL(NPP instance, const char* url,
							const char* target, uint32 len,
							const char* buf, NPBool file);
NPError     	NPN_RequestRead(NPStream* stream, NPByteRange* rangeList);
NPError     	NPN_NewStream(NPP instance, NPMIMEType type,
							  const char* target, NPStream** stream);
int32       	NPN_Write(NPP instance, NPStream* stream, int32 len,
						  void* buffer);
NPError    		NPN_DestroyStream(NPP instance, NPStream* stream,
								  NPReason reason);
void        	NPN_Status(NPP instance, const char* message);
const char* 	NPN_UserAgent(NPP instance);
void*       	NPN_MemAlloc(uint32 size);
void        	NPN_MemFree(void* ptr);
uint32      	NPN_MemFlush(uint32 size);
void			NPN_ReloadPlugins(NPBool reloadPages);

/* java dummy types */
typedef void *JRIEnv;
typedef void *jref;
JRIEnv*     NPN_GetJavaEnv(void);
jref      NPN_GetJavaPeer(NPP instance);
NPError     NPN_GetValue(NPP instance, NPNVariable variable,
               void *value);
NPError     NPN_SetValue(NPP instance, NPPVariable variable,
               void *value);
void    NPN_InvalidateRect(NPP instance, NPRect *invalidRect);
void    NPN_InvalidateRegion(NPP instance, NPRegion invalidRegion);
void    NPN_ForceRedraw(NPP instance);

#if 0
typedef void (*NPP_InitializeUPP)(void); /* Ugh!: original Netscape Plug-In SDK */
#else
typedef NPError (*NPP_InitializeUPP)(void);
#endif
typedef void (*NPP_ShutdownUPP)(void);
typedef NPError	(*NPP_NewUPP)(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved);
typedef NPError	(*NPP_DestroyUPP)(NPP instance, NPSavedData** save);
typedef NPError	(*NPP_SetWindowUPP)(NPP instance, NPWindow* window);
typedef NPError	(*NPP_NewStreamUPP)(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable, uint16* stype);
typedef NPError	(*NPP_DestroyStreamUPP)(NPP instance, NPStream* stream, NPReason reason);
typedef int32 (*NPP_WriteReadyUPP)(NPP instance, NPStream* stream);
typedef int32 (*NPP_WriteUPP)(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer);
typedef void (*NPP_StreamAsFileUPP)(NPP instance, NPStream* stream, const char* fname);
typedef void (*NPP_PrintUPP)(NPP instance, NPPrint* platformPrint);
typedef int16 (*NPP_HandleEventUPP)(NPP instance, void* event);
typedef void (*NPP_URLNotifyUPP)(NPP instance, const char* url, NPReason reason, void* notifyData);
typedef NPError (*NPP_GetValueUPP)(NPP instance, NPPVariable variable, void *ret_alue);
typedef NPError (*NPP_SetValueUPP)(NPP instance, NPNVariable variable, void *ret_alue);
#ifdef STB_PATCHES_194
typedef void	(*NPP_AttributeChangeUPP) (NPP instance, uint16 state);
#endif
typedef NPError	(*NPN_GetURLNotifyUPP)(NPP instance, const char* url, const char* window, void* notifyData);
typedef NPError (*NPN_PostURLNotifyUPP)(NPP instance, const char* url, const char* window, uint32 len, const char* buf, NPBool file, void* notifyData);
typedef NPError	(*NPN_GetURLUPP)(NPP instance, const char* url, const char* window);
typedef NPError (*NPN_PostURLUPP)(NPP instance, const char* url, const char* window, uint32 len, const char* buf, NPBool file);
typedef NPError	(*NPN_RequestReadUPP)(NPStream* stream, NPByteRange* rangeList);typedef NPError	(*NPN_NewStreamUPP)(NPP instance, NPMIMEType type, const char* window, NPStream** stream);
typedef int32 (*NPN_WriteUPP)(NPP instance, NPStream* stream, int32 len, void* buffer);
typedef NPError (*NPN_DestroyStreamUPP)(NPP instance, NPStream* stream, NPReason reason);
typedef void (*NPN_StatusUPP)(NPP instance, const char* message);
typedef const char*	(*NPN_UserAgentUPP)(NPP instance);
typedef void* (*NPN_MemAllocUPP)(uint32 size);
typedef void (*NPN_MemFreeUPP)(void* ptr);
typedef uint32 (*NPN_MemFlushUPP)(uint32 size);
typedef void (*NPN_ReloadPluginsUPP)(NPBool reloadPages);
typedef JRIEnv* (*NPN_GetJavaEnvUPP)(void);
typedef jref (*NPN_GetJavaPeerUPP)(NPP instance);
typedef NPError (*NPN_GetValueUPP)(NPP instance, NPNVariable variable, void *ret_alue);
typedef NPError (*NPN_SetValueUPP)(NPP instance, NPPVariable variable, void *ret_alue);
typedef void (*NPN_InvalidateRectUPP)(NPP instance, NPRect *rect);
typedef void (*NPN_InvalidateRegionUPP)(NPP instance, NPRegion region);
typedef void (*NPN_ForceRedrawUPP)(NPP instance);

typedef struct _NPPluginFuncs {
    uint16 size;
    uint16 version;
    NPP_NewUPP newp;
    NPP_DestroyUPP destroy;
    NPP_SetWindowUPP setwindow;
    NPP_NewStreamUPP newstream;
    NPP_DestroyStreamUPP destroystream;
    NPP_StreamAsFileUPP asfile;
    NPP_WriteReadyUPP writeready;
    NPP_WriteUPP write;
    NPP_PrintUPP print;
    NPP_HandleEventUPP event;
    NPP_URLNotifyUPP urlnotify;
    void *javaClass;
    NPP_GetValueUPP getvalue;
    NPP_SetValueUPP setvalue;
#ifdef STB_PATCHES_194
    NPP_AttributeChangeUPP attributechange;
#endif
} NPPluginFuncs;

typedef struct _NPNetscapeFuncs {
    uint16 size;
    uint16 version;
    NPN_GetURLUPP geturl;
    NPN_PostURLUPP posturl;
    NPN_RequestReadUPP requestread;
    NPN_NewStreamUPP newstream;
    NPN_WriteUPP write;
    NPN_DestroyStreamUPP destroystream;
    NPN_StatusUPP status;
    NPN_UserAgentUPP uagent;
    NPN_MemAllocUPP memalloc;
    NPN_MemFreeUPP memfree;
    NPN_MemFlushUPP memflush;
    NPN_ReloadPluginsUPP reloadplugins;
    NPN_GetJavaEnvUPP getJavaEnv;
    NPN_GetJavaPeerUPP getJavaPeer;
    NPN_GetURLNotifyUPP geturlnotify;
    NPN_PostURLNotifyUPP posturlnotify;
    NPN_GetValueUPP getvalue;
    NPN_SetValueUPP setvalue;
    NPN_InvalidateRectUPP invalidaterect;
    NPN_InvalidateRegionUPP invalidateregion;
    NPN_ForceRedrawUPP forceredraw;
} NPNetscapeFuncs;

/************************************************************************/
/*							NetFront Plug-in							*/
/************************************************************************/

typedef struct TNSPlugin_Class_ TNSPlugin_Class;

typedef void (*slim_embed_timer_proc)(NPP instance);
typedef slim_bool (*slim_embed_class_init_proc)(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);
typedef void (*slim_embed_class_fin_proc)(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

struct TNSPlugin_ClassClass_ {
	slim_int fDummy;
};
typedef struct TNSPlugin_ClassClass_ TNSPlugin_ClassClass;

#define SLIM_NSPLUGIN_CLSFLG_CONSUME_STREAM	0x00000001 /* consume content on NPP_Write */
#ifdef SLIM_CONFIG_USE_MEDIA
#define SLIM_NSPLUGIN_CLSFLG_MEDIA_PLUGIN	0x00000002 /* identify media plugin */
#endif /* SLIM_CONFIG_USE_MEDIA */

/* plugin's class */
struct TNSPlugin_Class_ {
	slim_int fSize;
	slim_int fFlag;
	TString fName;
	TString fDescription;
	TString fMIMEType;
	TString fSuffixes;
	TString fClassID;
	TString fFileOpenName;
	slim_embed_class_init_proc fClassInitProc;
	slim_embed_class_fin_proc fClassFinProc;
	NPPluginFuncs fNPPFuncs;
	slim_opaque fNPShutProc;
	TFixedString fDLLName;
	slim_opaque fDLL;
	slim_pix fMIMETypeRootPix;
	slim_pix fClassIDRootPix;
	slim_pix fNDCObjectObsolete; /* obsolete */
	slim_opaque fUserData;
};

/* plugin's instance */
struct TNSPlugin_Instance_ {
	NPP fNPInstance;
	slim_int fFlag;
	TAWSEmbedWindow fAWSEmbedWindow;
	slim_opaque fCompatWindow;
	TNSPlugin *fNSPlugin;
	TBrowserPane *fBrowserPane;
	slim_pix fNPInstancePix;
	slim_embed_timer_proc fTimerProc;
	slim_int fHZ;
	slim_int fExpire;
	NPWindow *fNPWindow;
	slim_char *fAttr;
	slim_int fArgc;
	slim_char **fArgn;
	slim_char **fArgv;
	slim_bool fHidden;
	slim_int fX;
	slim_int fY;
	slim_int fWidth;
	slim_int fHeight;
#ifdef SLIM_CONFIG_USE_MEDIA
	slim_int fIntrinsicWidth;
	slim_int fIntrinsicHeight;
#endif
	slim_pix fPageEmbedPix;
	slim_pix fNDCObject;
	slim_pix fNDCObjectList;
	slim_int fCursorShape;
	slim_opaque fCursorUserData;
	TOIPFInstanceID fOIPFInstanceID;
};
typedef struct TNSPlugin_Instance_ TNSPlugin_Instance;

/* plugin's stream */
struct TNSPlugin_Stream_ {
	NPStream fNPStream;	/* This point may not be compacted. */
	TPageDepot *fPageDepot;
	slim_pix fInclusion;
};
typedef struct TNSPlugin_Stream_ TNSPlugin_Stream;

/* mimetype */

#define SLIM_NSPLUGIN_MIMETYPE_DISABLED 0x00000001
#define SLIM_NSPLUGIN_MIMETYPE_USE_ANYPARSER 0x00000002

struct TNSPlugin_MIMEType_ {
	slim_int fFlag;
	TFixedString fMIMEType;
	TFixedString fSuffixes;
	TString fDescription;
	slim_pix fExtHandlerPix;
	slim_pix fClassPix;
};
typedef struct TNSPlugin_MIMEType_ TNSPlugin_MIMEType;

/* classid */

#define SLIM_NSPLUGIN_CLASSID_DISABLED 0x00000001

struct TNSPlugin_ClassID_ {
	slim_int fFlag;
	TFixedString fClassID;
};
typedef struct TNSPlugin_ClassID_ TNSPlugin_ClassID;

/* register plugin class */
slim_bool TNSPlugin_RegisterClass(TNSPlugin *self, TNSPlugin_Class *in_class);
TAWSEmbedInterface *NPN_AWSEmbedInterface(NPP instance);
void NPN_SetTimer(NPP instance, int32 in_hz, slim_embed_timer_proc in_proc);
#ifdef STB_PATCHES_190b
slim_int NPN_GetTimer(NPP instance);
#endif /* STB_PATCHES_190b */
void NPN_KillTimer(NPP instance);
void *NPN_LockStream(NPP instance, NPStream *stream, int32 *out_len);
void NPN_UnlockStream(NPP instance, NPStream *stream);
TBrowserPane *NPN_BrowserPane(NPP instance);
TContent NPN_StreamContent(NPP instance, NPStream *stream);
TStreamContent NPN_StreamStreamContent(NPP instance, NPStream *stream);
TURLString NPN_PaneURL(NPP instance);

#ifdef STB_PATCHES_CLEAN_URL
TURLString NPN_UnescapePaneURL(NPP instance);
#endif /*STB_PATCHES_CLEAN_URL*/

TURLString NPN_BaseURL(NPP instance);
TBrowserPref *NPN_BrowserPref(NPP instance);
TNSPlugin_Class *NPN_LockClass(NPP instance);
void NPN_UnlockClass(NPP instance);
TBrowser *NPN_Browser(NPP instance);
slim_opaque NPN_GetClassUserData(NPP instance);
slim_int NPN_ArchCharSet(NPP instance);

#define APA_AWSEmbedInterface NPN_AWSEmbedInterface
#define APA_SetTimer NPN_SetTimer
#ifdef STB_PATCHES_190b
#define APA_GetTimer NPN_GetTimer
#endif /* STB_PATCHES_190b */
#define APA_KillTimer NPN_KillTimer
#define APA_LockStream NPN_LockStream
#define APA_UnlockStream NPN_UnlockStream
#define APA_BrowserPane NPN_BrowserPane
#define APA_StreamContent NPN_StreamContent
#define APA_StreamStreamContent NPN_StreamStreamContent
#define APA_PaneURL NPN_PaneURL
#ifdef STB_PATCHES_CLEAN_URL
#define APA_SafePaneURL NPN_UnescapePaneURL
#endif /*STB_PATCHES_CLEAN_URL*/
#define APA_BaseURL NPN_BaseURL
#define APA_EmbedURL NPN_Embed_URL
#define APA_BrowserPref NPN_BrowserPref
#define APA_LockClass NPN_LockClass
#define APA_UnlockClass NPN_UnlockClass
#define APA_Browser NPN_Browser
#define APA_GetClassUserData NPN_GetClassUserData
#define APA_ArchCharSet NPN_ArchCharSet

char* APA_MakePaneURL(NPP instance);
char* APA_MakeBaseURL(NPP instance);
char* APA_MakeProxyHost(NPP instance);
char* APA_MakeNoProxyHosts(NPP instance);
NPBool APA_GetUseProxy(NPP instance);
uint32 APA_GetProxyHTTPPort(NPP instance);
uint32 APA_GetProxyHTTPSPort(NPP instance);
NPBool APA_GetUseHTTP11OverProxy(NPP instance);

/* wrapper function for AWSEmbedInterface */

TAWSFont APA_FindFont(NPP instance, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
void APA_ForgetFont(NPP instance, TAWSFont in_font);
void APA_DrawText(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TAWSFont in_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset, 
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
	TColor in_color);
void APA_FillRect(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
void APA_BitBlt(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
	TRect *in_r, slim_int in_src_x, slim_int in_src_y);
void APA_InvalRect(NPP instance, TAWSEmbedWindow in_window, TRect *in_r);
void APA_UpdateWindow(NPP instance, TAWSEmbedWindow in_window);

slim_int APA_MakePluginURL(NPP instance, TURLString *out_url, slim_int *out_charset);

enum {
	APA_STYLE_NONE,
	APA_STYLE_AUTO,
	APA_STYLE_PX,
	APA_STYLE_PERCENT,
	APA_STYLES
};

enum {
	APA_STYLE_ORIGIN_ANON,
	APA_STYLE_ORIGIN_AUTHOR,
	APA_STYLE_ORIGIN_USER,
	APA_STYLE_ORIGIN_USERAGENT,
	APA_STYLE_ORIGINS
};

void APA_GetStyleSize(NPP instance, slim_int *out_width_type, slim_int *out_width, slim_int *out_worigin,
	slim_int *out_height_type, slim_int *out_height, slim_int *out_horigin);
slim_int APA_SetStyleSize(NPP instance, slim_int in_width_type, slim_int in_width, slim_int in_height_type, slim_int in_height);
#ifdef STB_PATCHES_190
slim_int APA_SetStylePosition(NPP instance, slim_int in_x_type, slim_int in_x, slim_int in_y_type, slim_int in_y);
#endif /* STB_PATCHES_190 */
slim_bool APA_GetWindowRect(NPP instance, TRect *out_rect);
void APA_GetViewportRect(NPP instance, TRect *out_rect);
void APA_SetCursorShape(NPP instance, slim_int in_shape, slim_opaque in_userdata);

/* for debug */

#if 0
#define SLIM_NSP_DP SLIM_DP
#define SLIM_NSP_DPW SLIM_DPW
#else
#ifdef STB_PATCHES_156
/* Prevent compiler warnings about statement with no effect */
#define SLIM_NSP_DP(args) ((void)0)
#define SLIM_NSP_DPW(args) ((void)0)
#else /* !STB_PATCHES_156*/
#define SLIM_NSP_DP(args) ((void*)0)
#define SLIM_NSP_DPW(args) ((void*)0)
#endif /*STB_PATCHES_156*/
#endif /*0*/

/* utility */

struct TNSPluginInfo_ {
	/* pointers to plug-in interface structures */
	TNSPlugin_Class *fClass;
	TNSPlugin_Instance *fInstance;
	TNSPlugin_Stream *fStream;
	/* pointers to plug-in structures */
	NPP fNPP;
	NPStream *fNPStream;
};
typedef struct TNSPluginInfo_ TNSPluginInfo;

void TNSPlugin_LockInfo(TNSPlugin *self, slim_pix in_instance, TPageInclusion_NPStream *in_inclusion, TNSPluginInfo *out_info);
void TNSPlugin_UnlockInfo(TNSPlugin *self, slim_pix in_instance, TPageInclusion_NPStream *in_inclusion, TNSPluginInfo *in_info);

/* Direct Connect (NF3 ext.) */

enum {
	SLIM_NDC_VALUE_TYPE_UNDEFINED,
	SLIM_NDC_VALUE_TYPE_NULL,
	SLIM_NDC_VALUE_TYPE_BOOL,
	SLIM_NDC_VALUE_TYPE_INT,
	SLIM_NDC_VALUE_TYPE_STRING,
	SLIM_NDC_VALUE_TYPE_OBJECT,
	SLIM_NDC_VALUE_TYPE_EVAL,
	SLIM_NDC_VALUE_TYPES
};

struct TNDCValue_Common_ {
	slim_int fType;
};
typedef struct TNDCValue_Common_ TNDCValue_Common;

struct TNDCValue_Undefined_ {
	slim_int fType;
};
typedef struct TNDCValue_Undefined_ TNDCValue_Undefined;

struct TNDCValue_Null_ {
	slim_int fType;
};
typedef struct TNDCValue_Null_ TNDCValue_Null;

struct TNDCValue_Bool_ {
	slim_int fType;
	slim_int fBool;
};
typedef struct TNDCValue_Bool_ TNDCValue_Bool;

struct TNDCValue_Int_ {
	slim_int fType;
	slim_int fInt;
};
typedef struct TNDCValue_Int_ TNDCValue_Int;

struct TNDCValue_String_ {
	slim_int fType;
	TString fString;
};
typedef struct TNDCValue_String_ TNDCValue_String;

struct TNDCValue_Object_ {
	slim_int fType;
	slim_opaque fObject;
};
typedef struct TNDCValue_Object_ TNDCValue_Object;

struct TNDCValue_Eval_ {
	slim_int fType;
	TString fEval;
};
typedef struct TNDCValue_Eval_ TNDCValue_Eval;

union TNDCValue_ {
	TNDCValue_Common uCommon;
	TNDCValue_Undefined uUndefined;
	TNDCValue_Null uNull;
	TNDCValue_Bool uBool;
	TNDCValue_Int uInt;
	TNDCValue_String uString;
	TNDCValue_Object uObject;
	TNDCValue_Eval uEval;
};
typedef union TNDCValue_ TNDCValue;

typedef struct TNDCObjectInfo_ TNDCObjectInfo;
typedef struct TNDCMethodInfo_ TNDCMethodInfo;
typedef struct TNDCPropInfo_ TNDCPropInfo;

typedef slim_int (*slim_nsplugin_ndc_method_proc)(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

struct TNDCMethodInfo_ {
	slim_char *fMethodName;
	slim_nsplugin_ndc_method_proc fMethodProc;
	slim_opaque fUserData;
};

typedef slim_int (*slim_nsplugin_ndc_getter_proc)(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
typedef slim_int (*slim_nsplugin_ndc_setter_proc)(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value);

struct TNDCPropInfo_ {
	slim_char *fPropName;
	slim_nsplugin_ndc_getter_proc fGetterProc;
	slim_nsplugin_ndc_setter_proc fSetterProc;
	slim_opaque fUserData;
};

struct TNDCObjectInfo_ {
	slim_int fMethods;
	TNDCMethodInfo *fMethodList;
	slim_int fProps;
	TNDCPropInfo *fPropList;
	slim_opaque fUserData;
};

/* inner structure */

typedef void (*slim_nsplugin_delete_ndc_object_proc)(TNSPlugin *self, slim_pix in_object_pix);

#ifdef STB_PATCHES_216a
typedef void (*slim_nsplugin_delete_ndc_object_notify_proc)(TNSPlugin *self, slim_pix in_object_pix);
#endif /* STB_PATCHES_216a */

#define SLIM_NSPLUGIN_NDCOBJ_DISABLE 0x00000001

struct TNSPlugin_NDCObject_ {
	slim_int fFlag;
#ifdef STB_PATCHES_216a
	slim_nsplugin_delete_ndc_object_notify_proc fNotifyDeleteProc;
#endif /* STB_PATCHES_216a */
	slim_nsplugin_delete_ndc_object_proc fDeleteObjectProc;
	slim_pix fNPInstancePix;
	slim_opaque fScriptObject;
	slim_opaque fUserData;
};
typedef struct TNSPlugin_NDCObject_ TNSPlugin_NDCObject;

enum {
	SLIM_NSPLUGIN_NDC_MEMBER_PROP,
	SLIM_NSPLUGIN_NDC_MEMBER_METHOD
};

struct TNSPlugin_NDCCommon_ {
	slim_int fMemberType;
	slim_opaque fUserData;
};
typedef struct TNSPlugin_NDCCommon_ TNSPlugin_NDCCommon;

struct TNSPlugin_NDCMethod_ {
	slim_int fMemberType;
	slim_opaque fUserData;
	TFixedString fMethodName;
	slim_nsplugin_ndc_method_proc fMethodProc;
	slim_opaque fMethodObject;
};
typedef struct TNSPlugin_NDCMethod_ TNSPlugin_NDCMethod;

struct TNSPlugin_NDCProp_ {
	slim_int fMemberType;
	slim_opaque fUserData;
	TFixedString fPropName;
	slim_nsplugin_ndc_getter_proc fGetterProc;
	slim_nsplugin_ndc_setter_proc fSetterProc;
};
typedef struct TNSPlugin_NDCProp_ TNSPlugin_NDCProp;

union TNSPlugin_NDCMember_ {
	TNSPlugin_NDCCommon uCommon;
	TNSPlugin_NDCMethod uMethod;
	TNSPlugin_NDCProp uProp;
};
typedef union TNSPlugin_NDCMember_ TNSPlugin_NDCMember;

#ifdef SLIM_CONFIG_DOM
#ifdef STB_PATCHES_216a
NPError NPN_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info, slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc);
slim_int NPN_NewNDCObject(NPP instance, TNDCObjectInfo *in_info, TNDCValue *out_value,slim_pix *out_object_pix, slim_nsplugin_delete_ndc_object_notify_proc in_proc);
#else /* STB_PATCHES_216a */
NPError NPN_RegisterNDCObject(NPP instance, TNDCObjectInfo *in_info);
slim_int NPN_NewNDCObject(NPP instance, TNDCObjectInfo *in_info, TNDCValue *out_value);
#endif /* STB_PATCHES_216a*/
#define APA_RegisterNDCObject NPN_RegisterNDCObject
#define APA_NewNDCObject NPN_NewNDCObject
#ifdef SLIM_CONFIG_USE_NSPLUGIN
slim_pix TNSPlugin_NewNDCMethod(TNSPlugin *self, TNDCMethodInfo *in_info);
slim_pix TNSPlugin_NewNDCProp(TNSPlugin *self, TNDCPropInfo *in_info);
#ifdef SLIM_CONFIG_LOOM
void DOMBind_NDC_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class);
#else
void DOMBind_NDC_Initialize(TDOMBindClass *in_class);
#endif
slim_int DOMBind_SearchNDCObject(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TFixedString in_name, TDOMValue *out_value);
slim_int DOMBind_SetNDCObject(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TFixedString in_name, TDOMValue *in_value, slim_int *out_attrinfo);
#else /* SLIM_CONFIG_USE_NSPLUGIN */
#define TNSPlugin_NewNDCMethod(self, in_info)	(slim_pix_nil)
#define TNSPlugin_NewNDCProp(self, in_info)	(slim_pix_nil)
#define DOMBind_SearchNDCObject(self, in_engine, in_obj, in_name, out_value)	(SLIM_E_NOTFOUND)
#define DOMBind_SetNDCObject(self, in_engine, in_obj, in_name, in_value, out_attrinfo)	(SLIM_E_NOTFOUND)
#endif /* SLIM_CONFIG_USE_NSPLUGIN */
#endif /* SLIM_CONFIG_DOM */

/* ndc event listener */

struct TNDCEventListener_ {
	TString fTargetID;
	TString fListenerString;
};
typedef struct TNDCEventListener_ TNDCEventListener;

#ifdef SLIM_CONFIG_DOM
slim_int TNDCEventListener_Initialize(TNDCEventListener *self, int16 argc, char* argn[], char* argv[], slim_char *in_eventname, slim_int in_eventname_len);
void TNDCEventListener_Finalize(TNDCEventListener *self);
slim_int APA_DispatchEvent(NPP instance, TNDCEventListener *in_listener, slim_char *in_event, slim_int in_len);
#endif

/* for DLL API */
/* NPN_GetValue, NPNVNF3Funcs */

#define APA_Version 0

struct TNSPluginNF3Funcs_ {
	uint16 fSize;
	uint16 fVersion;
	char* (*fMakePaneURLProc)(NPP instance);
	char* (*fMakeBaseURLProc)(NPP instance);
	char* (*fMakeProxyHostProc)(NPP instance);
	char* (*fMakeNoProxyHostsProc)(NPP instance);
	NPBool (*fGetUseProxyProc)(NPP instance);
	uint32 (*fGetProxyHTTPPortProc)(NPP instance);
	uint32 (*fGetProxyHTTPSPortProc)(NPP instance);
	NPBool (*fGetUseHTTP11OverProxyProc)(NPP instance);
	void* (*fGetAWSEmbedInterfaceProc)(NPP instance);
	void* (*fLockStreamProc)(NPP instance, NPStream *stream, int32 *out_len);
	void (*fUnlockStreamProc)(NPP instance, NPStream *stream);
	void (*fSetTimerProc)(NPP instance, int32 in_hz, slim_embed_timer_proc in_proc);
	void (*fKillTimerProc)(NPP instance);
	slim_opaque (*fGetClassUserData)(NPP instance);
	TAWSFont (*fFindFontProc)(NPP instance, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset);
	void (*fFillRectProc)(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color);
};
typedef struct TNSPluginNF3Funcs_ TNSPluginNF3Funcs;

#ifdef SLIM_CONFIG_USE_HBBTV
void DOMBind_Ext_Initialize(TDOMBindClass *in_class);
void DOMBind_Ext_Finalize(TDOMBindClass *in_class);
#endif

SLIM_END_C_LINKAGE

#endif
