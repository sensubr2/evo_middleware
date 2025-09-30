/*
  slimfl.h
  Copyright(c) 2005-2008 ACCESS CO., LTD.
  All rights are reserved by ACCESS CO., LTD., whether the whole or
  part of the source code including any modifications.
*/


#ifndef SLIM_NSP_FLASHLITE_HEADER
#define SLIM_NSP_FLASHLITE_HEADER

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/package/fl3/flInterfaces.h>
#include <slim/package/fl3/flmetadata.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE
SLIM_BEGIN_C_LINKAGE

enum FI_KeyCode_legacy {
    FI_KEY_HASH     = 35,   /* '#" */
    FI_KEY_ASTERISK = 42,   /* '*' */
    FI_KEY_0        = 48,   /* '0' */
    FI_KEY_1        = 49,   /* '1' */
    FI_KEY_2        = 50,   /* '2' */
    FI_KEY_3        = 51,   /* '3' */
    FI_KEY_4        = 52,   /* '4' */
    FI_KEY_5        = 53,   /* '5' */
    FI_KEY_6        = 54,   /* '6' */
    FI_KEY_7        = 55,   /* '7' */
    FI_KEY_8        = 56,   /* '8' */
    FI_KEY_9        = 57,   /* '9' */
};

typedef struct MM_Object TFlashObject;

struct TFlashLiteStream_
{
	unsigned short				fStreamID;
	unsigned short				fEventCode;
	unsigned long				fEventID;
	slim_int					fStreamStatus;
	slim_int					fContentLength;
	struct FI_NetworkBufferInfo fBufferInfo;
	NPStream					*fNPStream;
	slim_word					fOffset;
	TContent					fContent;
	slim_bool					fHoldData;
	slim_word					fPlayerID;
};
typedef struct TFlashLiteStream_ TFlashLiteStream;

union TFlashLiteURLItem_
{
	struct FI_GetURLCallInfo	uGetURLCallInfo;
	struct FI_URLStreamInfo		uURLStreamInfo;
};
typedef union TFlashLiteURLItem_ TFlashLiteURLItem;

#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
struct TFlashLiteMSOInfo_
{
	TString fRootMovieGUID;
	TString fName;
	unsigned char *fData;
	unsigned long fDataSize;
	unsigned long fRequestId;
};
typedef struct TFlashLiteMSOInfo_ TFlashLiteMSOInfo;

struct TFlashLiteNotifyMSOInfo_
{
	unsigned long fRequestId;
	unsigned long fDataSize;
	short fStatus;
};
typedef struct TFlashLiteNotifyMSOInfo_ TFlashLiteNotifyMSOInfo;

#define MSO_MAX_STORAGE_VALUE (1024 * 2)
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/

struct TFlashLiteURLInfo_
{
	unsigned short			fStreamID;
	TFlashLiteURLItem		fURLItem;
};
typedef struct TFlashLiteURLInfo_ TFlashLiteURLInfo;

struct TFlashLiteImageRequest_
{
	slim_int		fStatus;
	unsigned long	fImageId;
	void			*fDecoderClass;
	struct FI_ImageData		fImageData;
	struct FI_DecodeImageInfo	fDecodeImageInfo;
	slim_word		fPlayerID;
};
typedef struct TFlashLiteImageRequest_ TFlashLiteImageRequest;

enum TFlashLiteImageRequestStatus
{
	IMAGE_REQUEST_STATUS_READY,
	IMAGE_REQUEST_STATUS_DECODING
};

struct TFlashLitePData_
{
	NPWindow*			fNPWindow;
	void*				fMemoryPool;
	slim_int			fMemoryPoolSize;
	TFlashObject*		fFlashObject;
	slim_bool			fIsSWFDataSet;

	TColor				fBgColor;		/* bgcolor */
	slim_short			fQuality;		/* quality */
	slim_short			fLoop;			/* loop */
	slim_int			fScale;
	slim_int			fAlign;
	TString				fBase;
	slim_int			fScriptAccess;
	TString				fFlashVars;
	TString				fSourceSWF;
	TString				fObjectId;
	slim_int			fWMode;
	
	slim_int			fOriginalWidth;
	slim_int			fOriginalHeight;

	slim_int			fParsedParams;	/* Flag of parsed params */
	slim_int			fParsedAttrs;
	
	slim_bool			fSubPixelMapInited;
	TWWWPixelMap		fSubPixelMap;
	slim_bool			fPixelMapInited;
	TWWWPixelMap		fPixelMap;
	slim_bool			fLoadingPixelMapInited;
	TWWWPixelMap		fLoadingPixelMap;
	slim_bool			fUpdated;
	TRect				fArea;			/* absolute area of myself */
	TRect				fLastWindow;
	slim_bool			fRectChanged;
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
	slim_double			fZoomFactor;
#endif
	
	slim_int			fState;			/* many states are packed */
	slim_short*			fInterrupt;		/* return value of FI_GetInterruptValiable()*/
	slim_int			fRevertState;	/* copy to fState before interrupting player*/
	
	slim_bool			fIsInline;		/* Flash Contents is Inline(T) or Interactive(F) */
	slim_int			fInterval;
	slim_word			fOriginalInterval;
	slim_bool			fScrollOutPaused;
	TContent			fRootContent;
	slim_bool			fPageSave;
	slim_bool			fRootContentLoaded;
	
	slim_int			fNetworkMode;
	TSpecList			fStreamList;
	TSpecList			fURLInfoList;
	TSpecList			fURLCacheList;
	slim_int			fRequestStatus;
	unsigned char*		fBuffer;
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
	TSpecList			fMSOQueue;
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
	slim_bool			fCanMemState;	/* Flash Can MemoryAlloc for memoryPool */
	slim_opaque			fUserData;

	TFLMetadataParams	fFLmd;
	slim_bool			fFLmdInit;
	
	TSpecList			fImageList;
	TImageDecoder		fImageDecoder;
	TWWWImage			fDecodingImage;

	slim_int			fContentVer;

	slim_word			fPlayerID;
	slim_word			fMaxVideoFrames;
};
typedef struct TFlashLitePData_ TFlashLitePData;

#define PLAYSTATE_MASK    (0x000000F0)
#define PLAYSTATE_SHIFT   (4)

#define FIRST_DOPLAY_MASK (0x0F000000)
#define FIRST_DOPLAY_SHIFT (24)

#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define FOCUS_OUTLINE_MASK		(0x10000000)
#define FOCUS_OUTLINE_SHIFT	(28)
#endif

/* Errorlevel(severity) Define */
#define ERRORSEVERITY_HIGH    (2)
#define ERRORSEVERITY_MEDIUM  (4)
#define ERRORSEVERITY_LOW   (8)

/* Param -Parsed */
#define PARAM_PARSED_LOOP			(0x00000001)
#define PARAM_PARSED_QUALITY		(0x00000002)
#define PARAM_PARSED_BGCOLOR		(0x00000004)
#define PARAM_PARSED_SCALE			(0x00000008)
#define PARAM_PARSED_SALIGN			(0x00000020)
#define PARAM_PARSED_BASE			(0x00000040)
#define PARAM_PARSED_SCRIPTACCESS	(0x00000080)
#define PARAM_PARSED_FLASHVARS		(0x00000100)
#define PARAM_PARSED_SRC			(0x00000200)
#define PARAM_PARSED_MOVIE			(0x00000400)
#define PARAM_PARSED_ID				(0x00000800)
#define PARAM_PARSED_NAME			(0x00001000)
#define PARAM_PARSED_WMODE			(0x00002000)

