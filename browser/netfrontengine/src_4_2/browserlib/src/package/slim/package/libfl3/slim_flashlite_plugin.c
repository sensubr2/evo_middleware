
/*
	slim_flashlite_plugin.c
	Copyright(c) 2005-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*  */

#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/package/fl3/flapi.h>
#include <slim/package/fl3/slimfl.h>


#ifdef SLIM_CONFIG_USE_FLASHLITE
/* Public API */

const static slim_char hex_table[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

static slim_bool
TBrowser_SetFlashLiteClassUserDataByType(TBrowser *self, slim_int in_type, slim_opaque in_user_data)
{
	slim_split_ss	ss;
	slim_char		*mime;
	slim_pix		pix;
	TNSPlugin_Class *nsp_class;
	TFlashLiteClass	*flclass;

	mime = MIMEInfo_IDToCS(TBrowser_MIMEInfoClass(self), in_type);
	if (mime == slim_nil) {
		return slim_false;
	}
	
	SLIM_SPLIT_SS_SET(ss, mime, slim_strlen(mime));
	pix = TNSPlugin_FindClass(&self->fNSPlugin, &ss, slim_nil, slim_nil, slim_nil);
	if (!pix) {
		return slim_false;
	}

	nsp_class = TNSPlugin_LockItem(&self->fNSPlugin, pix);
	flclass = (TFlashLiteClass *)nsp_class->fUserData;
	TNSPlugin_UnlockItem(&self->fNSPlugin, pix);

	flclass->fUserData = in_user_data;
	return slim_true;
}

SLIM_API void
TBrowser_SetFlashLiteClassUserData(TBrowser *self, slim_opaque in_user_data)
{
	TBrowser_SetFlashLiteClassUserDataByType(self, SLIM_MIME_APPLICATION_X_SHOCKWAVE_FLASH, in_user_data);
#ifdef SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE
	TBrowser_SetFlashLiteClassUserDataByType(self, SLIM_FLASHLITE_EX_MIMETYPE_ID, in_user_data);
#endif
}

SLIM_API slim_int
TFlashLitePlugin_PlayerState(NPP instance, slim_bool *out_visible)
{
	TFlashLitePData*	pdata;
	TRect				view;
	
	if (!instance) 
		return SLIM_FLASHLITE_STATE_NOTARGET;
	pdata = NPP2PData(instance);
	if (!pdata)
		return SLIM_FLASHLITE_STATE_UNREADIED;
		
	if (out_visible != slim_nil) {
		FlashLite_GetViewportRect(instance, &view);
		*out_visible = TRect_IntersectRect(&view, PData_Area(pdata), slim_nil);
	}
	return PData_PlayState(pdata);
}

SLIM_API slim_bool
TFlashLitePlugin_Play(NPP instance, slim_int *out_last_state)
{
	TBrowser *browser;
	slim_bool	res;
	
	SLIM_ASSERT(instance);
	
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}

	res = slim_false;
	switch (NPP_PlayState(instance)) {
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_STOPPED:
	case SLIM_FLASHLITE_STATE_FINISHED:
		res = slim_true;
		break;
	case SLIM_FLASHLITE_STATE_PAUSED:
		TFlashLitePlugin_FIResume(instance);
		res = slim_true;
		break;
	case SLIM_FLASHLITE_STATE_PLAYING:
		res = slim_false;
		break;
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_DESTROYED:
	case SLIM_FLASHLITE_STATE_HALTING:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	if (res) {
		SLIM_DP(("Call TFlashLitePlugin_Play: 0x%08x", instance));
		*out_last_state = NPP_PlayState(instance);
		NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_PLAYING);
		FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
		browser = APA_Browser(instance);
		if( browser->fWakeUpCallback ){
			(*browser->fWakeUpCallback)(browser->fWakeUpCallbackAux);
		}
	}

	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Pause(NPP instance, slim_int *out_last_state)
{
	slim_bool	res;
	
	SLIM_ASSERT(instance);
	
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}

	res = slim_false;
	switch (NPP_PlayState(instance)) {
	case SLIM_FLASHLITE_STATE_PLAYING:
		TFlashLitePlugin_FIPause(instance);
		res = slim_true;
		break;
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_STOPPED:
	case SLIM_FLASHLITE_STATE_FINISHED:
		res = slim_false;
		break;
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_DESTROYED:
	case SLIM_FLASHLITE_STATE_HALTING:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	if (res) {
		*out_last_state = NPP_PlayState(instance);
		SLIM_DP(("Call TFlashLitePlugin_Pause"));
		NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_PAUSED);
		APA_KillTimer(instance);
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Stop(NPP instance, slim_int *out_last_state)
{
	slim_bool	res;
	
	SLIM_ASSERT(instance);
	
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}
	
	res = slim_false;
	switch (NPP_PlayState(instance)) {
	case SLIM_FLASHLITE_STATE_PLAYING:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_FINISHED:
		res = slim_true;
		TFlashLitePlugin_FIStop(instance);
		break;
	case SLIM_FLASHLITE_STATE_STOPPED:
		break;
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_DESTROYED:
	case SLIM_FLASHLITE_STATE_HALTING:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	if (res) {
		SLIM_DP(("Call TFlashLitePlugin_Stop: 0x%08x", instance));
		*out_last_state = NPP_PlayState(instance);
		NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_STOPPED);
		APA_KillTimer(instance);
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Destroy(NPP instance, slim_int *out_last_state)
{
	slim_bool	res;
	
	/*check Flash object*/
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}

	/*check player state*/
	res = slim_false;
	switch (NPP_PlayState(instance)) {
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_PLAYING:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_FINISHED:
	case SLIM_FLASHLITE_STATE_STOPPED:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_DP(("Call TFlashLitePlugin_DestroyPlayer: 0x%08x", instance));
		*out_last_state = NPP_PlayState(instance);
		NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_DYING);
		TFlashLitePlugin_DestroyPlayer(instance);
		NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_DESTROYED);
		APA_KillTimer(instance);
		res = slim_true;
		break;
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_DESTROYED:
	case SLIM_FLASHLITE_STATE_HALTING:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Restore(NPP instance, slim_int *out_last_state)
{
	TBrowser *browser;
	slim_bool	res;
	
	/*check Flash object*/
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}

	/*check player state*/
	res = slim_false;
	switch (NPP_PlayState(instance)) {
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_PLAYING:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_FINISHED:
	case SLIM_FLASHLITE_STATE_STOPPED:
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_HALTING:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	case SLIM_FLASHLITE_STATE_DESTROYED:
		SLIM_DP(("Call TFlashLitePlugin_Restore: 0x%08x", instance));
		*out_last_state = NPP_PlayState(instance);
		if (NPP_CanMemState(instance)) {
			res = TFlashLitePlugin_RestorePlayer(instance);
		} else {
			NPP_SetPlayState(instance, SLIM_FLASHLITE_STATE_NOTMEMALLOC);
			FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
			browser = APA_Browser(instance);
			if( browser->fWakeUpCallback ){
				(*browser->fWakeUpCallback)(browser->fWakeUpCallbackAux);
			}
			res = slim_true;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Interrupt(NPP instance, slim_int *out_last_state)
{
	slim_bool	res;
	slim_int	status;
	slim_short*	interrupt;
	
	/*check Flash object*/
	if (!out_last_state) {
		return slim_false;
	}
	if (!instance) {
		SLIM_ASSERT(slim_false);
		*out_last_state = SLIM_FLASHLITE_STATE_NOTARGET;
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		SLIM_ASSERT(slim_false);
		*out_last_state = NPP_PlayState(instance);
		return slim_false;
	}

	interrupt = NPP_Interrupt(instance);
	if (!interrupt) {
		return slim_false;
	}

	/*check player state*/
	res = slim_false;
	status = NPP_PlayState(instance); 
	switch (status) {
	case SLIM_FLASHLITE_STATE_NOTPLAYING:
	case SLIM_FLASHLITE_STATE_UNREADIED:
	case SLIM_FLASHLITE_STATE_PLAYING:
	case SLIM_FLASHLITE_STATE_PAUSED:
	case SLIM_FLASHLITE_STATE_FINISHED:
	case SLIM_FLASHLITE_STATE_STOPPED:
		SLIM_DP(("Call TFlashLitePlugin_Interrupt: 0x%08x", instance));
		*out_last_state = status;
		*interrupt = INTERRUPTSTATE_INTERRUPT;	/*set to interrupt*/
		res = slim_true;
		break;
	case SLIM_FLASHLITE_STATE_NOTARGET:
	case SLIM_FLASHLITE_STATE_NOTMEMALLOC:
	case SLIM_FLASHLITE_STATE_DYING:
	case SLIM_FLASHLITE_STATE_DESTROYED:
	case SLIM_FLASHLITE_STATE_HALTING:
	case SLIM_FLASHLITE_STATE_INTERRUPTED:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = slim_false;
		*out_last_state = SLIM_FLASHLITE_STATES;
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_Revert(NPP instance)
{
	slim_bool	res;
	slim_short*	interrupt;
	
	/*check Flash object*/
	if (!instance) {
		return slim_false;
	}
	if (!NPP_FlashObject(instance)) {
		return slim_false;
	}

	res = slim_false;
	/*check player status*/
	if (NPP_PlayState(instance) == SLIM_FLASHLITE_STATE_INTERRUPTED) {
		interrupt = NPP_Interrupt(instance);
		if (interrupt) {
			SLIM_DP(("Call TFlashLitePlugin_Revert: 0x%08x", instance));
			*interrupt = INTERRUPTSTATE_NOINTERRUPT;
			FlashLite_SetTimer(instance, FL_FRAME_INTERVAL_MIN);
			NPP_SetPlayState(instance, NPP_RevertState(instance));
			res = slim_true;
		}
	} else {
		SLIM_ASSERT(slim_false);
	}
	return res;
}

SLIM_API slim_bool
TFlashLitePlugin_GetPlayerInfo(NPP instance, TFlashLitePlayerInfo *out_status)
{
	TRect	rect;

	if (!instance) {
		return slim_false;
	}
	if (out_status == slim_nil) {
		return slim_true;
	}

	rect = *NPP_Area(instance);
	out_status->width = rect.fWidth;
	out_status->height = rect.fHeight;
	out_status->bg_flag = (NPP_IsParamParsed(instance, PARAM_PARSED_BGCOLOR) || NPP_IsAttrParsed(instance, PARAM_PARSED_BGCOLOR)) ? slim_true : slim_false;
	out_status->bgcolor = NPP_BgColor(instance);
	out_status->loop = (slim_short)NPP_Loop(instance);
	out_status->quality = (slim_short)NPP_Quality(instance);

	return slim_true;
}

SLIM_API void
TFlashLitePlugin_SetLoop(NPP instance, slim_short loop)
{
	NPP_SetLoop(instance, loop);
	TFlashLitePlugin_FISetLooping(instance, loop);
}

SLIM_API void 
TFlashLitePlugin_SetBgcolor(NPP instance, TColor color)
{
	TFlashLitePData	*pdata;

	pdata = NPP2PData(instance);
	PData_SetBgColor(pdata, color);
	PData_SetParamParsed(pdata, PARAM_PARSED_BGCOLOR);
	TFlashLitePlugin_FISetBackgroundColor(instance, color);
}

SLIM_API void
TFlashLitePlugin_SetQuality(NPP instance, slim_short quality)
{
	NPP_SetQuality(instance, quality);
	TFlashLitePlugin_FISetQuality(instance, quality);
}

SLIM_API void
TFlashLitePlugin_setCanMemAlloc(NPP instance, slim_bool canMemAlloc)
{
	TFlashLitePData	*pdata;
	TBrowser		*browser;

	pdata = NPP2PData(instance);
	PData_SetCanMemState(pdata, canMemAlloc);

	FlashLite_SetTimer(instance, SLIM_FLASHLITE_RETRYMEM);
	/* browser wake up */
	browser = APA_Browser(instance);
	if (browser->fWakeUpCallback) {
		(*browser->fWakeUpCallback)(browser->fWakeUpCallbackAux);
	}
}

SLIM_API slim_bool
TFlashLitePlugin_IsInline(NPP instance)
{
	return NPP_IsInline(instance);
}

SLIM_API void
TFlashLitePlugin_SetInputText(NPP instance, const slim_char *newString, slim_int newStrLen, slim_int in_charset)
{
	struct FI_Text text;
	slim_char *str_buf;
	slim_int str_len;
	slim_int str_len_cmp;
	TFlashLiteClass	*flclass;

	SLIM_ASSERT(instance);
	
	str_buf = slim_nil;

	if (!newString || !NPP_FlashObject(instance)) {
		return;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (!flclass) {
		return;
	}

	slim_memset(&text, 0, sizeof(struct FI_Text));

	if (flclass->fPlayerConfig & FI_UseUTF16EncodingForm) {
			str_len = slimI18NConvertCustom(slim_nil, (slim_char *)newString, newStrLen, SLIM_FLASHLITE_UTF16_CHARSET, in_charset, &str_len_cmp);
			if (str_len < 0){
				return;
			}
			str_buf = (slim_char *)NPN_MemAlloc(str_len + 2);
			if (!str_buf) {
				return;
			}
			slim_memset(str_buf, 0x00, str_len + 2);
			str_len = slimI18NConvertCustom(str_buf, (slim_char *)newString, newStrLen, SLIM_FLASHLITE_UTF16_CHARSET, in_charset, &str_len_cmp);

			text.textEncoding = FI_UTF16EncodingForm;
			text.textLen = str_len;
			text.text.utf16String = (const FI_UTF16Char *)str_buf;
	} else {
			str_len = slimI18NConvertCustom(slim_nil, (slim_char *)newString, newStrLen, SLIM_FLASHLITE_NATIVE_CHARSET, in_charset, &str_len_cmp);
			if (str_len < 0){
				return;
			}
			str_buf = (slim_char *)NPN_MemAlloc(str_len + 2);
			if (!str_buf) {
				return;
			}
			slim_memset(str_buf, 0x00, str_len + 2);
			str_len = slimI18NConvertCustom(str_buf, (slim_char *)newString, newStrLen, SLIM_FLASHLITE_NATIVE_CHARSET, in_charset, &str_len_cmp);

			text.textEncoding = FI_NativeEncodingForm;
			text.textLen = str_len;
			text.text.cString = (const char *)str_buf;
	}
	
	flFI_SetInputText(NPP_FlashObject(instance), &text);

	if (str_buf){
		NPN_MemFree(str_buf);
	}
}

SLIM_API void
TFlashLitePlugin_CancelInputText(NPP instance)
{
	SLIM_ASSERT(instance);
	
	if (!NPP_FlashObject(instance)) {
		return;
	}
	flFI_CancelInputText(NPP_FlashObject(instance));
}


SLIM_API slim_bool
TFlashLitePlugin_GetFrameBuffer(NPP instance, unsigned char** out_buffer, unsigned short* out_width, unsigned short* out_height)
{
	TFlashLitePData*	pdata;
	NPWindow*			window;
	slim_bool			res;
	
	SLIM_ASSERT(instance);
	
	pdata = NPP2PData(instance);
	SLIM_ASSERT(pdata);
	
	if (out_buffer) {
		*out_buffer = PData_FrameBuffer(pdata);
	}
	window = PData_NPWindow(pdata);
	if (out_width) {
		*out_width = (unsigned short)window->width;
	}
	if (out_height) {
		*out_height = (unsigned short)window->height;
	}
	
	if (!PData_FrameBuffer(pdata)) {
		res = slim_false;
	} else {
		res = slim_true;
	}
	
	return res;
}

SLIM_API slim_int
TFlashLitePlugin_GetContentType(NPP instance)
{
	TFlashLitePData	*pdata;
	TContent content;

	pdata = NPP2PData(instance);
	content = PData_RootContent(pdata);
	if (!content) {
		return SLIM_MIME_UNKNOWN;
	}
	return TContent_ContentType(content);
}

SLIM_API void
TFlashLitePlugin_NotifyDeviceSoundStatus(NPP instance, unsigned short in_status)
{
	TFlashLitePlugin_FINotifyDeviceSoundStatus(instance,in_status);
}

SLIM_API slim_int
TFlashLitePlugin_NotifyRequestStatus(NPP instance)
{
	TFlashLitePData	*pdata;
	slim_pix		pix;
	slim_int		status;

	pdata = NPP2PData(instance);
	pix = TSpecList_First(PData_StreamList(pdata));
	if (pix) {
		return SLIM_FLASHLITE_REQUESTSTATUS_PENDING;
	}
	status = PData_RequestStatus(pdata);
	PData_SetRequestStatus(pdata, SLIM_FLASHLITE_REQUESTSTATUS_NOTMADE);
	return status;
}

SLIM_API TString
TFlashLitePlugin_GetObjectId(NPP instance)
{
	return NPP_ObjectId(instance);
}

SLIM_API void
TFlashLitePlugin_StreamSoundBufferComplete(NPP instance)
{
	TFlashObject* object;

	SLIM_ASSERT(instance);
	
	object = NPP_FlashObject(instance);

	if (object) {
		flFI_StreamSoundBufferComplete(object);
	}
}

SLIM_API void
TFlashLitePlugin_StreamSoundReset(NPP instance)
{
	TFlashObject* object;

	SLIM_ASSERT(instance);

	object = NPP_FlashObject(instance);

	if (object) {
		flFI_StreamSoundReset(object);
	}
}

SLIM_API struct FI_DecodeImageInfo*
TFlashLitePlugin_GetDecodeImageBuffer(NPP instance, unsigned long pImageId, const struct FI_ImageInfo* pImageInfo)
{
	return TFlashLitePlugin_FIGetDecodeImageBuffer(instance, pImageId, pImageInfo);
}

SLIM_API short
TFlashLitePlugin_NotifyImageDecodeStatus(NPP instance, unsigned long pImageId, short error)
{
	return TFlashLitePlugin_FINotifyImageDecodeStatus(instance, pImageId, error);
}

SLIM_API void
TFlashLitePlugin_SetMaxVideoFramesToProcess(NPP instance, slim_int in_frames)
{
	SLIM_ASSERT(instance);

	if (in_frames <= 0) {
		return;
	}

	NPP_SetMaxVideoFrames(instance, (slim_word)in_frames | FLASHLITE_NEED_SET_MAX_VIDEO_FRAMES);
}

SLIM_API slim_word
TFlashLitePlugin_GetFrameInterval(NPP instance)
{
	SLIM_ASSERT(instance);
	
	return NPP_OriginalFrameInterval(instance);
}

SLIM_API SI_Error
TFlashLitePlugin_SIConvertCStringToUTF16String(struct MM_Object* pMMObj,
												const char* srcCString,
												struct FI_ReturnString* dstUTF16String)
{
	slim_split_ss	ss;
	slim_int		dst_len;
	FI_UTF16Char	*buf_utf;
	unsigned short	err;
	
	SLIM_SPLIT_SS_SET(ss, (slim_char *)srcCString, slim_strlen((slim_char *)srcCString));
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_FLASHLITE_NATIVE_CHARSET);
	buf_utf = NPN_MemAlloc(dst_len + sizeof(FI_UTF16Char) + 1);
	if (!buf_utf) {
		return 0;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf_utf, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_FLASHLITE_NATIVE_CHARSET);
		buf_utf[dst_len / 2] = 0;
	} else {
		buf_utf[0] = 0;
	}
	
	err = dstUTF16String->SetUTF16String(dstUTF16String, buf_utf);
	NPN_MemFree(buf_utf);
	if (0 == err) {
		return 0;
	}
	return 1;
}

SLIM_API SI_Error
TFlashLitePlugin_SIConvertUTF16StringToCString(struct MM_Object* pMMObj,
												const FI_UTF16Char* srcString,
												struct FI_ReturnString* dstCString)
{
	slim_split_ss	ss;
	slim_int		i, src_len, dst_len;
	slim_char		*buf_native;
	unsigned short	err;

	for (i = 0; ; i++) {
		if (0 == srcString[i]) {
			break;
		}
	}
	src_len = i * 2;
	SLIM_SPLIT_SS_SET(ss, (slim_char *)srcString, src_len);
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_NATIVE_CHARSET, SLIM_FLASHLITE_UTF16_CHARSET);
	buf_native = NPN_MemAlloc(dst_len + 1);
	if (!buf_native) {
		return 0;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf_native, &ss, SLIM_FLASHLITE_NATIVE_CHARSET, SLIM_FLASHLITE_UTF16_CHARSET);
		buf_native[dst_len] = 0;
	} else {
		buf_native[0] = 0;
	}
	
	err = dstCString->SetCString(dstCString, (const char*)buf_native);

	NPN_MemFree(buf_native);
	if (0 == err) {
		return 0;
	}
	return 1;
}

static slim_int
TFlashLitePlugin_CheckRequest(NPP instance, slim_int in_control_flag, unsigned short in_eventCode)
{
	TFlashLitePData	*pdata;
	slim_int ret = FLASHLITE_CHECK_REQUEST_OK;

	pdata = NPP2PData(instance);
	
	if (!(in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_INLINE)) {
		if (PData_IsInline(pdata)) {
			return FLASHLITE_CHECK_REQUEST_FAIL_INLINE;
		}
	}
	
	switch (in_eventCode) {
	case FI_EventNoEvent:
		if (PData_IsInline(pdata)) {
			if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_DISABLE_NOEVENT_INLINE) {
				return FLASHLITE_CHECK_REQUEST_FAIL_INLINE;
			}
		}
		if (PData_PageSave(pdata)) {
			 /* Inhibit requesting the URL without key-input in PageSave mode */
			return FLASHLITE_CHECK_REQUEST_FAIL_PAGESAVE;
		}
#ifdef SLIM_FLASHLITE_CONFIG_SUPPORT_EX_MIMETYPE
		if (PData_RootContent(pdata) && TContent_ContentType(PData_RootContent(pdata)) == SLIM_FLASHLITE_EX_MIMETYPE_ID) {
			return ret;
		}
#endif
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_NOEVENT) {
			return ret;
		}
		break;
	case FI_EventKeyDown:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEYDOWN) {
			return ret;
		}
		break;
    case FI_EventKeyUp:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEYUP) {
			return ret;
		}
		break;
    case FI_EventKey:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_KEY) {
			return ret;
		}
		break;
    case FI_EventMouseDown:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEDOWN) {
			return ret;
		}
		break;
    case FI_EventMouseUp:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEUP) {
			return ret;
		}
		break;
    case FI_EventMouseMove:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_MOUSEMOVE) {
			return ret;
		}
		break;
    case FI_EventHost:
		if (in_control_flag & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_HOST) {
			return ret;
		}
		break;
	default:
		break;
	}
	return FLASHLITE_CHECK_REQUEST_FAIL_FORBIDDEN;
}

