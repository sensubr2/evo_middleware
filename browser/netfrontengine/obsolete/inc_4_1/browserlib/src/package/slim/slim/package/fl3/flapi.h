/*
	flapi.h flashlite3.0
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*  */

#ifndef SLIM_NSP_FLASHLITE_API_HEADER
#define SLIM_NSP_FLASHLITE_API_HEADER

#include <slim/libcore.h>
#include <slim/www/npglue.h>
#include <slim/package/fl3/flashcfg.h>
#include <slim/package/fl3/flInterfaces.h>
#include <slim/package/fl3/flmetadata.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE
SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_FLASHLITE_STATE_NOTARGET = -1,
	SLIM_FLASHLITE_STATE_UNREADIED = 0,
	SLIM_FLASHLITE_STATE_NOTPLAYING,
	SLIM_FLASHLITE_STATE_PLAYING,
	SLIM_FLASHLITE_STATE_FINISHED,
	SLIM_FLASHLITE_STATE_PAUSED,
	SLIM_FLASHLITE_STATE_STOPPED,
	SLIM_FLASHLITE_STATE_DYING,
	SLIM_FLASHLITE_STATE_DESTROYED,
	SLIM_FLASHLITE_STATE_HALTING,
	SLIM_FLASHLITE_STATE_INTERRUPTED,
	SLIM_FLASHLITE_STATE_CORRUPT,
	SLIM_FLASHLITE_STATE_NOTMEMALLOC,

	SLIM_FLASHLITE_STATES
};

enum {
	SLIM_FLASHLITE_NOTIFYEX_BASE = 0x10,

	SLIM_FLASHLITE_NOTIFYEX_NPPNEW,
	SLIM_FLASHLITE_NOTIFYEX_INVALID_SWF,
	SLIM_FLASHLITE_NOTIFYEX_CREATEPLAYER,
	SLIM_FLASHLITE_NOTIFYEX_DOPLAY,
	SLIM_FLASHLITE_NOTIFYEX_ENTER_DOPLAY,
	SLIM_FLASHLITE_NOTIFYEX_EXIT_DOPLAY,
	SLIM_FLASHLITE_NOTIFYEX_DESTROYPLAYER,
	SLIM_FLASHLITE_NOTIFYEX_NPPDESTROY,
	SLIM_FLASHLITE_NOTIFYEX_ENTER_STREAM,
	SLIM_FLASHLITE_NOTIFYEX_EXIT_STREAM,
	SLIM_FLASHLITE_NOTIFYEX_STREAM_NETWORK_ERROR,
	SLIM_FLASHLITE_NOTIFYEX_STREAM_INVALID_SCHEME,
	SLIM_FLASHLITE_NOTIFYEX_GETURL_INLINE,
	SLIM_FLASHLITE_NOTIFYEX_STREAM_INLINE,
	SLIM_FLASHLITE_NOTIFYEX_SETFRAMEBUFFER,
	SLIM_FLASHLITE_NOTIFYEX_CONTENT_SIZE_OVER,
	SLIM_FLASHLITE_NOTIFYEX_SETSWFDATABUFFER,
	SLIM_FLASHLITE_NOTIFYEX_GETURL_INVALID_SCHEME,
	SLIM_FLASHLITE_NOTIFYEX_UPDATE_FRAME_INTERVAL,

	SLIM_FLASHLITE_NOTIFYEXS
};

enum {
	SLIM_FLASHLITE_LOOP_OFF = 0,
	SLIM_FLASHLITE_LOOP_ON,
	
	SLIM_FLASHLITE_LOOPS
};
#define SLIM_FLASHLITE_LOOP_DEFAULT SLIM_FLASHLITE_LOOP_ON

enum {
	SLIM_FLASHLITE_QUALITY_UNKNOWN = -1,
	SLIM_FLASHLITE_QUALITY_LOW = 0,
	SLIM_FLASHLITE_QUALITY_MEDIUM,
	SLIM_FLASHLITE_QUALITY_HIGH,
	
	SLIM_FLASHLITE_QUALITYS
};


/* return code of TFlashLitePlugin_NotifyRequestStatus() */
enum {
	SLIM_FLASHLITE_REQUESTSTATUS_NOTMADE,
	SLIM_FLASHLITE_REQUESTSTATUS_PENDING,
	SLIM_FLASHLITE_REQUESTSTATUS_FULFILLED,
	SLIM_FLASHLITE_REQUESTSTATUS_HTTPERROR,
	SLIM_FLASHLITE_REQUESTSTATUS_TIMEOUT,
	