/* FirstDoPlay Status */
#define FIRSTDOPLAY_NOTREADY (0)
#define FIRSTDOPLAY_CALLED (1)
#define FIRSTDOPLAY_PROCESSING (2)
#define FIRSTDOPLAY_PROCESSED (3)
#define FIRSTDOPLAY_FINISHED (4)

/* DrawFocusOutline Status */
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define FOCUSOUTLINE_NOTDRAWING	(0)
#define FOCUSOUTLINE_DRAWING	(1)
#endif

/* METADATA error */
#define FLASHLITE_META_NOTMETADATA	(0)
#define FLASHLITE_META_NG			(-1)

/* FlashInfo status */
#define FLASHLITE_GET_SWFINFO_OK	(1)
#define FLASHLITE_GET_SWFINFO_NG	(-1)

/* VALIDITY error */
#define SLIM_FLASHLITE_VALIDITY_NG			(0)
#define SLIM_FLASHLITE_VALIDITY_NOMEMORY	(-1)

/* SetRect resualt */
#define SLIM_FLASHLITE_SET_DISPLAYRECT_OK	(1)

/* SWFInfo isUTF8 */
#define FLASHLITE_UTF8_CONTENTS_VERSION	(6)

/* use IOSLEEP */
#define SLIM_FLASHLITE_RETRYMEM (500)

/* LoadMovie/LoadVariable Status */
enum {
	FLASHLITE_STREAM_STATUS_NOTMADE = 0,
	FLASHLITE_STREAM_STATUS_REQUEST,
	FLASHLITE_STREAM_STATUS_CREATE,
	FLASHLITE_STREAM_STATUS_DATALOADING,
	FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE,
	FLASHLITE_STREAM_STATUS_COMPLETE,
	FLASHLITE_STREAM_STATUS_SEEK_READY,
};

#define FLASHLITE_HTTP_STATUS_OK	1
#define FLASHLITE_HTTP_STATUS_NG	0
#define FLASHLITE_HTTPStatusCheck(status) ((\
			((status) == SLIM_HTTP_CODE_OK) ||\
			((status) == SLIM_HTTP_CODE_Partial_Content) || \
			((status) == SLIM_HTTP_CODE_Not_Modified)\
		)? FLASHLITE_HTTP_STATUS_OK : FLASHLITE_HTTP_STATUS_NG)

#define FLASHLITE_HTTP_STATUSCODE_OK 200
#define FLASHLITE_HTTP_STATUSCODE_NG 503

#define FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR	(0)
#define FLASHLITE_STREAM_STATUS_CODE_USER_BREAK		SLIM_USHORT_MAX

/* Number to set Player Interrupt */
#define INTERRUPTSTATE_INTERRUPT (-1);
#define INTERRUPTSTATE_NOINTERRUPT (0);

#define PLAYERCONFIG_NAVI_MASK (0x00000001)

#define FLASHLITE_NEED_SET_MAX_VIDEO_FRAMES (0x80000000)

enum {
	FLASHLITE_PARAM_SCALE_SHOWALL,
	FLASHLITE_PARAM_SCALE_NOBORDER,
	FLASHLITE_PARAM_SCALE_EXACTFIT,
	FLASHLITE_PARAM_SCALE_NOSCALE
};

enum {
	FLASHLITE_PARAM_ALIGN_M = 0x00,
	FLASHLITE_PARAM_ALIGN_L = 0x01,
	FLASHLITE_PARAM_ALIGN_R = 0x02,
	FLASHLITE_PARAM_ALIGN_T = 0x04,
	FLASHLITE_PARAM_ALIGN_B = 0x08,
};

enum {
	FLASHLITE_PARAM_WMODE_OPAQUE,
	FLASHLITE_PARAM_WMODE_TRANSPARENT,
	FLASHLITE_PARAM_WMODE_WINDOW
};

enum {
	FLASHLITE_PARAM_SCRIPTACCESS_ALWAYS = 0,
	FLASHLITE_PARAM_SCRIPTACCESS_NEVER = 1,
	FLASHLITE_PARAM_SCRIPTACCESS_SAMEDOMAIN = 2
};

enum {
	FLASHLITE_CHECK_REQUEST_OK,
	FLASHLITE_CHECK_REQUEST_FAIL_INLINE,
	FLASHLITE_CHECK_REQUEST_FAIL_PAGESAVE,
	FLASHLITE_CHECK_REQUEST_FAIL_FORBIDDEN
};

#define NPP2PData(instance) ((TFlashLitePData*)((instance)->pdata))
  /* PData getter */
#define PData_NPWindow(pdata) ((pdata)->fNPWindow)
#define PData_MemoryPool(pdata) ((pdata)->fMemoryPool)
#define PData_MemoryPoolSize(pdata) ((pdata)->fMemoryPoolSize))
#define PData_IsSWFDataSet(pdata) ((pdata)->fIsSWFDataSet)
#define PData_FlashObject(pdata) ((pdata)->fFlashObject)
#define PData_PixelMapInited(pdata) ((pdata)->fPixelMapInited)
#define PData_PixelMap(pdata) (&((pdata)->fPixelMap))
#define PData_LoadingPixelMapInited(pdata) ((pdata)->fLoadingPixelMapInited)
#define PData_LoadingPixelMap(pdata) (&((pdata)->fLoadingPixelMap))
#define PData_SubPixelMapInited(pdata) ((pdata)->fSubPixelMapInited)
#define PData_SubPixelMap(pdata) (&((pdata)->fSubPixelMap))
#define PData_Updated(pdata) ((pdata)->fUpdated)
#define PData_Area(pdata) (&((pdata)->fArea))
#define PData_LastWindow(pdata) (&((pdata)->fLastWindow))
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
#define PData_ZoomFactor(pdata) ((pdata)->fZoomFactor)
#endif
#define PData_PlayState(pdata) (((pdata)->fState & PLAYSTATE_MASK)>>PLAYSTATE_SHIFT)
#define PData_FirstDoPlayState(pdata) (((pdata)->fState & FIRST_DOPLAY_MASK)>>FIRST_DOPLAY_SHIFT)
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define PData_FocusOutlineState(pdata) (((pdata)->fState & FOCUS_OUTLINE_MASK)>>FOCUS_OUTLINE_SHIFT)
#endif
#define PData_BgColor(pdata) ((pdata)->fBgColor)
#define PData_Quality(pdata) ((pdata)->fQuality)
#define PData_Loop(pdata) ((pdata)->fLoop)
#define PData_Callback(pdata) ((pdata)->fCallback)
#define PData_ParsedParams(pdata) ((pdata)->fParsedParams)
#define PData_IsParamParsed(pdata, in_flag) (((pdata)->fParsedParams & (in_flag)))
#define PData_ParsedAttrs(pdata) ((pdata)->fParsedAttrs)
#define PData_IsAttrParsed(pdata, in_flag) (((pdata)->fParsedAttrs & (in_flag)))
#define PData_IsInline(pdata) ((pdata)->fIsInline)
#define PData_FrameInterval(pdata) ((pdata)->fInterval)
#define PData_OriginalFrameInterval(pdata) ((pdata)->fOriginalInterval)
#define PData_IsScrollOutPaused(pdata) ((pdata)->fScrollOutPaused)
#define PData_RootContent(pdata) ((pdata)->fRootContent)
#define PData_PageSave(pdata) ((pdata)->fPageSave)
#define PData_NetworkMode(pdata) ((pdata)->fNetworkMode)
#define PData_StreamList(pdata) (&(pdata)->fStreamList)
#define PData_URLInfoList(pdata) (&(pdata)->fURLInfoList)
#define PData_URLCacheList(pdata) (&(pdata)->fURLCacheList)
#define PData_RequestStatus(pdata) ((pdata)->fRequestStatus)
#define PData_Interrupt(pdata) ((pdata)->fInterrupt)
#define PData_RevertState(pdata) ((pdata)->fRevertState)
#define PData_FrameBuffer(pdata) ((pdata)->fBuffer)
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
#define PData_MSOQueue(pdata) (&(pdata)->fMSOQueue)
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
#define PData_CanMemState(pdata) ((pdata)->fCanMemState)
#define PData_MetaParams(pdata) (&(pdata)->fFLmd)
#define PData_MetaParamsInit(pdata) ((pdata)->fFLmdInit)
#define PData_UserData(pdata) ((pdata)->fUserData)
#define PData_RootContentLoaded(pdata) ((pdata)->fRootContentLoaded)
#define PData_ImageList(pdata) (&(pdata)->fImageList)
#define PData_ImageDecoder(pdata) ((pdata)->fImageDecoder)
#define PData_DecodingImage(pdata) ((pdata)->fDecodingImage)
#define PData_ContentVer(pdata) ((pdata)->fContentVer)
#define PData_Scale(pdata) ((pdata)->fScale)
#define PData_Align(pdata) ((pdata)->fAlign)
#define PData_OriginalWidth(pdata) ((pdata)->fOriginalWidth)
#define PData_OriginalHeight(pdata) ((pdata)->fOriginalHeight)
#define PData_Base(pdata) ((pdata)->fBase)
#define PData_ScriptAccess(pdata) ((pdata)->fScriptAccess)
#define PData_FlashVars(pdata) ((pdata)->fFlashVars)
#define PData_SourceSWF(pdata) ((pdata)->fSourceSWF)
#define PData_ObjectId(pdata) ((pdata)->fObjectId)
#define PData_PlayerID(pdata) ((pdata)->fPlayerID)
#define PData_MaxVideoFrames(pdata) ((pdata)->fMaxVideoFrames)
#define PData_WMode(pdata) ((pdata)->fWMode)
#define PData_RectChanged(pdata) ((pdata)->fRectChanged)

  /* PData setter */