static TURLString
TFlashLitePlugin_MakeMailString(NPP instance, struct FI_GetURLCallInfo* pGetURLInfo)
{
	TBrowser		*browser;
	TURLString		url_s;
	TURLString		baseurl_s;
	slim_split_ss	ss;
	slim_char		*buf, *utf_buf;
	slim_int		len, dst_len;
	slim_int		err;
	slim_int		from_charset;

	buf = NPN_MemAlloc(pGetURLInfo->urlLength + 1);
	if (!buf) {
		return 0;
	}

	if (pGetURLInfo->isURLEncoded) {		
		len = slim_url_format_unescape_ss(buf, (slim_char *)pGetURLInfo->url, pGetURLInfo->urlLength);
		SLIM_SPLIT_SS_SET(ss, (slim_char *)buf, len);
	} else {
		len = pGetURLInfo->urlLength;
		slim_memcpy(buf, (slim_char *)pGetURLInfo->url, len);
		buf[len] = 0;
		SLIM_SPLIT_SS_SET(ss, (slim_char *)buf, len);
	}
	
	if (pGetURLInfo->isUTF8) {
		from_charset = SLIM_CHARSET_UTF_8;
	} else {
		from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
	}
	
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_ARCH_CHARSET, from_charset);
	utf_buf = NPN_MemAlloc(dst_len + 1);
	if (!utf_buf) {
		NPN_MemFree(buf);
		return 0;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(utf_buf, &ss, SLIM_FLASHLITE_ARCH_CHARSET, from_charset);
		utf_buf[dst_len] = 0;
	} else {
		utf_buf[0] = 0;
	}

	browser = APA_Browser(instance);
	baseurl_s = APA_BaseURL(instance);

	err = slim_www_make_html_url_nocdata(baseurl_s, utf_buf, dst_len, 
											SLIM_FLASHLITE_ARCH_CHARSET, SLIM_FLASHLITE_ARCH_CHARSET,
											&browser->fURLSchemeInfoClass, &url_s, slim_nil);
	NPN_MemFree(utf_buf);
	NPN_MemFree(buf);
	if (err != SLIM_E_OK){
		return 0;
	}
	return url_s;
}