	SLIM_FLASHLITE_REQUESTTATUSES
};

enum {
	SLIM_FLASHLITE_NETWORKMODE_DISABLE,
	SLIM_FLASHLITE_NETWORKMODE_ENABLE,
	SLIM_FLASHLITE_NETWORKMODE_CONFIRM,
	SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED,
	SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED_GETURL,
	
	SLIM_FLASHLITE_NETWORKMODES
};

enum {
	SLIM_FLASHLITE_PARAM_PRIORITY_HEAD,
	SLIM_FLASHLITE_PARAM_PRIORITY_TAIL
};

#define SLIM_FLASHLITE_PARAM_ENABLE_ALL				(0xFFFFFFFF)
#define SLIM_FLASHLITE_PARAM_ENABLE_DEFAULT			(0x00003FEF)
#define SLIM_FLASHLITE_PARAM_ENABLE_LOOP			(0x00000001)
#define SLIM_FLASHLITE_PARAM_ENABLE_QUALITY			(0x00000002)
#define SLIM_FLASHLITE_PARAM_ENABLE_BGCOLOR			(0x00000004)
#define SLIM_FLASHLITE_PARAM_ENABLE_SCALE			(0x00000008)
#define SLIM_FLASHLITE_PARAM_ENABLE_SALIGN			(0x00000020)
#define SLIM_FLASHLITE_PARAM_ENABLE_BASE			(0x00000040)
#define SLIM_FLASHLITE_PARAM_ENABLE_SCRIPTACCESS	(0x00000080)
#define SLIM_FLASHLITE_PARAM_ENABLE_FLASHVARS		(0x00000100)
#define SLIM_FLASHLITE_PARAM_ENABLE_SRC				(0x00000200)
#define SLIM_FLASHLITE_PARAM_ENABLE_MOVIE			(0x00000400)
#define SLIM_FLASHLITE_PARAM_ENABLE_ID				(0x00000800)
#define SLIM_FLASHLITE_PARAM_ENABLE_NAME			(0x00001000)
#define SLIM_FLASHLITE_PARAM_ENABLE_WMODE			(0x00002000)

/* ReturnValue of FlashLitePlayer MemoryAlloc */
#define SLIM_FLASHLITE_E_OK             0
#define SLIM_FLASHLITE_E_NG				(-1)
#define SLIM_FLASHLITE_E_WOULDBLOCK		(-2)
#define SLIM_FLASHLITE_E_IOSLEEP		(-3)

#define SLIM_FLASHLITE_INSTANCE_MAXNUMBER (10)		/**< maximum number of instances per window */
#define SLIM_FLASHLITE_CONTENT_MAXSIZE SLIM_INT_MAX	/**< maximum size of root swf file*/


#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_NOEVENT			0x00000001
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEYDOWN			0x00000010
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEYUP			0x00000020
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEY				0x00000040
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEDOWN		0x00000100
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEUP			0x00000200
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEMOVE		0x00000400
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_HOST				0x00001000
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_INLINE			0x00010000
#define SLIM_FLASHLITE_REQUEST_PREF_DISABLE_NOEVENT_INLINE	0x00020000
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_CHECK_SCHEME		0x00100000
#define SLIM_FLASHLITE_REQUEST_PREF_ENABLE_ALL				0x00011771
#define SLIM_FLASHLITE_REQUEST_PREF_DEFAULT					0x00010771

#define SLIM_FLASHLITE_PREF_DISABLE_HIDDEN_SWF	0x0000
#define SLIM_FLASHLITE_PREF_ENABLE_HIDDEN_SWF	0x0001

#define SLIM_FLASHLITE_CACHE_PREF_DEFAULT			0x00000000
#define SLIM_FLASHLITE_CACHE_PREF_IGNORE_MUSTRELOAD	0x00000001
#define SLIM_FLASHLITE_CACHE_PREF_IGNORE_BY_RELOAD	0x00000002