#define PData_SetNPWindow(pdata,in_window) (((pdata)->fNPWindow)=(in_window))
#define PData_SetStream(pdata,in_stream) (((pdata)->fStream)=(in_stream))
#define PData_SetMemoryPool(pdata,in_pool) (((pdata)->fMemoryPool)=(in_pool))
#define PData_SetMemoryPoolSize(pdata, in_size) ((pdata)->fMemoryPoolSize=(in_size))
#define PData_SetSWFDataSet(pdata, in_bool) ((pdata)->fIsSWFDataSet=(in_bool))
#define PData_SetFlashObject(pdata,in_object) (((pdata)->fFlashObject)=(in_object))

#define PData_SetPixelMapInited(pdata,in_bool) (((pdata)->fPixelMapInited)=(in_bool))
#define PData_SetLoadingPixelMapInited(pdata,in_bool) (((pdata)->fLoadingPixelMapInited)=(in_bool))
#define PData_SetSubPixelMapInited(pdata,in_bool) (((pdata)->fSubPixelMapInited)=(in_bool))
#define PData_SetUpdated(pdata,in_bool) (((pdata)->fUpdated)=(in_bool))
#define PData_InitializeArea(pdata) TRect_SetXYWH(PData_Area((pdata)),0,0,0,0)
#define PData_InitializeLastWindow(pdata) TRect_SetXYWH(PData_LastWindow((pdata)),0,0,0,0)
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
#define PData_SetZoomFactor(pdata, d) (((pdata)->fZoomFactor)=(d))
#endif
#define PData_SetPlayState(pdata,in_state) (((pdata)->fState)=((pdata)->fState & ~PLAYSTATE_MASK)|((in_state)<<PLAYSTATE_SHIFT))
#define PData_SetFirstDoPlayState(pdata,in_state) (((pdata)->fState)=((pdata)->fState & ~FIRST_DOPLAY_MASK)|((in_state)<<FIRST_DOPLAY_SHIFT))
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define PData_SetFocusOutlineState(pdata,in_state) (((pdata)->fState)=((pdata)->fState & ~FOCUS_OUTLINE_MASK)|((in_state)<<FOCUS_OUTLINE_SHIFT))
#endif
#define PData_ClearState(pdata) ((pdata)->fState=0)
#define PData_SetBgColor(pdata,color) (((pdata)->fBgColor)=(color))
#define PData_SetQuality(pdata,in_val) (((pdata)->fQuality)=(in_val))
#define PData_SetLoop(pdata,in_loop) (((pdata)->fLoop)=(in_loop))
#define PData_SetCallback(pdata,in_cb) (((pdata)->fCallback)=(in_cb))
#define PData_SetParamParsed(pdata,in_param) (((pdata)->fParsedParams) = (((pdata)->fParsedParams) | (in_param)))
#define PData_ClearParsedParams(pdata) (((pdata)->fParsedParams) = (0) )
#define PData_SetAttrParsed(pdata,in_param) (((pdata)->fParsedAttrs) = (((pdata)->fParsedAttrs) | (in_param)))
#define PData_ClearParsedAttrs(pdata) (((pdata)->fParsedAttrs) = (0) )
#define PData_SetIsInline(pdata, in_inline) (((pdata)->fIsInline) = (in_inline))
#define PData_SetFrameInterval(pdata, in_interval) (((pdata)->fInterval) = (in_interval))
#define PData_SetOriginalFrameInterval(pdata, in_interval) (((pdata)->fOriginalInterval) = (in_interval))
#define PData_SetScrollOutPaused(pdata,in_flag) ((pdata)->fScrollOutPaused = (in_flag))
#define PData_SetRootContent(pdata, in_rootcontent) ((pdata)->fRootContent = (in_rootcontent))
#define PData_SetPageSave(pdata, in_save) ((pdata)->fPageSave = (in_save))
#define PData_SetNetworkMode(pdata, in_mode) ((pdata)->fNetworkMode = (in_mode))
#define PData_SetRequestStatus(pdata, status) ((pdata)->fRequestStatus = (status))
#define PData_SetInterrupt(pdata, in_state) ((pdata)->fInterrupt = (in_state))
#define PData_SetRevertState(pdata, in_state) ((pdata)->fRevertState = (in_state))
#define PData_SetFrameBuffer(pdata, in_buffer) ((pdata)->fBuffer = (in_buffer))
#define PData_SetCanMemState(pdata, in_bool) ((pdata)->fCanMemState = (in_bool))
#define PData_SetMetaParamsInit(pdata, in_bool) ((pdata)->fFLmdInit = (in_bool))
#define PData_SetUserData(pdata, in_userdata) ((pdata)->fUserData = (in_userdata))
#define PData_SetRootContentLoaded(pdata, in_bool) ((pdata)->fRootContentLoaded = (in_bool))
#define PData_SetImageDecoder(pdata, decoder) ((pdata)->fImageDecoder = (decoder))
#define PData_SetDecodingImage(pdata, image) ((pdata)->fDecodingImage = (image))
#define PData_SetContentVer(pdata, in_ver) ((pdata)->fContentVer = (in_ver))
#define PData_SetScale(pdata, in_scale) ((pdata)->fScale = (in_scale))
#define PData_SetAlign(pdata, in_align) ((pdata)->fAlign = (in_align))
#define PData_SetOriginalWidth(pdata, in_w) ((pdata)->fOriginalWidth = (in_w))
#define PData_SetOriginalHeight(pdata, in_h) ((pdata)->fOriginalHeight = (in_h))
#define PData_SetBase(pdata, in_str) ((pdata)->fBase = (in_str))
#define PData_SetScriptAccess(pdata, in_param) ((pdata)->fScriptAccess = (in_param))
#define PData_SetFlashVars(pdata, in_str) ((pdata)->fFlashVars = (in_str))
#define PData_SetSourceSWF(pdata, in_str) ((pdata)->fSourceSWF = (in_str))
#define PData_SetObjectId(pdata, in_str) ((pdata)->fObjectId = (in_str))
#define PData_SetPlayerID(pdata, in_id) ((pdata)->fPlayerID = (in_id))
#define PData_SetMaxVideoFrames(pdata, in_frames) ((pdata)->fMaxVideoFrames = (in_frames))
#define PData_SetWMode(pdata, mode) ((pdata)->fWMode = (mode))
#define PData_SetRectChanged(pdata, in_changed) ((pdata)->fRectChanged = (in_changed))

  /* instance getter */