TString
FlashLite_EscapeUTF16StringForJS(slim_char *in_str, slim_bool in_escape_quote)
{
	TString str;
	TStringFormatCookie format;
	slim_half *src;
	
	str = String_NewCS(SLIM_T(""));
	if (!str) {
		return slim_nil;
	}

	TString_StartFormat(str, &format);
	src = (slim_half *)in_str;
	while (*src != 0) {
		if (*src < 0x80 && (!in_escape_quote || (*src != '\'' && *src != '\"'))) {
			if (!TString_FormatChar(str, &format, *src)) {
				goto error_exit;
			}
		} else {
			if (!TString_FormatCS(str, &format, SLIM_T("\\u"))) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[*src / 0x1000])) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[(*src & 0x0F00) / 0x100])) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[(*src & 0x00F0) / 0x10])) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[*src & 0x000F])) {
				goto error_exit;
			}
		}
		src++;
	}
	TString_EndFormat(str, &format);
	return str;

error_exit:
	TString_EndFormat(str, &format);
	TString_Delete(str);
	return slim_nil;
}

static TURLString
FlashLite_MakeJSString(slim_char *in_str, slim_bool in_utf8)
{
	TURLString		url_s;
	TString			jsstring;
	slim_split_ss	ss;
	slim_char		*buf, *utf_buf;
	slim_int		len, dst_len;
	slim_int		from_charset;

	buf = NPN_MemAlloc(slim_strlen(in_str) + 1);
	if (!buf) {
		return slim_nil;
	}
	len = slim_url_format_unescape_ss(buf, in_str, slim_strlen(in_str));
	SLIM_SPLIT_SS_SET(ss, buf, len);

	in_utf8 = slim_true; /* Flash engine does not set this flag, set true for test implement */

	if (in_utf8) {
		from_charset = SLIM_CHARSET_UTF_8;
	} else {
		from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
	}

	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_UTF16_CHARSET, from_charset);
	utf_buf = NPN_MemAlloc(dst_len + 2);
	if (!utf_buf) {
		NPN_MemFree(buf);
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(utf_buf, &ss, SLIM_FLASHLITE_UTF16_CHARSET, from_charset);
		utf_buf[dst_len] = 0;
		utf_buf[dst_len + 1] = 0;
	} else {
		utf_buf[0] = 0;
		utf_buf[1] = 0;
	}
	NPN_MemFree(buf);

	jsstring = FlashLite_EscapeUTF16StringForJS(utf_buf, slim_false);
	NPN_MemFree(utf_buf);
	if (!jsstring) {
		return slim_nil;
	}

	url_s = URLString_NewTS(jsstring);
	TString_Delete(jsstring);
	return url_s;
}

static TString
FlashLite_SpecialEscapeString(slim_char *in_str)
{
	TStringFormatCookie format;
	TString	str;
	const slim_char *c = (const slim_char *)in_str;

	SLIM_ASSERT(c != slim_nil);

	str = String_NewSS(slim_nil, 0);
	if (!str) {
		return slim_nil;
	}
	TString_StartFormat(str, &format);

	while (*c) {
		/* Adobe's escape */
		if (((*c >= '0') && (*c <= '9')) || ((*c >= 'A') && (*c <= 'Z')) || ((*c >= 'a') && (*c <= 'z'))
			 || (*c == '$') || (*c == '&') || (*c == '+') || (*c == ',') || (*c == '/')
			 || (*c == ':') || (*c == ';') || (*c == '=') || (*c == '?') || (*c == '@'))
		{
			if (!TString_FormatChar(str, &format, *c)) {
				goto error_exit;
			}
		} else {
			if (!TString_FormatChar(str, &format, '%')) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[*c / 16])) {
				goto error_exit;
			}
			if (!TString_FormatChar(str, &format, hex_table[*c % 16])) {
				goto error_exit;
			}
		}
		c++;
	}

	TString_EndFormat(str, &format);
	return str;

error_exit:
	TString_EndFormat(str, &format);
	TString_Delete(str);
	return slim_nil;
}