struct TFlashLitePlugin_Pref_
{
	slim_word	fParameterFlag;
	slim_word	fAttributeFlag;
	slim_int	fParamPriority;
	slim_int	fGetUrlControl;
	slim_int	fUrlStreamControl;
	slim_int	fCursorShapeNull;
	slim_int	fCursorShapeButton;
	slim_int	fCursorShapeText;
	slim_bool	fEnableHiddenSWF;
	slim_int	fCacheFlag;
};
typedef struct TFlashLitePlugin_Pref_ TFlashLitePlugin_Pref;

/* Plugin instane iterator */
struct TNSPluginIterator_
{
	TNSPlugin		*fNSPlugin;
	slim_pix		fClassPix;
	slim_pix		fInstancePix;
	slim_bool		fIsFirst;
	TBrowserPane	*fBrowserPane;
};
typedef struct TNSPluginIterator_ TNSPluginIterator;

/* PaneFlashInfo data structure */
struct TFlashLitePlayerInfo_ {
	slim_int width;
	slim_int height;
	slim_bool bg_flag;
	TColor bgcolor;
	slim_short loop;
	slim_short quality;
};
typedef struct TFlashLitePlayerInfo_ TFlashLitePlayerInfo;

struct TFlashLiteInstanceNumInfo_ {
	TBrowserWindow	*fBrowserWindow;
	slim_int		fInstanceNum;
};
typedef struct TFlashLiteInstanceNumInfo_ TFlashLiteInstanceNumInfo;

struct TFlashLite_SIPack_ {
	struct SI_Fncs                             SIFncs;
    struct SI_FlashPlayerControlFncs           SIFlashPlayerControl;
    struct SI_DebugFncs                        SIDebugFncs;
    struct SI_FrameBufferFncs                  SIFrameBufferFncs;
    struct SI_DataAccessFncs                   SIDataAccessFncs;
	struct SI_URLAccessFncs                    SIURLAccessFncs;
    struct SI_KeyInputFncs                     SIKeyInputFncs;
    struct SI_TextRenderingFncs                SITextRenderingFncs;
    struct SI_ErrorNotifyFncs                  SIFlashLiteErrorNotifyFncs;
    struct SI_SoundControlFncs                 SISoundControlFncs;
    struct SI_DeviceControlFncs                SIDeviceControlFncs;
/*    struct SI_MMIFncs                          SIMMIFncs; */
    struct SI_VideoFncs                        SIVideoFncs;
    struct SI_ImageFncs                        SIImageFncs;
/*    struct SI_SVGFncs                          SISVGFncs; */
    struct SI_CharacterEncodingFncs            SICharacterEncodingFncs;
    struct SI_NativeVideoFncs                  SINativeVideoFncs;
    struct SI_ExternalAPIFncs				   SIExternalAPIFncs;
    struct SI_FLVFncs						   SIFLVFncs;
};
typedef struct TFlashLite_SIPack_ TFlashLite_SIPack;

/**
 * The object that stores default values specified param element.
 */
struct TFlashLiteDefaultParamInfo_ {
	slim_int fLoop;		/**< loop value */
	slim_int fQuality;	/**< quality value */
};
typedef struct TFlashLiteDefaultParamInfo_ TFlashLiteDefaultParamInfo;

/* CallBack */
typedef slim_int (*TFlashLitePlugin_NotifyProc)(slim_opaque in_arg, NPP instance, slim_int in_id);
typedef void (*TFlashLitePlugin_NotifyErrorProc)(slim_opaque in_arg, NPP instance, slim_short errorCode);
typedef void (*TFlashLitePlugin_GetInputTextProc)(slim_opaque in_arg, NPP instance, const slim_char *initialString, slim_int initialStrLen, const slim_char *dialogTitleString, slim_int dialogTitleStrLen, slim_int maxNumChars, slim_half textFlags);
typedef void (*TFlashLitePlugin_ConfirmNetworkProc)(slim_opaque in_arg, NPP instance);
typedef slim_int (*TFlashLitePlugin_AllocProc)(NPP instance, slim_int in_size,void** out_ptr);
typedef void (*TFlashLitePlugin_FreeProc)(NPP instance, void* in_ptr);
typedef slim_int (*TFlashLitePlugin_PoolSizeProc)(NPP instance);
typedef void (*TFlashLitePlugin_DrawFocusOutlineProc)(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size);
typedef void (*TFlashLitePlugin_CustomProgressProc)(NPP instance);
typedef void (*TFlashLitePlugin_CustomAfterDoplayProc)(NPP instance);
typedef TString (*TFlashLitePlugin_CustomAdditionalHeaders)(slim_char *in_header, slim_int in_length);
typedef NPError (*TFlashLitePlugin_CustomAfterInitPDataProc)(NPP instance);
typedef slim_bool (*TFlashLitePlugin_CustomRetryCreatePlayerProc)(NPP instance);
typedef void (*TFlashLitePlugin_CustomBeforeFirstDoplayProc)(NPP instance);
/* for DLLexport shiotsuka */