#define NPN_PixelMapClassPool(instance) NPN_Browser((instance))->fPageDepotClass.fWWWPixelMapClassPool
#define NPP_NPWindow(instance) PData_NPWindow(NPP2PData((instance)))
#define NPP_MemoryPool(instance) PData_MemoryPool(NPP2PData((instance)))
#define NPP_FlashObject(instance) PData_FlashObject(NPP2PData((instance)))
#define NPP_SoundManager(instance) PData_SoundManager(NPP2PData((instance)))
#define NPP_PixelMapInited(instance) PData_PixelMapInited(NPP2PData((instance)))
#define NPP_PixelMap(instance) PData_PixelMap(NPP2PData((instance)))
#define NPP_LoadingPixelMapInited(instance) PData_LoadingPixelMapInited(NPP2PData((instance)))
#define NPP_LoadingPixelMap(instance) PData_LoadingPixelMap(NPP2PData((instance)))
#define NPP_SoundPlayer(instance) PData_SoundPlayer(NPP2PData((instance)))
#define NPP_Updated(instance) PData_Updated(NPP2PData((instance)))
#define NPP_BgColor(instance) PData_BgColor(NPP2PData((instance)))
#define NPP_Quality(instance) PData_Quality(NPP2PData((instance)))
#define NPP_Loop(instance) PData_Loop(NPP2PData((instance)))
#define NPP_Area(instance) PData_Area(NPP2PData((instance)))
#define NPP_PlayState(instance) PData_PlayState(NPP2PData((instance)))
#define NPP_FirstDoPlayState(instance) PData_FirstDoPlayState(NPP2PData((instance)))
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define NPP_FocusOutlineState(instance) PData_FocusOutlineState(NPP2PData((instance)))
#endif
#define NPP_Callback(instance) PData_Callback(NPP2PData((instance)))
#define NPP_IsInline(instance) PData_IsInline(NPP2PData((instance)))
#define NPP_FrameInterval(instance) PData_FrameInterval(NPP2PData((instance)))
#define NPP_OriginalFrameInterval(instance) PData_OriginalFrameInterval(NPP2PData((instance)))
#define NPP_RootContent(instance) PData_RootContent(NPP2PData((instance)))
#define NPP_PageSave(instance) PData_PageSave(NPP2PData((instance)))
#define NPP_NetworkMode(instance) PData_NetworkMode(NPP2PData((instance)))
#define NPP_StreamList(instance) PData_StreamList(NPP2PData((instance)))
#define NPP_URLInfoList(instance) PData_URLInfoList(NPP2PData((instance)))
#define NPP_URLCacheList(instance) PData_URLCacheList(NPP2PData((instance)))
#define NPP_Interrupt(instance) PData_Interrupt(NPP2PData((instance)))
#define NPP_RevertState(instance) PData_RevertState(NPP2PData((instance)))
#define NPP_FrameBuffer(instance) PData_FrameBuffer(NPP2PData((instance)))
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
#define NPP_MSOQueue(instance) PData_MSOQueue(NPP2PData((instance)))
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/
#define NPP_UserData(instance) PData_UserData(NPP2PData((instance)))
#define NPP_RootContentLoaded(instance) PData_RootContentLoaded(NPP2PData((instance)))
#define NPP_ImageList(instance) PData_ImageList(NPP2PData((instance)))
#define NPP_CanMemState(instance) PData_CanMemState(NPP2PData((instance)))
#define NPP_ContentVer(instance) PData_ContentVer(NPP2PData((instance)))
#define NPP_Scale(instance) PData_Scale(NPP2PData((instance)))
#define NPP_Align(instance) PData_Align(NPP2PData((instance)))
#define NPP_OriginalWidth(instance) PData_OriginalWidth(NPP2PData((instance)))
#define NPP_OriginalHeight(instance) PData_OriginalHeight(NPP2PData((instance)))
#define NPP_IsParamParsed(instance, in_flag) PData_IsParamParsed(NPP2PData((instance)), (in_flag))
#define NPP_IsAttrParsed(instance, in_flag) PData_IsAttrParsed(NPP2PData((instance)), (in_flag))
#define NPP_Base(instance) PData_Base(NPP2PData((instance)))
#define NPP_ObjectId(instance) PData_ObjectId(NPP2PData((instance)))
#define NPP_SourceSWF(instance) PData_SourceSWF(NPP2PData((instance)))
#define NPP_PlayerID(instance) PData_PlayerID(NPP2PData((instance)))
#define NPP_MaxVideoFrames(instance) PData_MaxVideoFrames(NPP2PData((instance)))
#define NPP_WMode(instance) PData_WMode(NPP2PData((instance)))

  /* instance setter */