static slim_char *
FlashLite_ConvertEncoding(slim_char *in_str, slim_bool in_url_encoded, slim_int in_to_chset, slim_int in_from_chset)
{
	TString			str;
	slim_split_ss	ss;
	slim_char		*buf1, *buf2;
	slim_int		len, dst_len;

	if (in_to_chset == in_from_chset) {
		buf1 = NPN_MemAlloc(slim_strlen(in_str) + 1);
		if (!buf1) {
			return slim_nil;
		}
		slim_strcpy(buf1, in_str);
		return buf1;
	}

	buf1 = NPN_MemAlloc(slim_strlen(in_str) + 1);
	if (!buf1) {
		return slim_nil;
	}
	if (in_url_encoded) {
		len = slim_url_format_unescape_ss(buf1, in_str, slim_strlen(in_str));
		SLIM_SPLIT_SS_SET(ss, buf1, len);
	} else {
		len = slim_strlen(in_str);
		slim_strcpy(buf1, in_str);
		SLIM_SPLIT_SS_SET(ss, buf1, len);
	}

	dst_len = CharSet_Convert(slim_nil, &ss, in_to_chset, in_from_chset);
	buf2 = NPN_MemAlloc(dst_len + 2);
	if (!buf2) {
		NPN_MemFree(buf1);
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf2, &ss, in_to_chset, in_from_chset);
		buf2[dst_len] = 0;
		buf2[dst_len + 1] = 0;
	} else {
		buf2[dst_len] = 0;
		buf2[dst_len + 1] = 0;
	}
	NPN_MemFree(buf1);

	if (!in_url_encoded) {
		return buf2;
	} else {
		str = FlashLite_SpecialEscapeString(buf2);
		if (!str) {
			NPN_MemFree(buf2);
			return slim_nil;
		}
		NPN_MemFree(buf2);
		buf2 = NPN_MemAlloc(TString_Length(str) + 1);
		if (buf2) {
			slim_strcpy(buf2, TString_Lock(str));
			TString_Unlock(str);
		}
		TString_Delete(str);
		return buf2;
	}
}

static TURLString
FlashLite_MakeURLWithoutQuery(NPP instance, slim_char *in_url, slim_int in_urllen, slim_char **inout_query)
{
	TFlashLitePData	*pdata;
	TBrowser		*browser;
	TURLString		baseurl_s, url_s;
	slim_split_ss	ss;
	slim_char		*buf;
	slim_int		dst_len;
	slim_int		ver;
	slim_int		from_charset, to_charset;
	slim_int		err;
	slim_int		len;
	slim_char		*c;

	browser = APA_Browser(instance);
	baseurl_s = APA_BaseURL(instance);
	pdata = NPP2PData(instance);
	url_s = slim_nil;

	if (in_urllen <= 0) {
		return slim_nil;
	}

	ver = PData_ContentVer(pdata);
	if (ver == FLASHLITE_GET_SWFINFO_NG) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
	if (ver >= FLASHLITE_UTF8_CONTENTS_VERSION) {
		from_charset = SLIM_CHARSET_UTF_8;
	} else {
		from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
	}
	if (APA_BrowserPref(instance)->fUTF8EncodedURL) {
		to_charset = SLIM_CHARSET_UTF_8;
	}else{
		to_charset = SLIM_FLASHLITE_DEFAULT_URLENCODE;
	}

	len = 0;
	c = in_url;
	while (*c) {
		len++;
		if (*c == SLIM_C('?')) {
			*inout_query = c + 1;
			break;
		}
		c++;
	}

	SLIM_SPLIT_SS_SET(ss, in_url, len);
	dst_len = CharSet_Convert(slim_nil, &ss, to_charset, from_charset);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, to_charset, from_charset);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}
	err = slim_www_make_html_url_nocdata(baseurl_s, buf, dst_len, 
										to_charset, to_charset,
										&browser->fURLSchemeInfoClass, &url_s, slim_nil);
	NPN_MemFree(buf);
	if (err != SLIM_E_OK) {
		return slim_nil;
	}

	return url_s;
}

static unsigned short
TFlashLitePlugin_GetPost(NPP instance, struct FI_GetURLCallInfo* pGetURLInfo)
{
	TURLString			url_s;
	slim_char			*url;
	NPError				npp_status;
	slim_int			from_charset,to_charset;
	slim_char			*post_data = slim_nil;
	slim_int			post_len = 0;
	TFlashLitePData		*pdata;
	slim_char			*target;
	slim_int			ver;

	if (!pGetURLInfo || slim_strlen((slim_char *)pGetURLInfo->url) == 0) {
		return 0;
	}

	if (slim_strncmp_nocase((slim_char *)pGetURLInfo->url, SLIM_T("mailto:"), 7) == 0) {
		url_s = TFlashLitePlugin_MakeMailString(instance, pGetURLInfo);
		if (!url_s) {
			return 0;
		}
	} else if (slim_strncmp_nocase((slim_char *)pGetURLInfo->url, SLIM_T("javascript:"), 11) == 0) {
		url_s = FlashLite_MakeJSString((slim_char *)pGetURLInfo->url, pGetURLInfo->isUTF8 != 0);
		if (!url_s) {
			return 0;
		}
	} else {
		TFlashLiteClass	*flclass;
		TURLString		baseurl_s;
		TURLString		url_s_without_query;
		TString			str;

		slim_char *query = slim_nil;
		slim_char *new_query;

		url_s_without_query = FlashLite_MakeURLWithoutQuery(instance, (slim_char *)pGetURLInfo->url, pGetURLInfo->urlLength, &query);
		if (!url_s_without_query) {
			return 0;
		}

		if (pGetURLInfo->isUTF8) {
			from_charset = SLIM_CHARSET_UTF_8;
		} else {
			from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
		}
		to_charset = SLIM_FLASHLITE_GETURL_ENCODE;

		if (query) {
			new_query = FlashLite_ConvertEncoding(query, pGetURLInfo->isURLEncoded, to_charset, from_charset);
			if (!new_query) {
				TURLString_Delete(url_s_without_query);
				return 0;
			}
			str = String_NewSS(TURLString_Lock(url_s_without_query), TURLString_Length(url_s_without_query));
			TURLString_Unlock(url_s_without_query);
			if (!str) {
				NPN_MemFree(new_query);
				TURLString_Delete(url_s_without_query);
				return 0;
			}
			if (!TString_AppendCS(str, new_query)) {
				TString_Delete(str);
				NPN_MemFree(new_query);
				TURLString_Delete(url_s_without_query);
				return 0;
			}
			NPN_MemFree(new_query);
			TURLString_Delete(url_s_without_query);
			url_s = URLString_NewTS(str);
			TString_Delete(str);
			if (!url_s) {
				return 0;
			}
		} else {
			url_s = url_s_without_query;
		}

		flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
		baseurl_s = APA_BaseURL(instance);
		if (flclass->fPref.fGetUrlControl & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_CHECK_SCHEME) {
			if (TURLString_IsHTTPS(baseurl_s) == TURLString_IsHTTPS(url_s)) {
				if (TURLString_IsHTTPS(url_s) && !TURLString_EqualHost(baseurl_s, url_s)) {
					FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_GETURL_INVALID_SCHEME);
					TURLString_Delete(url_s);
					return 0;
				}
			}
			else {
				FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_GETURL_INVALID_SCHEME);
				TURLString_Delete(url_s);
				return 0;
			}
		}

		if (pGetURLInfo->postData && pGetURLInfo->postDataLength > 0) {
			post_data = FlashLite_ConvertEncoding((slim_char *)pGetURLInfo->postData, 
												pGetURLInfo->isURLEncoded, to_charset, from_charset);
			if (!post_data) {
				TURLString_Delete(url_s);
				return 0;
			}
			post_len = slim_strlen(post_data);
		}
	}

	pdata = NPP2PData(instance);
	ver = PData_ContentVer(pdata);
	if (ver == FLASHLITE_GET_SWFINFO_NG) {
		goto error_exit;
	} else if (ver >=FLASHLITE_UTF8_CONTENTS_VERSION) {
		from_charset = SLIM_CHARSET_UTF_8;
	} else {
		from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
	}
	target = FlashLite_ConvertEncoding((slim_char *)pGetURLInfo->target, slim_false, SLIM_FLASHLITE_ARCH_CHARSET, from_charset);
	if (!target) {
		goto error_exit;
	}

	url = TURLString_Lock(url_s);
	if (post_data && post_len > 0) {
		if (post_len > SLIM_FLASHLITE_MAX_POST_LENGTH){
			npp_status = NPERR_GENERIC_ERROR;
		} else {
			npp_status = NPN_PostURLNotifyEx(instance, (const char*)url, (const char*)target,
				post_len, (const char *)post_data, slim_false,
				slim_nil, slim_nil, slim_false, slim_nil, (pGetURLInfo->pEventInfo->eventCode != FI_EventNoEvent));
		}
		NPN_MemFree(post_data);
	} else {
		npp_status = NPN_GetURLNotifyEx(instance, (const char*)url, (const char*)target,
						slim_nil, slim_nil, slim_false, (pGetURLInfo->pEventInfo->eventCode != FI_EventNoEvent), slim_false);
	}
	TURLString_Unlock(url_s);
	TURLString_Delete(url_s);
	NPN_MemFree(target);

	if (npp_status == NPERR_NO_ERROR){
		return !0;
	} else {
		return 0;
	}

error_exit:
	if (post_data) {
		NPN_MemFree(post_data);
	}
	TURLString_Delete(url_s);
	return 0;
}