/* FlashLiteClass */
struct TFlashLiteClass_ {
	slim_int		fPixelMapType;
	slim_opaque		fUserData;
	slim_int		fInterruptCounter;
	const char		**fImageFormatInfo;
	slim_int		fImageFormatNum;
	const char		**fVideoFormatInfo;
	slim_int		fVideoFormatNum;
	const char  	**fSoundFormatInfo;
	slim_int		fSoundFormatNum;
	slim_bool		fDeviceSoundCaching;
	slim_int		fPlayerConfig;
	TSpecList		fInstanceList;
	void 			*fSI_Fncs;
	slim_char		*fUserAgentInfo;
	slim_int		fInstanceMaxNum;
	slim_int		fContentSizeLimit;
	TFlashLiteDefaultParamInfo fDefaultParam;
	struct FI_StreamSoundInfo		fStreamSoundInfo;
	struct FI_StreamSoundSetupInfo	fStreamSetupInfo;
	slim_word		fPlayerID;
	slim_opaque		fSharedMemory;

	TFlashLitePlugin_Pref fPref;

	TFlashLitePlugin_NotifyProc	fFlashNotifyProc;
	TFlashLitePlugin_NotifyErrorProc fFlashNotifyErrorProc;
	TFlashLitePlugin_GetInputTextProc fGetInputTextProc;
	TFlashLitePlugin_ConfirmNetworkProc fConfirmNetworkProc;
	TFlashLitePlugin_AllocProc fAllocProc;
	TFlashLitePlugin_FreeProc fFreeProc;
	TFlashLitePlugin_PoolSizeProc fPoolSizeProc;
	TFlashLitePlugin_DrawFocusOutlineProc fDrawFocusOutlineProc;
	TFlashLitePlugin_CustomProgressProc fCustomProgressProc;
	TFlashLitePlugin_CustomAfterDoplayProc fCustomAfterDoplayProc;
	TFlashLitePlugin_CustomAdditionalHeaders fCustomAdditionalHeaders;
	TFlashLitePlugin_CustomAfterInitPDataProc fCustomAfterInitPDataProc;
	TFlashLitePlugin_CustomRetryCreatePlayerProc fCustomRetryCreatePlayerProc;
	TFlashLitePlugin_CustomBeforeFirstDoplayProc fCustomBeforeFirstDoplayProc;
};
typedef struct TFlashLiteClass_ TFlashLiteClass;

/* TFlashLiteClass Initialize, Finalize */
SLIM_API slim_bool TFlashLiteClass_Initialize(TFlashLiteClass *in_class);
SLIM_API void TFlashLiteClass_Finalize(TFlashLiteClass *in_class);

/* Register Class */
SLIM_API slim_bool TNSPlugin_RegisterFlashLiteClass(TNSPlugin *self, TFlashLiteClass *in_class);
#ifdef SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE
SLIM_API slim_bool TNSPlugin_RegisterFlashLiteExClass(TNSPlugin *self, TFlashLiteClass *in_class);
#endif /* SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE */

/* TFlashLitePlugin_xxx */
#define TFlashLitePlugin_GetInstance(object) ((NPP)object->pHostObj)
SLIM_API slim_int TFlashLitePlugin_PlayerState(NPP instance, slim_bool *out_visible);
SLIM_API slim_bool TFlashLitePlugin_Play(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Pause(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Stop(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Destroy(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Restore(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Interrupt(NPP instance, slim_int *out_last_state);
SLIM_API slim_bool TFlashLitePlugin_Revert(NPP instance);
SLIM_API slim_bool TFlashLitePlugin_GetPlayerInfo(NPP instance, TFlashLitePlayerInfo *out_status);
SLIM_API void TFlashLitePlugin_SetLoop(NPP instance, slim_short loop);
SLIM_API void TFlashLitePlugin_SetBgcolor(NPP instance, TColor color);
SLIM_API void TFlashLitePlugin_SetQuality(NPP instance, slim_short quality);
SLIM_API slim_short TFlashLitePlugin_GetQuality(NPP instance);
SLIM_API slim_bool TFlashLitePlugin_IsInline(NPP instance);
SLIM_API slim_bool TFlashLitePlugin_GetFrameBuffer(NPP instance, unsigned char** out_buffer, unsigned short* out_width, unsigned short* out_height);
SLIM_API slim_int TFlashLitePlugin_GetContentType(NPP instance);
SLIM_API slim_int TFlashLitePlugin_NotifyRequestStatus(NPP instance);
SLIM_API void TFlashLitePlugin_NotifyDeviceSoundStatus(NPP instance, unsigned short in_status);
SLIM_API slim_int TFlashLitePlugin_GetNetworkMode(NPP instance);
SLIM_API void TFlashLitePlugin_SetNetworkMode(NPP instance, slim_int in_mode);
SLIM_API void TFlashLitePlugin_SetInputText(NPP instance, const slim_char *newString, slim_int newStrLen, slim_int in_charset);
SLIM_API void TFlashLitePlugin_CancelInputText(NPP instance);
SLIM_API void TBrowser_SetFlashLiteClassUserData(TBrowser *self, slim_opaque in_user_data);
SLIM_API void TFlashLitePlugin_setCanMemAlloc(NPP instance, slim_bool canMemAlloc);
SLIM_API TString* TFlashLitePlugin_GetMetaParams(NPP instance, slim_int in_id, slim_int in_num);
SLIM_API slim_int TFlashLitePlugin_CountMetaParams(NPP instance, slim_int in_id);
SLIM_API void TFlashLitePlugin_SetBgAlpha(NPP instance, unsigned short bgalpha, unsigned short blendWithBg);
SLIM_API TString TFlashLitePlugin_GetObjectId(NPP instance);
SLIM_API void TFlashLitePlugin_StreamSoundBufferComplete(NPP instance);
SLIM_API void TFlashLitePlugin_StreamSoundReset(NPP instance);
SLIM_API struct FI_DecodeImageInfo* TFlashLitePlugin_GetDecodeImageBuffer(NPP instance, unsigned long pImageId, const struct FI_ImageInfo* pImageInfo);
SLIM_API short TFlashLitePlugin_NotifyImageDecodeStatus(NPP instance, unsigned long pImageId, short error);
SLIM_API void TFlashLitePlugin_SetMaxVideoFramesToProcess(NPP instance, slim_int in_frames);
SLIM_API slim_word TFlashLitePlugin_GetFrameInterval(NPP instance);
SLIM_API slim_bool TFlashLitePlugin_GetWindowRect(NPP instance, TRect *out_rect);
SLIM_API slim_bool TFlashLitePlugin_GetViewportRect(NPP instance, TRect *out_rect);


/* metadata */
#if 1
SLIM_API slim_bool TFLMetadataParams_Initialize(TFLMetadataParams *self, void *swfBuffer, slim_int BufLen);
SLIM_API TString* TFLMetadataParams_GetMetaParams(TFLMetadataParams *self, slim_int in_id, slim_int in_num);
SLIM_API slim_int TFLMetadataParams_CountMetadataParams(TFLMetadataParams *self, slim_int in_id);
SLIM_API void TFLMetadataParams_Finalize(TFLMetadataParams *self);
#endif

/* SI function interface */
SLIM_API SI_Error TFlashLitePlugin_SIConvertCStringToUTF16String(struct MM_Object* pMMObj, const char* srcCString, struct FI_ReturnString* dstUTF16String);
SLIM_API SI_Error TFlashLitePlugin_SIConvertUTF16StringToCString(struct MM_Object* pMMObj, const FI_UTF16Char* srcString, struct FI_ReturnString* dstCString);
SLIM_API unsigned short TFlashLitePlugin_SIGetURL(struct MM_Object* pMMObj, struct FI_GetURLCallInfo* pGetURLInfo);
SLIM_API short TFlashLitePlugin_SIOpenURLStream(struct MM_Object* pMMObj, struct FI_URLStreamInfo* pStreamInfo, unsigned short streamId);
SLIM_API void TFlashLitePlugin_SILoadURLStreamBuffer(struct MM_Object* pMMObj, unsigned short streamId, struct FI_NetworkBufferInfo* pNetBuf);
SLIM_API void TFlashLitePlugin_SICancelURLStream(struct MM_Object* pMMObj, unsigned short streamId);
SLIM_API int TFlashLitePlugin_SISeekURLStreamFLV(struct MM_Object* pMMObj, unsigned short streamId, unsigned int offset, struct FI_NetworkBufferInfo* pNetBuf);
SLIM_API unsigned int TFlashLitePlugin_SIFLVGetBytesLoaded(struct MM_Object* pMMObj, unsigned short streamId);
SLIM_API void TFlashLitePlugin_SIUpdateFrameInterval(struct MM_Object *pMMObj, unsigned long newFrameInterval);
SLIM_API void TFlashLitePlugin_SIGetInputText(struct MM_Object* pMMObj, const struct FI_Text* initialText, const struct FI_Text* dialogTitleText, unsigned short maxNumChars, unsigned short textFlags);
SLIM_API void TFlashLitePlugin_SINotifyError(struct MM_Object* pMMObj, short errorCode );
#ifdef SLIM_FLASHLITE_CONFIG_USE_NETFRONT_IMAGE_DECODER
SLIM_API short TFlashLitePlugin_SIGetImageInfo(struct MM_Object* pMMObj, unsigned long pImageId, const struct FI_ImageData* pImageData);
SLIM_API short TFlashLitePlugin_SICancelImageRequest(struct MM_Object* pMMObj, unsigned long pImageId);
#endif
SLIM_API unsigned short TFlashLitePlugin_SIGetDeviceCapabilities(struct MM_Object* pMMObj);
SLIM_API short TFlashLitePlugin_SIGetScreenInfo(struct MM_Object* pMMObj, unsigned short* x, unsigned short* y, unsigned short* rotation);
SLIM_API short TFlashLitePlugin_SIUpdateBackgroundRegion(struct MM_Object* pMMObj,struct FI_Rect* rects,unsigned short numRects);
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
SLIM_API short TFlashLitePlugin_SISetPersistentData(struct MM_Object* pMMObj, const char* rootMovieGUID, const char* name, const unsigned char* data, unsigned long dataSize, unsigned long requestId);
SLIM_API short TFlashLitePlugin_SIGetPersistentDataSize(struct MM_Object* pMMObj, const char* rootMovieGUID, const char* name, unsigned long requestId);
SLIM_API short TFlashLitePlugin_SIGetPersistentData(struct MM_Object* pMMObj, const char* rootMovieGUID, const char* name, unsigned char* data, unsigned long dataSize, unsigned long requestId);
SLIM_API short TFlashLitePlugin_SIGetMaxPersistentStorage(struct MM_Object* pMMObj, const char* rootMovieGUID, unsigned long* pSize);
SLIM_API void TFlashLitePlugin_SICancelSharedObjectRequest(struct MM_Object* pMMObj, unsigned long requestId);
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
SLIM_API unsigned short TFlashLitePlugin_SIDoFsCommand(struct MM_Object* pMMObj, const struct FI_Text* cmd, const struct FI_Text* args, struct FI_PlayerEventInfo* pEventInfo);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
SLIM_API int TFlashLitePlugin_SIEvalJS(struct MM_Object* pMMObj, const char* expression);
SLIM_API void *TFlashLitePlugin_SIGetDomObjectId(struct MM_Object *pMMObj, struct FI_AllocatorWrapper * allocWrapper);
#endif
SLIM_API void* TFlashLitePlugin_SICreateSharedMemory(struct MM_Object* pMMObj, unsigned long size);
void TFlashLitePlugin_SIDestroySharedMemory(struct MM_Object* pMMObj, void* ptr);

/* Plug-in iterator */
SLIM_API slim_bool TBrowser_InitNSPluginIterator(TBrowser *self, TBrowserPane *in_pane, slim_int in_type, TNSPluginIterator *out_iterator);
SLIM_API slim_bool TNSPluginIterator_Next(TNSPluginIterator *self);
SLIM_API NPP TNSPluginIterator_NPP(TNSPluginIterator *self);

SLIM_END_C_LINKAGE

#endif/*SLIM_CONFIG_USE_FLASHLITE*/

#endif /* end SLIM_NSP_FLASHLITE_HEADER */