#define NPP_SetMemoryPool(instance,in_p) PData_SetMemoryPool(NPP2PData((instance)),(in_p))
#define NPP_SetFlashObject(instance,in_p) PData_SetFlashObject(NPP2PData((instance)),(in_p))
#define NPP_SetSoundManager(instance,in_m) PData_SetSoundManager(NPP2PData((instance)),(in_m))
#define NPP_SetSoundPlayer(instance,in_p) PData_SetSoundPlayer(NPP2PData((instance)),(in_p))
#define NPP_SetPixelMapInited(instance,in_bool) PData_SetPixelMapInited(NPP2PData((instance)),(in_bool))
#define NPP_SetLoadingPixelMapInited(instance,in_bool) PData_SetLoadingPixelMapInited(NPP2PData((instance)),(in_bool))
#define NPP_SetUpdated(instance,in_bool) PData_SetUpdated(NPP2PData((instance)),(in_bool))
#define NPP_SetBgColor(instance,r,g,b) PData_SetBgColor(NPP2PData((instance)),(r),(g),(b))
#define NPP_SetQuality(instance,val) PData_SetQuality(NPP2PData((instance)),(val))
#define NPP_SetLoop(instance,val) PData_SetLoop(NPP2PData((instance)),(val))
#define NPP_InitializeArea(instance) PData_InitializeArea(NPP2PData((instance)))
#define NPP_SetPlayState(instance,in_state) PData_SetPlayState(NPP2PData((instance)),(in_state))
#define NPP_SetFirstDoPlayState(instance,in_state) PData_SetFirstDoPlayState(NPP2PData((instance)),(in_state))
#ifdef SLIM_FLASHLITE_CONFIG_DRAWFOCUSOUTLINE
#define NPP_SetFocusOutlineState(instance,in_state) PData_SetFocusOutlineState(NPP2PData((instance)),(in_state))
#endif
#define NPP_ClearState(instance) PData_ClearState(NPP2PData((instance)))
#define NPP_SetCallback(instance,in_cb) PData_SetCallback(NPP2PData((instance)),(in_cb))
#define NPP_SetIsInline(instance, in_inline) PData_SetIsInline(NPP2PData((instance)), (in_inline))
#define NPP_SetFrameInterval(instance, in_interval) PData_SetFrameInterval(NPP2PData((instance)), (in_interval))
#define NPP_SetOriginalFrameInterval(instance, in_interval) PData_SetOriginalFrameInterval(NPP2PData((instance)), (in_interval))
#define NPP_SetRootContent(instance, in_rootcontent) PData_SetRootContent(NPP2PData((instance)), (in_rootcontent))
#define NPP_SetPageSave(instance, in_save) PData_SetPageSave(NPP2PData((instance)), (in_save))
#define NPP_SetNetworkMode(instance, in_mode) PData_SetNetworkMode(NPP2PData((instance)), (in_mode))
#define NPP_SetInterrupt(instance, in_state) PData_SetInterrupt(NPP2PData((instance)), (in_state))
#define NPP_SetRevertState(instance, in_state) PData_SetRevertState(NPP2PData((instance)), (in_state))
#define NPP_SetFrameBuffer(instance, in_buffer) PData_SetFrameBuffer(NPP2PData((instance)), (in_buffer))
#define NPP_SetUserData(instance, in_userdata) PData_SetUserData(NPP2PData((instance)), (in_userdata))
#define NPP_SetRootContentLoaded(instance,in_bool) PData_SetRootContentLoaded(NPP2PData((instance)),(in_bool))
#define NPP_SetCanMemState(instance, in_bool) PData_SetCanMemState(NPP2PData((instance)),(in_bool))
#define NPP_SetContentVer(instance, in_ver) PData_SetContentVer(NPP2PData((instance)),(in_ver))
#define NPP_SetScale(instance, in_scale) PData_SetScale(NPP2PData((instance)),(in_scale))
#define NPP_SetAlign(instance, in_align) PData_SetAlign(NPP2PData((instance)),(in_align))
#define NPP_SetOriginalWidth(instance, in_w) PData_SetOriginalWidth(NPP2PData((instance)),(in_w))
#define NPP_SetOriginalHeight(instance, in_h) PData_SetOriginalHeight(NPP2PData((instance)),(in_h))
#define NPP_SetBase(instance, in_str) PData_SetBase(NPP2PData((instance)),(in_str))
#define NPP_SetPlayerID(instance, in_id) PData_SetPlayerID(NPP2PData((instance)),(in_id))
#define NPP_SetMaxVideoFrames(instance, in_frames) PData_SetMaxVideoFrames(NPP2PData((instance)),(in_frames))
#define NPP_SetWMode(instance, mode) PData_SetWMode(NPP2PData((instance)), (mode))

#define TFlashLiteClass_UserData(self, data) ((self)->fUserData)
#define TFlashLiteClass_Notify(self, id)  (!(self)->fNotify ? (void)0 : (*(self)->fNotify)((self)->fUserData, (id)))

/* Internal API */
TString FlashLitePlugin_MakeURL(struct FI_URLStreamInfo *pStreamInfo);
slim_int FlashLite_NotifyProc(NPP instance, slim_int in_id);
void flNSPlugin_Progress(NPP instance);
NPError NPN_GetURLNotifyEx(NPP instance, const char* url, const char* in_target, void* notifyData,
						   slim_char *user_agent, slim_bool force_refresh, slim_bool user_action, slim_bool no_embed);
NPError NPN_PostURLNotifyEx(NPP instance, const char* url, const char* in_target, uint32 len, const char* buf, NPBool file, void* notifyData,
							slim_char *user_agent, slim_bool force_refresh, slim_char *addtional_header, slim_bool user_action);
void TFlashLitePlugin_DestroyPlayer(NPP instance);
slim_bool TFlashLitePlugin_RestorePlayer(NPP instance);
void FlashLite_SetCorrupt(NPP instance, slim_int in_icon);
void FlashLite_DoPlayProc(NPP instance);
void FlashLite_SetTimer(NPP instance, slim_int in_msec);
slim_bool FlashLite_GetWindowRect(NPP instance, TRect *out_rect);
slim_bool FlashLite_GetViewportRect(NPP instance, TRect *out_rect);
slim_int FlashLite_BorderWidth(NPP instance);
void FlashLite_DrawFocusOutlineProc(NPP instance, TAWSDrawContext in_dc, TRect* in_r);
slim_bool FlashLite_IsCurrentInstanceSelected(NPP instance);
void FlashLite_DrawBuiltinImageRect(NPP instance, TAWSDrawContext in_dc, TWWWPixelMap* in_pixmap, TRect* in_r);
slim_bool FlashLite_IsDrawFocusOutline(NPP instance);
slim_bool FlashLite_RetryCreatePlayer(NPP instance);
#define FlashLite_GetWindowRect(instance, out_rect) TFlashLitePlugin_GetWindowRect((instance), (out_rect))
#define FlashLite_GetViewportRect(instance, out_rect) TFlashLitePlugin_GetViewportRect((instance), (out_rect))
void FlashLite_SetContainerSecurityContext(NPP instance);
TString FlashLite_EscapeUTF16StringForJS(slim_char *in_str, slim_bool in_escape_quote);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
slim_bool FlashLite_SetZoom(NPP instance, slim_int in_zoom);
#endif

/* Plgu-in */
slim_bool TNSPlugin_InitializeFlashLiteClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);
void TNSPlugin_FinalizeFlashLiteClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);
/* Plug-in Method */
NPError flNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved);
NPError flNPP_Destroy(NPP instance, NPSavedData** save);
NPError flNPP_SetWindow(NPP instance, NPWindow* window);
NPError flNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable, uint16* stype);
NPError flNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason);
int32 flNPP_WriteReady(NPP instance, NPStream* stream);
int32 flNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer);
void flNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname);
void flNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r);
int16 flNPP_HandleEvent(NPP instance, void* in_event);
void flNPP_URLNotify(NPP instance, const char* url, NPReason reason, void* notifyData);
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
NPError flNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value);
#endif

/* Direct Access APIs */
#define flFI_CreatePlayer FI_CreatePlayer
#define flFI_CheckSWFDataBufferValidity FI_CheckSWFDataBufferValidity
#define flFI_GetVersion FI_GetVersion
#define flFI_GetDisplayFormat FI_GetDisplayFormat
#define flFI_GetMetadata FI_GetMetaData
#define flFI_GetSwfInfo FI_GetSwfInfo