SLIM_API unsigned short
TFlashLitePlugin_SIGetURL(struct MM_Object* pMMObj, struct FI_GetURLCallInfo* pGetURLInfo)
{
	TFlashLitePData	*pdata;
	TPageEditor		*editor;
	NPP				instance;
	TFlashLiteClass	*flclass;
	TFlashLiteURLInfo	url_info;
	slim_pix		pix;
	slim_split_ss	url_ss[SLIM_SPLITURL_SPLITS];
	slim_int		ret;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	editor = TBrowserPane_PageEditor(APA_BrowserPane(instance));
	if (TPageEditor_IsSelectImageMode(editor)) {
		return 0;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	pdata = NPP2PData(instance);

	ret = TFlashLitePlugin_CheckRequest(instance, flclass->fPref.fGetUrlControl, pGetURLInfo->pEventInfo->eventCode);
	switch (ret) {
	case FLASHLITE_CHECK_REQUEST_OK:
		break;
	case FLASHLITE_CHECK_REQUEST_FAIL_INLINE:
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_GETURL_INLINE);
		return 0;
	case FLASHLITE_CHECK_REQUEST_FAIL_PAGESAVE:
		/* through */
	case FLASHLITE_CHECK_REQUEST_FAIL_FORBIDDEN:
		return 0;
	default:
		break;
	}

	slim_split_url_ss((slim_char *)pGetURLInfo->url, (slim_int)pGetURLInfo->urlLength, url_ss);
	if ((slim_ss_istreq_cs(url_ss[SLIM_SPLITURL_SCHEME].s, url_ss[SLIM_SPLITURL_SCHEME].len, SLIM_T("http:"))) ||
		(slim_ss_istreq_cs(url_ss[SLIM_SPLITURL_SCHEME].s, url_ss[SLIM_SPLITURL_SCHEME].len, SLIM_T("https:"))) ||
		(url_ss[SLIM_SPLITURL_SCHEME].len == 0))	/* relative path */
	{
		switch (PData_NetworkMode(pdata)) {
		case SLIM_FLASHLITE_NETWORKMODE_ENABLE:
			break;
		case SLIM_FLASHLITE_NETWORKMODE_DISABLE:
		case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED_GETURL:
			return 0;
		case SLIM_FLASHLITE_NETWORKMODE_CONFIRM:
		case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED:
			url_info.fStreamID = 0;
			url_info.fURLItem.uGetURLCallInfo = *pGetURLInfo;
			if (pGetURLInfo->urlLength) {
				url_info.fURLItem.uGetURLCallInfo.url = NPN_MemAlloc(pGetURLInfo->urlLength + 1);
				if (!url_info.fURLItem.uGetURLCallInfo.url) {
					goto alloc_error_url;
				}
				slim_strcpy((slim_char *)url_info.fURLItem.uGetURLCallInfo.url, (slim_char *)pGetURLInfo->url);
			} else {
				url_info.fURLItem.uGetURLCallInfo.url = slim_nil;
			}
			if (pGetURLInfo->postDataLength) {
				url_info.fURLItem.uGetURLCallInfo.postData = NPN_MemAlloc(pGetURLInfo->postDataLength + 1);
				if(!url_info.fURLItem.uGetURLCallInfo.postData) {
					goto alloc_error_postData;
				}
				slim_strcpy((slim_char *)url_info.fURLItem.uGetURLCallInfo.postData, (slim_char *)pGetURLInfo->postData);
			} else {
				url_info.fURLItem.uGetURLCallInfo.postData = slim_nil;
			}
			
			pix = TSpecList_Append(PData_URLInfoList(pdata), &url_info);
			if (pix == slim_pix_nil) {
				goto list_append_error;
			}
			
			if (flclass->fConfirmNetworkProc) {
				(*flclass->fConfirmNetworkProc)(flclass->fUserData, instance);
			}
			PData_SetNetworkMode(pdata, SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED_GETURL);
			return 1;
		default:
			SLIM_ASSERT(slim_false);
			return 0;
		}
	}
	
	return TFlashLitePlugin_GetPost(instance, pGetURLInfo);

list_append_error:
	if (pGetURLInfo->postDataLength) {
		NPN_MemFree((void *)url_info.fURLItem.uGetURLCallInfo.postData);
	}
alloc_error_postData:
	if (pGetURLInfo->urlLength) {
		NPN_MemFree((void *)url_info.fURLItem.uGetURLCallInfo.url);
	}
alloc_error_url:
	return 0;


}

static void
FlashLite_UnescapeString(slim_char *dest, slim_char *source)
{
	slim_int hex = 0;

	while(*source) {
		if (*source == '%') {
			source++;
			if ((*source >= '0') && (*source <= '9')) {
				hex = (*source - '0') * 16;
			} else if ((*source >= 'A') && (*source <= 'F')) {
				hex = ((*source - 'A') + 10) * 16;
			} else if ((*source >= 'a') && (*source <= 'f')) {
				hex = ((*source - 'a') + 10) * 16;
			}
			source++;
			if ((*source >= '0') && (*source <= '9')) {
				hex += (*source - '0');
			} else if ((*source >= 'A') && (*source <= 'F')) {
				hex += ((*source - 'A') + 10);
			} else if ((*source >= 'a') && (*source <= 'f')) {
				hex += ((*source - 'a') + 10);
			}
			source++;
			*dest++ = (slim_char)hex;
		} else {
			*dest++ = *source++;
		}
	}
	*dest = '\0';
}

TString
FlashLitePlugin_MakeURL(struct FI_URLStreamInfo *pStreamInfo)
{
	TStringFormatCookie format;
	TString				url;
	slim_char			*buf;

	url = String_NewSS(slim_nil, 0);
	TString_StartFormat(url, &format);

	if (pStreamInfo->protocolSchema) {
		if (!TString_FormatCS(url, &format, (slim_char *)pStreamInfo->protocolSchema)) {
			goto error_exit;
		}
		if (slim_strncmp_nocase((slim_char *)pStreamInfo->protocolSchema, SLIM_T("file:") , 5) == 0) {
			if (!TString_FormatChar(url, &format, '/')) {
				goto error_exit;
			}		
		}
	} else {
		goto error_exit;
	}
	if (pStreamInfo->hostName) {
		buf = NPN_MemAlloc(slim_strlen((slim_char *)pStreamInfo->hostName) + 1);
		if (!buf) {
			goto error_exit;
		}
		FlashLite_UnescapeString(buf, (slim_char *)pStreamInfo->hostName);
		if (!TString_FormatCS(url, &format, buf)) {
			NPN_MemFree(buf);
			goto error_exit;
		}
		NPN_MemFree(buf);
	}
	if (pStreamInfo->port != kDEFAULT_PORT_NONE &&
		pStreamInfo->port != kDEFAULT_PORT_HTTP) { /* Work around for Adobe's implementation */
		if (!TString_FormatChar(url, &format, SLIM_C(':'))) {
			goto error_exit;
		}
		if (pStreamInfo->port) {
			if (!TString_FormatInt(url, &format, (slim_int)pStreamInfo->port)) {
				goto error_exit;
			}
		} else {
			goto error_exit;
		}
	}
	if (pStreamInfo->documentPath) {
		if (!TString_FormatCS(url, &format, (slim_char *)pStreamInfo->documentPath)) {
			goto error_exit;
		}
	} else {
		goto error_exit;
	}

	TString_EndFormat(url, &format);
	return url;	

error_exit:
	TString_EndFormat(url, &format);
	TString_Delete(url);
	return slim_nil;
}

static TString
TFlashLitePlugin_MakeAdditionalHeaders(slim_char *in_header, slim_int in_length)
{
	TStringFormatCookie format;
	TString				header;

	header = String_NewSS(slim_nil, 0);
	TString_StartFormat(header, &format);

	if (in_header) {
		if (!TString_FormatCS(header, &format, SLIM_T("Content-Type: "))) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, in_header)) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_HTTP_STREAM_TEXT_CRLF)) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_T("Content-Length: "))) {
			goto error_exit;
		}
		if (!TString_FormatInt(header, &format, in_length)) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_HTTP_STREAM_TEXT_CRLF)) {
			goto error_exit;
		}
	} else {
		if (!TString_FormatCS(header, &format, SLIM_T("Content-Type: application/x-www-form-urlencoded"))) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_HTTP_STREAM_TEXT_CRLF)) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_T("Content-Length: "))) {
			goto error_exit;
		}
		if (!TString_FormatInt(header, &format, in_length)) {
			goto error_exit;
		}
		if (!TString_FormatCS(header, &format, SLIM_HTTP_STREAM_TEXT_CRLF)) {
			goto error_exit;
		}
	}
	
	TString_EndFormat(header, &format);
	return header;

error_exit:
	TString_EndFormat(header, &format);
	TString_Delete(header);
	return slim_nil;
}

static short
TFlashLitePlugin_RequestURLStream(NPP instance, unsigned short streamId, struct FI_URLStreamInfo *pStreamInfo)
{
	TBrowser			*browser;
	TFlashLiteClass		*flclass;
	TFlashLitePData		*pdata;
	TFlashLiteStream	stream;	
	slim_pix			pix;
	TPageDepot			*depot;
	TNSPlugin_Instance	*ndata;
	NPError				npp_status;
	slim_int			err;
	TURLString			url_s;
	TURLString			baseurl_s;
	slim_char			*url;
	TString				str;
	slim_int			ver;

	slim_int			from_charset,to_charset;

	slim_split_ss		ss;
	slim_int			dst_len;
	slim_char			*buf_native;

	str = FlashLitePlugin_MakeURL(pStreamInfo);
	if (!str) {
		return 0;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	browser = APA_Browser(instance);
	pdata = NPP2PData(instance);
	baseurl_s = APA_BaseURL(instance);
	ver = PData_ContentVer(pdata);

	if (ver == FLASHLITE_GET_SWFINFO_NG) {
		SLIM_ASSERT(slim_false);
		return 0;
	}

	if (ver >= FLASHLITE_UTF8_CONTENTS_VERSION) {
		from_charset = SLIM_CHARSET_UTF_8;
	} else {
		from_charset = SLIM_FLASHLITE_NATIVE_CHARSET;
	}
	if (APA_BrowserPref(instance)->fUTF8EncodedURL) {
		to_charset = SLIM_CHARSET_UTF_8;
	}else{
		to_charset = SLIM_FLASHLITE_DEFAULT_URLENCODE;
	}

	SLIM_SPLIT_SS_SET(ss, SLIM_T((unsigned char *)TString_Lock(str)), TString_Length(str));
	dst_len = CharSet_Convert(slim_nil, &ss, to_charset, from_charset);
	buf_native = (slim_char *)NPN_MemAlloc(dst_len + 1);
	if (!buf_native) {
		TString_Unlock(str);
		TString_Delete(str);
		return 0;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf_native, &ss, to_charset, from_charset);
		buf_native[dst_len] = 0;
	} else {
		buf_native[0] = 0;
	}

	err = slim_www_make_html_url_nocdata(baseurl_s, buf_native, dst_len, 
											to_charset, to_charset,
											&browser->fURLSchemeInfoClass, &url_s, slim_nil);

	NPN_MemFree(buf_native);
	TString_Unlock(str);
	TString_Delete(str);
	if (err != SLIM_E_OK){
		return 0;
	}
	
	if (flclass->fPref.fUrlStreamControl & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_CHECK_SCHEME) {
		if (TURLString_IsHTTPS(baseurl_s) == TURLString_IsHTTPS(url_s)) {
			if (TURLString_IsHTTPS(url_s) && !TURLString_EqualHost(baseurl_s, url_s)) {
				FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_STREAM_INVALID_SCHEME);
				TURLString_Delete(url_s);
				return 0;
			}
		}
		else {
			FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_STREAM_INVALID_SCHEME);
			TURLString_Delete(url_s);
			return 0;
		}
	}
	
	slim_memset(&stream, 0, sizeof(TFlashLiteStream));
	stream.fStreamID = streamId;
	stream.fStreamStatus = FLASHLITE_STREAM_STATUS_REQUEST;
	stream.fOffset = 0;
	stream.fPlayerID = PData_PlayerID(pdata);
	stream.fEventID = pStreamInfo->pEventInfo->eventId;
	stream.fEventCode = pStreamInfo->pEventInfo->eventCode;
	
	pix = TSpecList_Append(PData_StreamList(pdata), &stream);
	if (pix == slim_pix_nil) {
		TURLString_Delete(url_s);
		return 0;
	}

	ndata = (TNSPlugin_Instance *)instance->ndata;
	depot = TBrowserPane_PageDepot(ndata->fBrowserPane);

	url = TURLString_Lock(url_s);
	if (pStreamInfo->postData && pStreamInfo->contentLength > 0) {
		if (pStreamInfo->contentLength > SLIM_FLASHLITE_MAX_POST_LENGTH){
			npp_status = NPERR_GENERIC_ERROR;
		} else {
			depot->fPane->fPaneFlag &= ~SLIM_PANE_ABORT_CONTENT;
			if (flclass->fCustomAdditionalHeaders) {
				str = (*flclass->fCustomAdditionalHeaders)((slim_char *)pStreamInfo->additionalHeaders, pStreamInfo->contentLength);
			} else {
				str = TFlashLitePlugin_MakeAdditionalHeaders((slim_char *)pStreamInfo->additionalHeaders, pStreamInfo->contentLength);
			}
			if (str) {
				npp_status = NPN_PostURLNotifyEx(instance, (const char*)url, slim_nil,
							pStreamInfo->contentLength, (const char *)pStreamInfo->postData, slim_false, pix, 
							flclass->fUserAgentInfo, pStreamInfo->mustReload, TString_Lock(str),
							(pStreamInfo->pEventInfo->eventCode != FI_EventNoEvent));
				TString_Unlock(str);
				TString_Delete(str);
			} else {
				npp_status = NPN_PostURLNotifyEx(instance, (const char*)url, slim_nil,
							pStreamInfo->contentLength, (const char *)pStreamInfo->postData, slim_false, pix, 
							flclass->fUserAgentInfo, pStreamInfo->mustReload, slim_nil,
							(pStreamInfo->pEventInfo->eventCode != FI_EventNoEvent));
			}	
		}
	} else {
		depot->fPane->fPaneFlag &= ~SLIM_PANE_ABORT_CONTENT;
		npp_status = NPN_GetURLNotifyEx(instance, (const char*)url, slim_nil, pix, flclass->fUserAgentInfo,
						pStreamInfo->mustReload, (pStreamInfo->pEventInfo->eventCode != FI_EventNoEvent), slim_false);
	}

	TURLString_Unlock(url_s);
	TURLString_Delete(url_s);

	if( npp_status == NPERR_NO_ERROR ){
		return 1;
	}
	else{
		TSpecList_Remove(PData_StreamList(pdata), pix);
		return 0;
	}
}

SLIM_API short
TFlashLitePlugin_SIOpenURLStream(struct MM_Object* pMMObj, struct FI_URLStreamInfo* pStreamInfo, unsigned short streamId)
{
	NPP					instance;
	TPageEditor			*editor;
	TFlashLiteClass		*flclass;
	TFlashLiteURLInfo	url_info;
	slim_pix			pix;
	TFlashLitePData		*pdata;
	slim_int			ret;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	editor = TBrowserPane_PageEditor(APA_BrowserPane(instance));
	if (TPageEditor_IsSelectImageMode(editor)) {
		return 0;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	pdata = NPP2PData(instance);

	ret = TFlashLitePlugin_CheckRequest(instance, flclass->fPref.fUrlStreamControl, pStreamInfo->pEventInfo->eventCode);
	switch (ret) {
	case FLASHLITE_CHECK_REQUEST_OK:
		break;
	case FLASHLITE_CHECK_REQUEST_FAIL_INLINE:
		FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_STREAM_INLINE);
		return 0;
	case FLASHLITE_CHECK_REQUEST_FAIL_PAGESAVE:
		/* through */
	case FLASHLITE_CHECK_REQUEST_FAIL_FORBIDDEN:
		return 0;
	default:
		break;
	}

	switch(PData_NetworkMode(pdata)) {
	case SLIM_FLASHLITE_NETWORKMODE_DISABLE:
		return 0;
	case SLIM_FLASHLITE_NETWORKMODE_ENABLE:
		return TFlashLitePlugin_RequestURLStream(instance, streamId, pStreamInfo);
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM:
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED:
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED_GETURL:
		break;
	default:
		return 0;
	}

	/* File scheme is always acceptable */
	if (slim_strncmp_nocase((slim_char *)pStreamInfo->protocolSchema, SLIM_T("file:") , 5) == 0) {
		return TFlashLitePlugin_RequestURLStream(instance, streamId, pStreamInfo);
	}

	/* Add to the pending queue */
	url_info.fStreamID = streamId;
	url_info.fURLItem.uURLStreamInfo = *pStreamInfo;
	pix = TSpecList_Append(PData_URLInfoList(pdata), &url_info);
	if (pix == slim_pix_nil) {
		return 0;
	}

	if (PData_NetworkMode(pdata) == SLIM_FLASHLITE_NETWORKMODE_CONFIRM) {
		if (flclass->fConfirmNetworkProc) {
			(*flclass->fConfirmNetworkProc)(flclass->fUserData, instance);
		}
		PData_SetNetworkMode(pdata, SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED);
	}
	return 1;
}

SLIM_API void
TFlashLitePlugin_SILoadURLStreamBuffer(struct MM_Object* pMMObj, unsigned short streamId, struct FI_NetworkBufferInfo* pNetBuf)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}
	pdata = NPP2PData(instance);
	
	list = PData_StreamList(pdata);
	pix = TSpecList_First(list);
	while (pix) {
		flstream = TSpecList_LocateItem(list, pix);
		if (flstream->fStreamID == streamId && flstream->fPlayerID == PData_PlayerID(pdata)) {
			flstream->fBufferInfo = *pNetBuf;
		}
		TSpecList_UnlocateItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
}

SLIM_API void
TFlashLitePlugin_SICancelURLStream(struct MM_Object* pMMObj, unsigned short streamId)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TFlashLiteURLInfo	*url_info;
	TSpecList			*list;
	slim_pix			pix;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}
	pdata = NPP2PData(instance);
	
	list = PData_URLInfoList(pdata);
	pix = TSpecList_First(list);
	while (pix) {
		url_info = (TFlashLiteURLInfo *)TSpecList_LocateItem(list, pix);
		if (url_info->fStreamID == streamId) {
			TSpecList_UnlocateItem(list, pix);
			TSpecList_Remove(list, pix);
			pix = slim_pix_nil;
		} else {
			TSpecList_UnlocateItem(list, pix);
			pix = TSpecList_Next(list, pix);
		}
	}

	list = PData_StreamList(pdata);
	pix = TSpecList_First(list);
	while (pix != slim_pix_nil) {
		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fStreamID == streamId && flstream->fPlayerID == PData_PlayerID(pdata)) {
			switch (flstream->fStreamStatus) {
			case FLASHLITE_STREAM_STATUS_REQUEST:
				/* URL was requested. But NPP_NewStream is not called yet.
				   The list item is removed in NPP_NewStream. */
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE;
				TSpecList_UnlockItem(list, pix);
				break;
			case FLASHLITE_STREAM_STATUS_CREATE:
			case FLASHLITE_STREAM_STATUS_COMPLETE:
				/* Stream is created, loading stream */
				NPN_DestroyStream(instance, flstream->fNPStream, NPRES_USER_BREAK);
				TSpecList_UnlockItem(list, pix);
				TSpecList_Remove(list, pix);
				break;
			case FLASHLITE_STREAM_STATUS_DATALOADING:
				/* Called from FI_URLStreamDataLoaded.
				   The list item will be removed in the caller of FI_URLStreamDataLoaded. */
				flstream->fStreamStatus = FLASHLITE_STREAM_STATUS_REQUEST_TERMINATE;
				TSpecList_UnlockItem(list, pix);
				break;
			case FLASHLITE_STREAM_STATUS_SEEK_READY:
				TSpecList_UnlockItem(list, pix);
				TSpecList_Remove(list, pix);
				break;
			default:
				SLIM_ASSERT(0);
			}
			pix = slim_pix_nil;
		} else {
			TSpecList_UnlockItem(list, pix);
			pix = TSpecList_Next(list, pix);
		}
	}
}