#ifdef SLIM_FLASHLITE_USE_DLL
/* FlashPlayerControlFncs */
#define flFI_DestroyPlayer(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_DestroyPlayer((pMMObj))
#define flFI_SetDisplayRect(pMMObj,rect) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetDisplayRect((pMMObj), (rect))
#define flFI_SetSWFDataBuffer(pMMObj, swfURL, swfBuffer, bufferLength, inlineContent, makeCopy) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetSWFDataBuffer((pMMObj), (swfURL), (swfBuffer), (bufferLength), (inlineContent), (makeCopy))
#define flFI_SetDirtyRect(pMMObj, rect, onCurrentFrame) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetDirtyRect((pMMObj), (rect), (onCurrentFrame))
#define flFI_SetClippingRect(pMMObj, rect) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetClippingRect((pMMObj), (rect))
#define flFI_SetFrameBuffer(pMMObj,bufferPtr,width,height,pitch) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetFrameBuffer((pMMObj),(bufferPtr),(width),(height),(pitch))
#define flFI_GetDirtyRect(pMMObj, dirtyrect) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_GetDirtyRect((pMMObj), (dirtyrect))
#define flFI_GetSWFDimensions(pMMObj,width,height) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_GetSWFDimensions((pMMObj),(width),(height))
#define flFI_DoPlay(pMMObj,forceRender) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_DoPlay((pMMObj),(forceRender))
#define flFI_GetInterruptVariable(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_GetInterruptVariable((pMMObj))
#define flFI_SetLooping(pMMObj,loop) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetLooping((pMMObj),(loop))
#define flFI_SetBackgroundColor(pMMObj,red,green,blue) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetBackgroundColor((pMMObj),(red),(green),(blue))
#define flFI_GetQuality(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_GetQuality((pMMObj))
#define flFI_SetQuality(pMMObj,quality) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetQuality((pMMObj),(quality))
#define flFI_Pause(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Pause((pMMObj))
#define flFI_Resume(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Resume((pMMObj))
#define flFI_Stop(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Stop((pMMObj))
#define flFI_NotifyVideoStatus(pMMObj,videoID,severity,pRetCode) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_NotifyVideoStatus((pMMObj),(videoID),(severity),(pRetCode))
#define flFI_IsPlaying(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_IsPlaying((pMMObj))
#define flFI_FrameNumber(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_FrameNumber((pMMObj))
#define flFI_NumberOfFrames(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_NumberOfFrames((pMMObj))
#define flFI_Rotate(pMMObj,degrees,xorigin,yorigin) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Rotate((pMMObj),(degrees),(xorigin),(yorigin))
#define flFI_Translate(pMMObj,dx,dy) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Translate((pMMObj),(dx),(dy))
#define flFI_Scale(pMMObj,scale,xorigin,yorigin) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_Scale((pMMObj),(scale),(xorigin),(yorigin))
#define flFI_GetZoomAndPanEnabled(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_GetZoomAndPanEnabled((pMMObj))
#define flFI_ResetTransform(pMMObj) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_ResetTransform((pMMObj))
#define flFI_ConvertToUserSpace(pMMObj,screenx,screeny,userx,usery) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_ConvertToUserSpace((pMMObj),(screenx),(screeny),(userx),(usery))
#define flFI_ConvertToViewportSpace(pMMObj,userx,usery,screenx,screeny) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_ConvertToViewportSpace((pMMObj),(userx),(usery),(screenx),(screeny))
#define flFI_SetNativeCodePage(pMMObj,code) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetNativeCodePage((pMMObj),(code))
/* URLAccessFncs */
#define flFI_URLStreamOpened(pMMObj,streamId,pHeaders,pErrorCode) (pMMObj)->pFIFncs->pFIURLAccessFncs->pFncFI_URLStreamOpened((pMMObj),(streamId),(pHeaders),(pErrorCode))
#define flFI_URLStreamSetFinalURL(pMMObj,streamId,finalURL) (pMMObj)->pFIFncs->pFIURLAccessFncs->pFncFI_URLStreamSetFinalURL((pMMObj),(streamId),(finalURL))
#define flFI_URLStreamDataLoaded(pMMObj,streamId,pNetBuf) (pMMObj)->pFIFncs->pFIURLAccessFncs->pFncFI_URLStreamDataLoaded((pMMObj),(streamId),(pNetBuf))
#define flFI_URLStreamClosed(pMMObj,streamId,closedStatusCode,http_status) (pMMObj)->pFIFncs->pFIURLAccessFncs->pFncFI_URLStreamClosed((pMMObj),(streamId),(closedStatusCode),(http_status))
#define flFI_SetURLStreamDataBuffer(pMMObj,streamId,pHeaders,dataBuffer,bufferLength) (pMMObj)->pFIFncs->pFIURLAccessFncs->pFncFI_SetURLStreamDataBuffer((pMMObj),(streamId),(pHeaders),(dataBuffer),(bufferLength))
/* DataAccessFncs */
#define flFI_NotifySharedObjectStatus(pMMObj,requestId,dataSize,status) (pMMObj)->pFIFncs->pFIDataAccessFncs->pFncFI_NotifySharedObjectStatus((pMMObj),(requestId),(dataSize),(status))
/* KeyInputFncs */
#define flFI_CancelInputText(pMMObj) (pMMObj)->pFIFncs->pFIKeyInputFncs->pFncFI_CancelInputText((pMMObj))
#define flFI_OfferKeyEvent(pMMObj,keyCode,eventCode) (pMMObj)->pFIFncs->pFIKeyInputFncs->pFncFI_OfferKeyEvent((pMMObj),(keyCode),(eventCode))
#define flFI_OfferKeyPressEvent(pMMObj,keyCode)  (pMMObj)->pFIFncs->pFIKeyInputFncs->pFncFI_OfferKeyPressEvent((pMMObj),(keyCode))
#define flFI_SetInputText(pMMObj,inputText) (pMMObj)->pFIFncs->pFIKeyInputFncs->pFncFI_SetInputText((pMMObj),(inputText))
/* MouseInputFncs */
#define flFI_OfferMouseEvent(pMMObj,xMousePos,yMousePos,mouseEvent) (pMMObj)->pFIFncs->pFIMouseInputFncs->pFncFI_OfferMouseEvent((pMMObj),(xMousePos),(yMousePos),(mouseEvent))
#define flFI_DoHitTest(pMMObj,xPos,yPos) (pMMObj)->pFIFncs->pFIMouseInputFncs->pFncFI_DoHitTest((pMMObj),(xPos),(yPos))
/* SoundControlFncs */
#define flFI_SetupDeviceSound(pMMObj,numFormats,formatInfo,mustbeCached) (pMMObj)->pFIFncs->pFISoundControlFncs->pFncFI_SetupDeviceSound((pMMObj),(numFormats),(formatInfo),(mustbeCached))
#define flFI_SetupStreamSound(pMMObj,pSoundInfo,pSetupInfo) (pMMObj)->pFIFncs->pFISoundControlFncs->pFncFI_SetupStreamSound((pMMObj),(pSoundInfo),(pSetupInfo))
#define flFI_StreamSoundBufferComplete(pMMObj) (pMMObj)->pFIFncs->pFISoundControlFncs->pFncFI_StreamSoundBufferComplete((pMMObj))
#define flFI_StreamSoundReset(pMMObj) (pMMObj)->pFIFncs->pFISoundControlFncs->pFncFI_StreamSoundReset((pMMObj))
#define flFI_NotifyDeviceSoundStatus(pMMObj,status) (pMMObj)->pFIFncs->pFISoundControlFncs->pFncFI_NotifyDeviceSoundStatus((pMMObj),(status))
/* PlayerEmbeddedVectorFontFncs */
#define flFI_SetVectorFontData(mm_object,pFontData,dataSize) (pMMObj)->pFIFncs->pFIPlayerEmbeddedVectorFontFncs->pFncFI_SetVectorFontData((mm_object),(pFontData),(dataSize))
#define flFI_SetVectorFontMap(mm_object,sansName,serifName,typewriterName) (pMMObj)->pFIFncs->pFIPlayerEmbeddedVectorFontFncs->pFncFI_SetVectorFontMap((mm_object),(sansName),(serifName),(typewriterName))
/* MIMETypeFncs */
#define flFI_SetupDeviceImage(pMMObj,numFormats,formatInfo) (pMMObj)->pFIFncs->pFIMIMETypeFncs->pFncFI_SetupDeviceImage((pMMObj),(numFormats),(formatInfo))
#define flFI_SetupDeviceVideo(pMMObj,numFormats,formatInfo) (pMMObj)->pFIFncs->pFIMIMETypeFncs->pFncFI_SetupDeviceVideo((pMMObj),(numFormats),(formatInfo))
/* SVGFncs */
#define flFI_SetSVGDataBuffer(pMMObj,svgURL,svgBuffer,bufferLength) (pMMObj)->pFIFncs->pFISVGFncs->pFncFI_SetSVGDataBuffer((pMMObj),(svgURL),(svgBuffer),(bufferLength))
#define flFI_GetSVGDimensions(pMMObj,width,height) (pMMObj)->pFIFncs->pFISVGFncs->pFncFI_GetSVGDimensions((pMMObj),(width),(height))
#define flFI_SetSVGViewportSize(pMMObj,width,height) (pMMObj)->pFIFncs->pFISVGFncs->pFncFI_SetSVGViewportSize((pMMObj),(width),(height))
#define flFI_SetBackgroundAlpha(pMMObj,bgalpha, blendWithBg) (pMMObj)->pFIFncs->pFIFlashPlayerControlFncs->pFncFI_SetBackgroundAlpha((pMMObj), (bgalpha),(blendWithBg))
/* imageFncs */
#define flFI_GetDecodeImageBuffer(pMMObj, pImageId, pImageInfo) (pMMObj)->pFIFncs->pFIImageDecodeFncs->pFncFI_GetDecodeImageBuffer((pMMObj), (pImageId), (pImageInfo))
#define flFI_NotifyImageDecodeStatus(pMMObj, pImageId, error) (pMMObj)->pFIFncs->pFIImageDecodeFncs->pFncFI_NotifyImageDecodeStatus((pMMObj), (pImageId), (error))
#define flFI_FI_SetupStreamSound(pMMObj, pSoundInfo, pSetupInfo) (pMMObj)->pFIFuncs->pFISoundControlFncs->pFncFI_SetupStreamSound((pMMObj), (pSoundInfo), (pSetupInfo))
/* video */
#define flFI_SetMaxVideoFramesToProcess(pMMObj, videoframe) (pMMObj)->pFIFncs->pFINativeVideoFncs->pFncFI_SetMaxVideoFramesToProcess((pMMObj), (videoframe))
/* web */
#define flFI_SetBaseURL(pMMObj, url) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetBaseURL((pMMObj), (url))
#define flFI_SetScriptAccess(pMMObj, pAccessLevel) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetScriptAccess((pMMObj), (pAccessLevel))
#define flFI_GetScriptAccess(pMMObj) (pMMObj->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_GetScriptAccess((pMMObj)))
#define flFI_SetFlashVars(pMMObj, values, useUTF8) (pMMObj)->pFIFncs->pFIAsApiFncs->pFncFI_AsApi((pMMObj), (values), (useUTF8))
#define flFI_GetBackgroundColor(pMMObj, color) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_GetBackgroundColor((pMMObj), (color))
#define flFI_TCurrentFrame(pMMObj, target, urlinfo) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_TCurrentFrame((pMMObj), (target), (urlinfo))
#define flFI_TCurrentLabel(pMMObj, target, urlinfo, wrapper) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_TCurrentLabel((pMMObj), (target), (urlinfo), (wrapper))
#define flFI_TGetProperty(pMMObj, target, urlinfo, wrapper) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_TGetProperty((pMMObj), (target), (urlinfo), (wrapper))
#define flFI_TSetProperty(pMMObj, target, urlinfo, value) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_TSetProperty((pMMObj), (target), (urlinfo), (value))
#define flFI_GetVariable2(pMMObj, name, urlinfo, wrapper) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_GetVariable2((pMMObj), (name), (urlinfo), (wrapper))
#define flFI_SetVariable2(pMMObj, name, value, urlinfo) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetVariable2((pMMObj), (name), (value), (urlinfo))
#define flFI_LoadLayer(pMMObj, url, layer, urlinfo) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_LoadLayer((pMMObj), (url), (layer), (urlinfo))
#define flFI_SetContainerSecurityContext(pMMObj, urlinfo) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetContainerSecurityContext((pMMObj), (urlinfo))
#define flFI_CanContainerAccessMovie(pMMObj, urlinfo, allow) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_CanContainerAccessMovie((pMMObj), (urlinfo), (allow))
#define flFI_SetScaleMode(pMMObj, mode) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetScaleMode((pMMObj), (mode))
#define flFI_GetScaleMode(pMMOb) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_GetScaleMode((pMMObj))
#define flFI_SetAlignMode(pMMObj, mode) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_SetAlignMode((pMMObj), (mode))
#define flFI_GetAlignMode(pMMObj) (pMMObj)->pFIFncs->pFIWebBrowsabilityFncs->pFncFI_GetAlignMode((pMMObj))
/* external api */
#define flFI_CallFunction(pMMObj, request, wrapper) (pMMObj)->pFIFncs->pFIExternalAPIFncs->pFncFI_CallFunction((pMMObj), (request), (wrapper))
#define flFI_SetReturnValueFromContainer(pMMObj, value) (pMMObj)->pFIFncs->pFIExternalAPIFncs->pFncFI_SetReturnValueFromContainer((pMMObj), (value))