SLIM_API int
TFlashLitePlugin_SISeekURLStreamFLV(struct MM_Object* pMMObj,
									unsigned short streamId,
									unsigned int offset,
									struct FI_NetworkBufferInfo* pNetBuf)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;
	slim_bool			found = slim_false;
	
	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	pdata = NPP2PData(instance);

	list = PData_StreamList(pdata);
	pix = TSpecList_First(list);
	while (pix != slim_pix_nil) {
		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fStreamID == streamId && flstream->fPlayerID == PData_PlayerID(pdata)) {
			flstream->fBufferInfo = *pNetBuf;
			flstream->fOffset = offset;
			found = slim_true;
		}
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}

	if (found) {
		return !0;
	}
	return 0;
}

SLIM_API unsigned int
TFlashLitePlugin_SIFLVGetBytesLoaded(struct MM_Object* pMMObj, unsigned short streamId)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	TFlashLiteStream	*flstream;
	TSpecList			*list;
	slim_pix			pix;
	unsigned int		loaded = 0;
	
	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	pdata = NPP2PData(instance);

	list = PData_StreamList(pdata);
	pix = TSpecList_First(list);
	while (pix != slim_pix_nil) {
		flstream = TSpecList_LockItem(list, pix);
		if (flstream->fStreamID == streamId && flstream->fPlayerID == PData_PlayerID(pdata)) {
			loaded = TContent_CurrentLength(flstream->fContent);
			TSpecList_UnlockItem(list, pix);
			break;
		}
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
	return loaded;
}

SLIM_API void
TFlashLitePlugin_SIUpdateFrameInterval(struct MM_Object *pMMObj, unsigned long newFrameInterval)
{
	NPP				instance;
	unsigned long	interval;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}

	if (newFrameInterval < FL_FRAME_INTERVAL_MIN) {
		interval = FL_FRAME_INTERVAL_MIN;
	} else {
		interval = newFrameInterval/((newFrameInterval/FL_FRAME_INTERVAL_MAX)+1);
	}

	NPP_SetFrameInterval(instance, interval);
	NPP_SetOriginalFrameInterval(instance, newFrameInterval);
	FlashLite_NotifyProc(instance, SLIM_FLASHLITE_NOTIFYEX_UPDATE_FRAME_INTERVAL);
}

SLIM_API slim_int
TFlashLitePlugin_GetNetworkMode(NPP instance)
{
	SLIM_ASSERT(instance);
	
	return NPP_NetworkMode(instance);
}

SLIM_API void
TFlashLitePlugin_SetNetworkMode(NPP instance, slim_int in_mode)
{
	TFlashLiteURLInfo			*url_info;
	TSpecList					*list;
	slim_pix					pix, next_pix;
	
	SLIM_ASSERT(instance);

	list = PData_URLInfoList(NPP2PData(instance));
	switch (in_mode) {
	case SLIM_FLASHLITE_NETWORKMODE_DISABLE:
		pix = TSpecList_First(list);
		while (pix) {
			url_info = (TFlashLiteURLInfo *)TSpecList_LockItem(list, pix);
			if (url_info->fStreamID != 0) {
				TFlashLitePlugin_FIURLStreamClosed(instance, url_info->fStreamID, FLASHLITE_STREAM_STATUS_CODE_USER_BREAK, FLASHLITE_HTTP_STATUSCODE_NG);
			} else {
				if (url_info->fURLItem.uGetURLCallInfo.url) {
					NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.url);	/*Allocated in TFlashLitePlugin_SIGetURL()*/
				}
				if (url_info->fURLItem.uGetURLCallInfo.postData) {
					NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.postData);
				}
			}
			TSpecList_UnlockItem(list, pix);
			next_pix = TSpecList_Next(list, pix);
			TSpecList_Remove(list, pix);
			pix = next_pix;
		}
		break;
	case SLIM_FLASHLITE_NETWORKMODE_ENABLE:
		pix = TSpecList_First(list);
		while (pix) {
			url_info = (TFlashLiteURLInfo *)TSpecList_LockItem(list, pix);
			if (url_info->fStreamID != 0) {
				if(!TFlashLitePlugin_RequestURLStream(instance, url_info->fStreamID, &url_info->fURLItem.uURLStreamInfo)) {
					TFlashLitePlugin_FIURLStreamClosed(instance, url_info->fStreamID, FLASHLITE_STREAM_STATUS_CODE_NETWORK_ERROR, FLASHLITE_HTTP_STATUSCODE_NG);
				}
			} else {
				TFlashLitePlugin_GetPost(instance, &url_info->fURLItem.uGetURLCallInfo);
				if (url_info->fURLItem.uGetURLCallInfo.url) {
					NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.url);	/*Allocated in TFlashLitePlugin_SIGetURL()*/
				}
				if (url_info->fURLItem.uGetURLCallInfo.postData) {
					NPN_MemFree((void *)url_info->fURLItem.uGetURLCallInfo.postData);
				}
			}
			TSpecList_UnlockItem(list, pix);
			next_pix = TSpecList_Next(list, pix);
			TSpecList_Remove(list, pix);
			pix = next_pix;
		}
		break;
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM:
		break;
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED:
	case SLIM_FLASHLITE_NETWORKMODE_CONFIRM_NOTIFIED_GETURL:
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	NPP_SetNetworkMode(instance, in_mode);
}

SLIM_API slim_short
TFlashLitePlugin_GetQuality(NPP instance)
{
	SLIM_ASSERT(instance);

	return (slim_short)TFlashLitePlugin_FIGetQuality(instance);
}

SLIM_API void
TFlashLitePlugin_SIGetInputText(struct MM_Object* pMMObj, const struct FI_Text* initialText,
								const struct FI_Text* dialogTitleText, unsigned short maxNumChars, unsigned short textFlags)
{
	NPP				instance;
	TFlashLiteClass	*flclass;
	
	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}

	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (!flclass->fGetInputTextProc) {
		return;
	}

	if (initialText->textEncoding == FI_UTF16EncodingForm) {
		if (dialogTitleText) {
			(*flclass->fGetInputTextProc)(flclass->fUserData, instance, 
				(const slim_char *)initialText->text.utf16String, initialText->textLen,
				(const slim_char *)dialogTitleText->text.utf16String, dialogTitleText->textLen,
				maxNumChars, (slim_half)textFlags);
		} else {
			(*flclass->fGetInputTextProc)(flclass->fUserData, instance, 
				(const slim_char *)initialText->text.utf16String, initialText->textLen,
				(const slim_char *)"", 0,
				maxNumChars, (slim_half)textFlags);
		}
	} else {
		if (dialogTitleText) {
			(*flclass->fGetInputTextProc)(flclass->fUserData, instance, 
				(const slim_char *)initialText->text.cString, initialText->textLen,
				(const slim_char *)dialogTitleText->text.cString, dialogTitleText->textLen,
				maxNumChars, (slim_half)textFlags);
		} else {
			(*flclass->fGetInputTextProc)(flclass->fUserData, instance, 
				(const slim_char *)initialText->text.cString, initialText->textLen,
				(const slim_char *)"", 0,
				maxNumChars, (slim_half)textFlags);
		}
	}
}

SLIM_API void
TFlashLitePlugin_SINotifyError(struct MM_Object* pMMObj, short errorCode )
{
	NPP				instance;
	TFlashLiteClass	*flclass;
	slim_int		state;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}

	switch(errorCode){
		/* High severity */
		case FI_OutOfMemoryError:
		case FI_StackLimitReachedError:
		case FI_CorruptSWFDataError:
		case FI_RootMovieUnloadedError:
		case FI_CorruptSVGDataError:
		/* Medium severity */
		case FI_ActionScriptStuckError:
			TFlashLitePlugin_Interrupt(instance, &state);
			break;
		/* Low severity */
		case FI_InvalidKeyError:
		case FI_BadImageDataError:
		case FI_BadSoundDataError:
		case FI_ImageDecodeMemoryError:
		case FI_NetworkMemoryError:
		case FI_StreamURLLimitReachedError:
		case FI_AS3Error:
			break;
		default:
			TFlashLitePlugin_Interrupt(instance, &state);
	}
	
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
	if (flclass->fFlashNotifyErrorProc) {
		(*flclass->fFlashNotifyErrorProc)(flclass->fUserData, instance, errorCode);
	}
}

SLIM_API unsigned short
TFlashLitePlugin_SIGetDeviceCapabilities(struct MM_Object* pMMObj)
{
	NPP	instance;
	TFlashLiteClass	*flclass;
	unsigned short cap = 0;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return cap;
	}
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_EMAIL
	cap |= FI_DeviceCap_Email;	/* 0x0001: Sending of Email messages is supported. */
#endif
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_SMS
	cap |= FI_DeviceCap_SMS;	/* 0x0002: Sending of SMS messages is supported. */
#endif
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_MMS
	cap |= FI_DeviceCap_MMS;	/* 0x0004: Sending of MMS messages is supported. */
#endif
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_INLINE_LOADMOVIE
	cap |= FI_DeviceCap_LoadData;	/* 0x0008: Loading of additional data using loadMovie or loadVariables is supported. */
#else
	if (flclass->fPref.fUrlStreamControl & SLIM_FLASHLITE_REQUEST_PREF_ENABLE_INLINE) {
		cap |= FI_DeviceCap_LoadData;	/* 0x0008: Loading of additional data using loadMovie or loadVariables is supported. */
	} else if (!TFlashLitePlugin_IsInline(instance)) {
		cap |= FI_DeviceCap_LoadData;	/* 0x0008: Loading of additional data using loadMovie or loadVariables is supported. */
	}
#endif
#ifdef SLIM_FLASHLITE_CONFIG_CAPABILITIES_MOUSE
	cap |= FI_DeviceCap_Mouse; 	/* 0x0010: Mouse input is supported. */
#endif
	/* cap |= FI_DeviceCap_Stylus; */	/* 0x0020: Stylus input is supported. */
	/* cap |= FI_DeviceCap_MappableSoftKeys; */	/* 0x0040 Soft keys mapping is supported. */
	return cap;
}

SLIM_API short
TFlashLitePlugin_SIGetScreenInfo(struct MM_Object* pMMObj, unsigned short* x, unsigned short* y, unsigned short* rotation)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	NPWindow			*window;
	
	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	pdata = NPP2PData(instance);
	SLIM_ASSERT(pdata);
	window = PData_NPWindow(pdata);
	SLIM_ASSERT(window);

	*x = (unsigned short)window->width;
	*y = (unsigned short)window->height;
	*rotation = 0;
	return 1;
}

static TString
FlashLite_MakeJSString2(const struct FI_Text *text)
{
	TString			jsstring;
	slim_split_ss	ss;
	slim_char		*buf;
	slim_int		len;
	
	if (!text) {
		return slim_nil;
	}

	if (text->textEncoding == FI_UTF16EncodingForm) {
		len = text->textLen * 2;
		buf = NPN_MemAlloc(len + 2);
		if (!buf) {
			return slim_nil;
		}
		slim_memcpy(buf,(slim_char *)text->text.utf16String, len);
		buf[len] = 0;
		buf[len + 1] = 0;

	} else {
		SLIM_SPLIT_SS_SET(ss, (slim_char *)text->text.cString, text->textLen);
		len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_FLASHLITE_NATIVE_CHARSET);
		buf = NPN_MemAlloc(len + 2);
		if (!buf) {
			return slim_nil;
		}
		if (len > 0) {
			len = CharSet_Convert(buf, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_FLASHLITE_NATIVE_CHARSET);
			buf[len] = 0;
			buf[len + 1] = 0;
		} else {
			buf[0] = 0;
			buf[1] = 0;
		}
	}
	
	jsstring = FlashLite_EscapeUTF16StringForJS(buf, slim_true);
	NPN_MemFree(buf);
	return jsstring;
}

SLIM_API unsigned short
TFlashLitePlugin_SIDoFsCommand(struct MM_Object* pMMObj, const struct FI_Text* cmd, const struct FI_Text* args, struct FI_PlayerEventInfo* pEventInfo)
{
	NPP					instance;
	TFlashLitePData		*pdata;
	TString				command;
	TString				js_cmd, js_args;
	TStringFormatCookie format;
	slim_int			err;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	pdata = NPP2PData(instance);

	if (!PData_ObjectId(pdata)) {
		return 0;
	}

	js_cmd = FlashLite_MakeJSString2(cmd);
	if (!js_cmd) {
		return 0;
	}

	js_args = FlashLite_MakeJSString2(args);
	if (!js_args) {
		TString_Delete(js_cmd);
		return 0;
	}

	command = String_NewCS(SLIM_T("javascript:"));
	if (!command) {
		goto error_exit;
	}

	TString_StartFormat(command, &format);
	if (!TString_FormatTS(command, &format, PData_ObjectId(pdata))) {
		goto error_exit2;
	}
	if (!TString_FormatCS(command, &format, SLIM_T("_DoFSCommand('"))) {
		goto error_exit2;
	}
	if (!TString_FormatTS(command, &format, js_cmd)) {
		goto error_exit2;
	}
	if (!TString_FormatCS(command, &format, SLIM_T("','"))) {
		goto error_exit2;
	}
	if (!TString_FormatTS(command, &format, js_args)) {
		goto error_exit2;
	}
	if (!TString_FormatCS(command, &format, SLIM_T("');"))) {
		goto error_exit2;
	}
	TString_EndFormat(command, &format);
	TString_Delete(js_cmd);
	TString_Delete(js_args);

	err = NPN_GetURLNotifyEx(instance, (const char *)TString_Lock(command), (const char *)SLIM_T("_self"),
						slim_nil, slim_nil, slim_false, (pEventInfo->eventCode != FI_EventNoEvent), slim_false);
	TString_Unlock(command);
	TString_Delete(command);
	if (err != NPERR_NO_ERROR) {
		return 0;
	}
	return 1;

error_exit2:
	TString_EndFormat(command, &format);
	TString_Delete(command);
error_exit:
	TString_Delete(js_cmd);
	TString_Delete(js_args);
	return 0;
}

SLIM_API void *
TFlashLitePlugin_SICreateSharedMemory(struct MM_Object* pMMObj, unsigned long size)
{
	NPP				instance;
	TFlashLiteClass	*flclass;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return slim_nil;
	}
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (!flclass->fSharedMemory) {
		flclass->fSharedMemory = NPN_MemAlloc(size);
		if (!flclass->fSharedMemory) {
			return slim_nil;
		}
		slim_memset(flclass->fSharedMemory, 0, size);
	}
	return flclass->fSharedMemory;
}

void
TFlashLitePlugin_SIDestroySharedMemory(struct MM_Object* pMMObj, void* ptr)
{
	NPP				instance;
	TFlashLiteClass	*flclass;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return;
	}
	flclass = (TFlashLiteClass *)APA_GetClassUserData(instance);

	if (flclass->fSharedMemory) {
		NPN_MemFree(flclass->fSharedMemory);
		flclass->fSharedMemory = slim_nil;
	}
}

SLIM_API short
TFlashLitePlugin_SIUpdateBackgroundRegion(struct MM_Object* pMMObj,struct FI_Rect* rects,unsigned short numRects)
{
	return slim_true;
}

SLIM_API void
TFlashLitePlugin_SetBgAlpha(NPP instance, unsigned short bgalpha, unsigned short blendWithBg)
{
	TFlashLitePlugin_FISetBackgroundAlpha(instance, bgalpha, blendWithBg);
}

static void*
FLmd_allocproc(AMP_AllocatorContext*	pContext,unsigned int memSize)
{
	return NPN_MemAlloc(memSize);
}

static void
FLmd_freeproc(AMP_AllocatorContext* pContext, void* pMemory)
{
	NPN_MemFree(pMemory);
}

/* Metadata API */

SLIM_API slim_bool
TFLMetadataParams_Initialize(TFLMetadataParams *self, void *swfBuffer, slim_int BufLen)
{
	struct FI_MetaDataInfo fMDataInfo;
	struct FI_AllocatorWrapper famp_memManager;
	slim_int err;

	self->init_flag = slim_false;
	self->elem = slim_nil;

	famp_memManager.pMemAllocator = FLmd_allocproc;
	famp_memManager.pMemDeallocator = FLmd_freeproc;
	fMDataInfo.pAllocatorWrapper = &famp_memManager;
	fMDataInfo.metaData = slim_nil;

	err = flFI_GetMetadata((unsigned char*)swfBuffer,
		   (unsigned long)BufLen,
		   &fMDataInfo);
	if(err)
	{
		if(SLIM_E_OK == TFLMetadataParams_InitializeX(self))
		{
			if(SLIM_E_OK != TFLMetadataParams_LoadX(self, (unsigned char*)fMDataInfo.metaData, (unsigned long)fMDataInfo.metaDataLength))
			{
				TFLMetadataParams_FinalizeX(self);
			}else{
				self->init_flag = slim_true;
			}
		}
		if(fMDataInfo.metaData)
		{
			FLmd_freeproc(slim_nil, fMDataInfo.metaData);
			fMDataInfo.metaData = slim_nil;
		}
	}

	return self->init_flag;
}

SLIM_API void
TFLMetadataParams_Finalize(TFLMetadataParams *self)
{
	TFLMetalist *temp;
	if(!self->init_flag){
		return;
	}

	while(self->elem != slim_nil)
	{
		temp = self->elem;
		if(temp->elep){
			TString_Delete(temp->elep);
		}
		self->elem = temp->prev;
		if(temp){
			FLmd_freeproc(slim_nil,temp);
		}
	}
	TFLMetadataParams_FinalizeX(self);
}

SLIM_API TString*
TFLMetadataParams_GetMetaParams(TFLMetadataParams *self, slim_int in_id, slim_int in_num)
{
	TFLMetalist *newList;
	TString temp;
	TString newMetadata;

	if(!self->init_flag){
		return slim_nil;
	}

	temp = TFLMetadataParams_GetMetaParamsX(self, in_id, in_num);
	if(temp == slim_nil)
	{
		return slim_nil;
	}
	newMetadata = String_NewTS(temp);
	TString_Delete(temp);
	newList = FLmd_allocproc(slim_nil,sizeof(TFLMetalist));
	newList->elep = newMetadata;
	newList->prev = self->elem;

	self->elem = newList;

	return &(newList->elep);
}

SLIM_API slim_int
TFLMetadataParams_CountMetadataParams(TFLMetadataParams *self, slim_int in_id)
{
	if(!self->init_flag){
		return SLIM_E_GENERIC;
	}
	return TFLMetadataParams_CountMetaParamsX(self, in_id);
}

SLIM_API TString*
TFlashLitePlugin_GetMetaParams(NPP instance, slim_int in_id, slim_int in_num)
{
	TFLMetadataParams *fFLmd; 
	TFLMetalist *newList;
	TString temp;
	TString newMetadata;

	fFLmd = PData_MetaParams(NPP2PData(instance));

	if(!fFLmd->init_flag){
		return slim_nil;
	}

	temp = TFLMetadataParams_GetMetaParamsX(fFLmd, in_id, in_num);
	if(temp == slim_nil)
	{
		return slim_nil;
	}
	newMetadata = String_NewTS(temp);
	TString_Delete(temp);
	newList = FLmd_allocproc(slim_nil,sizeof(TFLMetalist));
	newList->elep = newMetadata;
	newList->prev = fFLmd->elem;

	fFLmd->elem = newList;

	return &(newList->elep);
}

SLIM_API slim_int
TFlashLitePlugin_CountMetaParams(NPP instance, slim_int in_id)
{
	TFLMetadataParams *fFLmd; 
	slim_int cnt;

	fFLmd = PData_MetaParams(NPP2PData(instance));

	if(fFLmd->init_flag == slim_false){
		return SLIM_E_GENERIC;
	}

	cnt = TFLMetadataParams_CountMetaParamsX(fFLmd, in_id);

	return cnt;
}
#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif/*SLIM_CONFIG_USE_FLASHLITE*/