#else /* SLIM_FLASHLITE_USE_DLL */
#define flFI_DestroyPlayer FI_DestroyPlayer
#define flFI_SetDisplayRect FI_SetDisplayRect
#define flFI_SetSWFDataBuffer FI_SetSWFDataBuffer
#define flFI_SetDirtyRect FI_SetDirtyRect
#define flFI_SetClippingRect FI_SetClippingRect
#define flFI_SetFrameBuffer FI_SetFrameBuffer
#define flFI_GetDirtyRect FI_GetDirtyRect
#define flFI_GetSWFDimensions FI_GetSWFDimensions
#define flFI_DoPlay FI_DoPlay
#define flFI_GetInterruptVariable FI_GetInterruptVariable
#define flFI_SetLooping FI_SetLooping
#define flFI_SetBackgroundColor FI_SetBackgroundColor
#define flFI_GetQuality FI_GetQuality
#define flFI_SetQuality FI_SetQuality
#define flFI_Pause FI_Pause
#define flFI_Resume FI_Resume
#define flFI_Stop FI_Stop
#define flFI_NotifyVideoStatus FI_NotifyVideoStatus
#define flFI_IsPlaying FI_IsPlaying
#define flFI_FrameNumber FI_FrameNumber
#define flFI_NumberOfFrames FI_NumberOfFrames
#define flFI_Rotate FI_Rotate
#define flFI_Translate FI_Translate
#define flFI_Scale FI_Scale
#define flFI_GetZoomAndPanEnabled FI_GetZoomAndPanEnabled
#define flFI_ResetTransform FI_ResetTransform
#define flFI_ConvertToUserSpace FI_ConvertToUserSpace
#define flFI_ConvertToViewportSpace FI_ConvertToViewportSpace
#define flFI_SetNativeCodePage FI_SetNativeCodePage
#define flFI_URLStreamOpened FI_URLStreamOpened
#define flFI_URLStreamSetFinalURL FI_URLStreamSetFinalURL
#define flFI_URLStreamDataLoaded FI_URLStreamDataLoaded
#define flFI_URLStreamClosed FI_URLStreamClosed
#define flFI_SetURLStreamDataBuffer FI_SetURLStreamDataBuffer
#define flFI_NotifySharedObjectStatus FI_NotifySharedObjectStatus
#define flFI_CancelInputText FI_CancelInputText
#define flFI_OfferKeyEvent FI_OfferKeyEvent
#define flFI_OfferKeyPressEvent FI_OfferKeyPressEvent
#define flFI_SetInputText FI_SetInputText
#define flFI_OfferMouseEvent FI_OfferMouseEvent
#define flFI_DoHitTest FI_DoHitTest
#define flFI_SetupDeviceSound FI_SetupDeviceSound
#define flFI_SetupStreamSound FI_SetupStreamSound
#define flFI_StreamSoundBufferComplete FI_StreamSoundBufferComplete
#define flFI_StreamSoundReset FI_StreamSoundReset
#define flFI_NotifyDeviceSoundStatus FI_NotifyDeviceSoundStatus
#define flFI_SetVectorFontData FI_SetVectorFontData
#define flFI_SetVectorFontMap FI_SetVectorFontMap
#define flFI_SetupDeviceImage FI_SetupDeviceImage
#define flFI_SetupDeviceVideo FI_SetupDeviceVideo
#define flFI_SetSVGDataBuffer FI_SetSVGDataBuffer
#define flFI_GetSVGDimensions FI_GetSVGDimensions
#define flFI_SetSVGViewportSize FI_SetSVGViewportSize
#define flFI_SetBackgroundAlpha FI_SetBackgroundAlpha
#define flFI_GetDecodeImageBuffer FI_GetDecodeImageBuffer
#define flFI_NotifyImageDecodeStatus FI_NotifyImageDecodeStatus
#define flFI_FI_SetupStreamSound FI_SetupStreamSound
#define flFI_SetMaxVideoFramesToProcess FI_SetMaxVideoFramesToProcess
#define flFI_SetBaseURL FI_SetBaseURL
#define flFI_SetScriptAccess FI_SetScriptAccess
#define flFI_GetScriptAccess FI_GetScriptAccess
#define flFI_SetFlashVars FI_SetFlashVars
#define flFI_GetBackgroundColor FI_GetBackgroundColor
#define flFI_TCurrentFrame FI_TCurrentFrame
#define flFI_TCurrentLabel FI_TCurrentLabel
#define flFI_TGetProperty FI_TGetProperty
#define flFI_TSetProperty FI_TSetProperty
#define flFI_GetVariable2 FI_GetVariable2
#define flFI_SetVariable2 FI_SetVariable2
#define flFI_LoadLayer FI_LoadLayer
#define flFI_SetContainerSecurityContext FI_SetContainerSecurityContext
#define flFI_CanContainerAccessMovie FI_CanContainerAccessMovie
#define flFI_SetScaleMode FI_SetScaleMode
#define flFI_GetScaleMode FI_GetScaleMode
#define flFI_SetAlignMode FI_SetAlignMode
#define flFI_GetAlignMode FI_GetAlignMode
#define flFI_CallFunction FI_CallFunction
#define flFI_SetReturnValueFromContainer FI_SetReturnValueFromContainer

#endif /* SLIM_FLASHLITE_USE_DLL */

/* FI Functions */
void TFlashLitePlugin_FISetLooping(NPP instance, slim_bool loop);
void TFlashLitePlugin_FISetBackgroundColor(NPP instance, TColor bgcolor);
void TFlashLitePlugin_FISetQuality( NPP instance, slim_short quality );
unsigned short TFlashLitePlugin_FISetSWFDataBuffer(NPP instance, void* swfBuffer, slim_int bufferLength, slim_short inlineContent);
short TFlashLitePlugin_FISetDisplayRect(NPP instance);
void TFlashLitePlugin_FISetBackgroundAlpha(NPP instance, unsigned short bgalpha, unsigned short blendWithBg);
unsigned short TFlashLitePlugin_FISetFrameBuffer(NPP instance, void* bufferPtr, NPWindow* window);
unsigned short TFlashLitePlugin_FIFrameNumber( NPP instance );
unsigned short TFlashLitePlugin_FINumberOfFrames( NPP instance );
short* TFlashLitePlugin_FIGetInterruptVariable( NPP instance );
void TFlashLitePlugin_FIStop( NPP instance );
void TFlashLitePlugin_FIPause( NPP instance );
void TFlashLitePlugin_FIResume( NPP instance );
unsigned short TFlashLitePlugin_FIDoPlay(NPP instance, slim_bool forceRender);
void TFlashLitePlugin_OfferKeyEvent( NPP instance, slim_int in_KeyCode, slim_int in_event_type );
void TFlashLitePlugin_OfferMouseEvent( NPP instance, slim_int in_pointx, slim_int in_pointy, slim_int in_event_type );
unsigned short TFlashLitePlugin_FIDoHitTest(NPP instance, slim_int in_pointx, slim_int in_pointy);
unsigned short TFlashLitePlugin_FIIsPlaying( NPP instance );
slim_bool TFlashLitePlugin_FIURLStreamOpened(NPP instance, TFlashLiteStream *flstream, slim_int length);
void TFlashLitePlugin_FIURLStreamClosed(NPP, unsigned short, unsigned short, unsigned int);
TFlashObject* TFlashLitePlugin_CreateFlashPlayer(NPP instance, void* memoryPool, slim_int size);
void TFlashLitePlugin_FIDestroyPlayer(NPP instance);
void TFlashLitePlugin_FINotifyDeviceSoundStatus(NPP instance, unsigned short in_status);
short TFlashLitePlugin_FIGetQuality(NPP instance);
struct FI_DecodeImageInfo* TFlashLitePlugin_FIGetDecodeImageBuffer(NPP instance, unsigned long pImageId, const struct FI_ImageInfo* pImageInfo);
short TFlashLitePlugin_FINotifyImageDecodeStatus(NPP instance, unsigned long pImageId, short error);
void TFlashLitePlugin_FISetScriptAccess(NPP instance, slim_int in_value);
void TFlashLitePlugin_FISetFlashVars(NPP instance, TString in_str);
slim_int TFlashLitePlugin_FIGetBackgroundColor(NPP instance, TColor *color);
void TFlashLitePlugin_FISetScaleMode(NPP instance, slim_int mode);
void TFlashLitePlugin_FISetAlignMode(NPP instance, slim_int mode);
#ifdef SLIM_FLASHLITE_CONFIG_USE_MSO
slim_bool TFlashLitePlugin_NotifyMSO_Append(NPP instance, unsigned long in_requestid, unsigned long in_datasize, short in_status);
void TFlashLitePlugin_NotifyMSO_Remove(NPP instance, unsigned long in_requestid);
void TFlashLitePlugin_NotifyMSO_RemoveAll(NPP instance);
void TFlashLitePlugin_FINotifySharedObjectStatus(NPP instance);
#endif /*SLIM_FLASHLITE_CONFIG_USE_MSO*/

#ifdef SLIM_FLASHLITE_CONFIG_USE_NETFRONT_IMAGE_DECODER
void FlashLite_DecodeImageProgress(NPP instance);
#endif

SLIM_END_C_LINKAGE
#endif/*SLIM_CONFIG_USE_FLASHLITE*/

#endif /* end SLIM_NSP_FLASHLITE_HEADER */


