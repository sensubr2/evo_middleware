/*
	eblchannel.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <eblchannel.h>
#include "eblprivate.h"

#define EBLChannel_New0() ((TEBLChannel)slim_handle_zeroalloc(sizeof(iTEBLChannel)))
#define TEBLChannel_Delete0(self) (slim_handle_free((slim_handle)(self)))

#define TEBLChannel_Lock(self) ((iTEBLChannel *)slim_handle_lock((slim_handle)(self)))
#define TEBLChannel_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TEBLChannel_Locate(self) ((iTEBLChannel *)slim_handle_locate((slim_handle)(self)))
#define TEBLChannel_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

#define EBL_C_CHANNEL_ITEM_START_STRING ((slim_char*)"<tr><td style=\"text-align:right;\">")
#define EBL_C_CHANNEL_ITEM_MIDDLE_STRING ((slim_char*)"</td><td style=\"text-align:left;\">")
#define EBL_C_CHANNEL_ITEM_END_STRING ((slim_char*)"</td></tr>")
#define EBL_C_CHANNEL_START ((slim_char*)"<html><head><title>Settings</title>"\
							"</style type=\"text/css\">"\
							"</style>"\
							"</head><h1>SETTINGS</h1>"\
							"<table border=\"1\""\
							"cellspacing=\"0\" cellpadding=\"0\">"\
							"")
#define EBL_C_CHANNEL_END ((slim_char*)"</table></html>")
#define EBL_M_GET_INT(self,attr,s,l) { \
	slim_int i;\
	slim_char bf[12];\
	slim_int len;\
	i = (self)-> attr; \
	s = (slim_char*)#attr; \
	len = slim_format_int(bf,i);\
	bf[len] = 0;\
	l += slim_strlen(EBL_C_CHANNEL_ITEM_START_STRING)\
			+ slim_strlen(s)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_MIDDLE_STRING)\
			+ len\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_END_STRING);\
	if (in_printout)\
	{\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_START_STRING);\
		slim_strcat(out_buf,s);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_MIDDLE_STRING);\
		slim_strcat(out_buf,bf);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_END_STRING);\
	}\
}

#define EBL_M_GET_BOOL(self,attr,s,l) { \
	slim_bool b;\
	b = (self)-> attr; \
	s = (slim_char*)#attr; \
	l += slim_strlen(EBL_C_CHANNEL_ITEM_START_STRING)\
			+ slim_strlen(s)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_MIDDLE_STRING)\
			+ ((b) ? 4 : 5)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_END_STRING);\
	if (in_printout)\
	{\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_START_STRING);\
		slim_strcat(out_buf,s);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_MIDDLE_STRING);\
		if (b) \
		{\
			slim_strcat(out_buf,(slim_char*)"TRUE");\
		}\
		else\
		{\
			slim_strcat(out_buf,(slim_char*)"FALSE");\
		}\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_END_STRING);\
	}\
}

#define EBL_M_GET_STRING(self,attr,s,l) { \
	slim_char* str = (slim_char*)"&nbsp;";\
	slim_int len = 0;\
	if ((self)-> attr)\
	{\
		str = TString_Lock((self)-> attr);\
	}\
	len = slim_strlen(str);\
	s = (slim_char*)#attr; \
	l += slim_strlen(EBL_C_CHANNEL_ITEM_START_STRING)\
			+ slim_strlen(s)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_MIDDLE_STRING)\
			+ len\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_END_STRING);\
	if (in_printout)\
	{\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_START_STRING);\
		slim_strcat(out_buf,s);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_MIDDLE_STRING);\
		slim_strcat(out_buf,(slim_char*)str);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_END_STRING);\
	}\
	if ((self)-> attr)\
	{\
		TString_Unlock((self)-> attr);\
	}\
}

#define EBL_M_GET_URLSTRING(self,attr,s,l) { \
	slim_char* str = (slim_char*)"&nbsp;";\
	slim_int len = 0;\
	if ((self)-> attr)\
	{\
		str = TURLString_Lock((self)-> attr);\
	}\
	len = slim_strlen(str);\
	s = (slim_char*)#attr; \
	l += slim_strlen(EBL_C_CHANNEL_ITEM_START_STRING)\
			+ slim_strlen(s)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_MIDDLE_STRING)\
			+ len\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_END_STRING);\
	if (in_printout)\
	{\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_START_STRING);\
		slim_strcat(out_buf,s);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_MIDDLE_STRING);\
		slim_strcat(out_buf,(slim_char*)str);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_END_STRING);\
	}\
	if ((self)-> attr)\
	{\
		TURLString_Unlock((self)-> attr);\
	}\
}

#define EBL_M_GET_FIXEDSTRING(self,attr,s,l) { \
	slim_char* str = (slim_char*)"&nbsp;";\
	slim_int len = 0;\
	if ((self)-> attr)\
	{\
		str = TFixedString_Lock((self)-> attr);\
	}\
	len = slim_strlen(str);\
	s = (slim_char*)#attr; \
	l += slim_strlen(EBL_C_CHANNEL_ITEM_START_STRING)\
			+ slim_strlen(s)\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_MIDDLE_STRING)\
			+ len\
			+ slim_strlen(EBL_C_CHANNEL_ITEM_END_STRING);\
	if (in_printout)\
	{\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_START_STRING);\
		slim_strcat(out_buf,s);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_MIDDLE_STRING);\
		slim_strcat(out_buf,(slim_char*)str);\
		slim_strcat(out_buf,EBL_C_CHANNEL_ITEM_END_STRING);\
	}\
	if ((self)-> attr)\
	{\
		TFixedString_Unlock((self)-> attr);\
	}\
}

enum {
	SLIM_ABOUTCHANNEL_STATE_START = 0,
	SLIM_ABOUTCHANNEL_STATE_WRITE,
	SLIM_ABOUTCHANNEL_STATE_DONE,
	SLIM_ABOUTCHANNEL_STATEs
};

static TContentChannel
EBLChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TEBLChannel self;
	iTEBLChannel *iself;

	self = EBLChannel_New0();
	if(!self)
		return slim_nil;
	iself = TEBLChannel_Locate(self);
	iself->fBase.fClass = in_class;
	iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_START;
	TEBLChannel_Unlocate(self);

	return (TContentChannel)self;	/* cast to base class */
}

static slim_int EBLChannelPref_Set(TBrowserPref *self, slim_char* out_buf, slim_bool in_printout)
{
	slim_char* s;
	slim_int l = 0;
	if (in_printout)
	{
		out_buf[0] = 0;
	}
	EBL_M_GET_BOOL(self,fAccesskeyFocusOnlySubmitReset,s,l);
	EBL_M_GET_BOOL(self,fAllowHTTPandHTTPS,s,l);
	EBL_M_GET_BOOL(self,fAnimateImage,s,l);
	EBL_M_GET_INT(self,fAnimationImageMaxLoops,s,l);
	EBL_M_GET_INT(self,fAutoLoadImageBound,s,l);
	EBL_M_GET_BOOL(self,fAutoSetFocus,s,l);
	EBL_M_GET_INT(self,fBlinkLimitTime,s,l);
	EBL_M_GET_INT(self,fBlinkOffPeriod,s,l);
	EBL_M_GET_INT(self,fBlinkOnPeriod,s,l);
	EBL_M_GET_INT(self,fBlockquoteMargin_bottom,s,l);
	EBL_M_GET_INT(self,fBlockquoteMargin_left,s,l);
	EBL_M_GET_INT(self,fBlockquoteMargin_right,s,l);
	EBL_M_GET_INT(self,fBlockquoteMargin_top,s,l);
	EBL_M_GET_INT(self,fCSSDisables,s,l);
	EBL_M_GET_INT(self,fCSSMediaTypes,s,l);
	EBL_M_GET_INT(self,fCacheExpirePeriod,s,l);
	EBL_M_GET_INT(self,fCacheMode,s,l);
	EBL_M_GET_INT(self,fCacheProtectInMemoryCrisis,s,l);
	EBL_M_GET_INT(self,fCanvasMarginHeight,s,l);
	EBL_M_GET_INT(self,fCanvasMarginWidth,s,l);
	EBL_M_GET_INT(self,fContentParserMaxStayTime,s,l);
	EBL_M_GET_INT(self,fContentPersistentMaxStayTime,s,l);
	EBL_M_GET_INT(self,fCookieMode,s,l);
	EBL_M_GET_INT(self,fDNSMaxCacheEntries,s,l);
	EBL_M_GET_INT(self,fDNSMaxRetry,s,l);
	EBL_M_GET_INT(self,fDNSPort,s,l);
	EBL_M_GET_STRING(self,fDNSPrimary,s,l);
	EBL_M_GET_INT(self,fDNSRetryInterval,s,l);
	EBL_M_GET_STRING(self,fDNSSecondary,s,l);
	EBL_M_GET_INT(self,fDaysToExpireVisits,s,l);
	EBL_M_GET_STRING(self,fDefaultStyleSheet,s,l);
	EBL_M_GET_INT(self,fDeleteImageBound,s,l);
	EBL_M_GET_BOOL(self,fDisableFilep,s,l);
	EBL_M_GET_BOOL(self,fDisplayCompact,s,l);
	EBL_M_GET_BOOL(self,fImageDisables,s,l);
	EBL_M_GET_BOOL(self,fDisplayTable,s,l);
	EBL_M_GET_INT(self,fDragThreshold,s,l);
	EBL_M_GET_INT(self,fEditorDrawDelayPeriod,s,l);
	EBL_M_GET_INT(self,fEditorMaxStayTimeBG,s,l);
	EBL_M_GET_INT(self,fEditorMaxStayTimeFG,s,l);
	EBL_M_GET_BOOL(self,fEnableBlink,s,l);
	EBL_M_GET_BOOL(self,fEnableCanvasElement,s,l);
	EBL_M_GET_BOOL(self,fEnableClientPull,s,l);
	EBL_M_GET_BOOL(self,fEnableEmbed,s,l);
	EBL_M_GET_BOOL(self,fEnableFrameSet,s,l);
	EBL_M_GET_BOOL(self,fEnableIECompatDOM,s,l);
	EBL_M_GET_BOOL(self,fEnableIFrame,s,l);
	EBL_M_GET_BOOL(self,fEnableImageDefaultAlt,s,l);
	EBL_M_GET_BOOL(self,fEnableTabIndex,s,l);
	EBL_M_GET_BOOL(self,fFitIntoPane,s,l);
	EBL_M_GET_INT(self,fFocusOutlineWidth,s,l);
	EBL_M_GET_INT(self,fFocusOutlineWidthForControl,s,l);
	EBL_M_GET_INT(self,fFocusOutlineWidthForIFrame,s,l);
	EBL_M_GET_INT(self,fFocusOutlineWidthForPlugin,s,l);
	EBL_M_GET_INT(self,fFrameSetThumbnail,s,l);
	EBL_M_GET_INT(self,fHTTPConnectTimeout,s,l);
	EBL_M_GET_INT(self,fHTTPKeepAliveTimeout,s,l);
	EBL_M_GET_INT(self,fHTTPMaxStreams,s,l);
	EBL_M_GET_INT(self,fHTTPPort,s,l);
	EBL_M_GET_INT(self,fHTTPReqTimeout,s,l);
	EBL_M_GET_INT(self,fHTTPRspTimeout,s,l);
	EBL_M_GET_INT(self,fHTTPSPort,s,l);
	EBL_M_GET_INT(self,fI18NArchLangSet,s,l);
	EBL_M_GET_INT(self,fI18NAutoDetectLangSet,s,l);
	EBL_M_GET_INT(self,fI18NRequestedCharSet,s,l);
#ifdef STB_PATCHES_IGNORE_SOP
	EBL_M_GET_BOOL(self,fIgnoreSameOriginPolicy,s,l);
#endif
	EBL_M_GET_INT(self,fImageMag,s,l);
	EBL_M_GET_BOOL(self,fImageRectAlt,s,l);
#ifdef STB_PATCHES_118
        EBL_M_GET_BOOL(self,fImageRectFrame,s,l);
        EBL_M_GET_BOOL(self,fImageDisplayLoadingIcon,s,l);
#endif /* STB_PATCHES_118 */
	EBL_M_GET_INT(self,fImageResizeAlgorithm,s,l);
	EBL_M_GET_BOOL(self,fIncrementalReflow,s,l);
	EBL_M_GET_BOOL(self,fJavaScriptAdjustTime,s,l);
	EBL_M_GET_BOOL(self,fKeepResizedImage,s,l);
	EBL_M_GET_BOOL(self,fKinsoku,s,l);
	EBL_M_GET_INT(self,fL1ContentSize,s,l);
	EBL_M_GET_INT(self,fL1Entries,s,l);
	EBL_M_GET_INT(self,fL1TotalSize,s,l);
	EBL_M_GET_INT(self,fL2ContentSize,s,l);
	EBL_M_GET_INT(self,fL2Entries,s,l);
	EBL_M_GET_INT(self,fL2TotalSize,s,l);
	EBL_M_GET_INT(self,fListMarkerPadding,s,l);
	EBL_M_GET_BOOL(self,fLoadPageAsIs,s,l);
	EBL_M_GET_INT(self,fMag,s,l);
	EBL_M_GET_INT(self,fMaxActiveDecoders,s,l);
	EBL_M_GET_INT(self,fMaxCookiesPerDomain,s,l);
	EBL_M_GET_INT(self,fMaxHistories,s,l);
	EBL_M_GET_INT(self,fMaxImageDelayTime,s,l);
	EBL_M_GET_INT(self,fMaxImageHeight,s,l);
	EBL_M_GET_INT(self,fMaxImageWidth,s,l);
	EBL_M_GET_INT(self,fMaxLenPerCookie,s,l);
	EBL_M_GET_INT(self,fMaxPageAuth,s,l);
	EBL_M_GET_INT(self,fMaxPixelsPerDecodedPixelMap,s,l);
	EBL_M_GET_INT(self,fMaxPixelsPerImage,s,l);
	EBL_M_GET_INT(self,fMaxProxyAuth,s,l);
	EBL_M_GET_INT(self,fMaxRedirect,s,l);
	EBL_M_GET_INT(self,fMaxRequestBody,s,l);
	EBL_M_GET_INT(self,fMaxRequestHeader,s,l);
	EBL_M_GET_INT(self,fMaxStreams,s,l);
	EBL_M_GET_INT(self,fMaxTotalContentsSize,s,l);
	EBL_M_GET_INT(self,fMaxTotalCookies,s,l);
	EBL_M_GET_INT(self,fMaxVisits,s,l);
	EBL_M_GET_INT(self,fMinImageDelayTime,s,l);
	EBL_M_GET_INT(self,fMinSleepTimeInNetworking,s,l);
	EBL_M_GET_INT(self,fMultipleSelectDefaultSize,s,l);
	EBL_M_GET_STRING(self,fNavigatorAppCodeName,s,l);
	EBL_M_GET_STRING(self,fNavigatorAppName,s,l);
	EBL_M_GET_STRING(self,fNavigatorAppVersion,s,l);
	EBL_M_GET_STRING(self,fNavigatorLanguage,s,l);
	EBL_M_GET_STRING(self,fNavigatorPlatform,s,l);
	EBL_M_GET_STRING(self,fNavigatorUserAgent,s,l);
	EBL_M_GET_STRING(self,fNoProxyHosts,s,l);
	EBL_M_GET_BOOL(self,fNotifyFrameSetState,s,l);
	EBL_M_GET_INT(self,fNotifyInclError,s,l);
	EBL_M_GET_INT(self,fNotifyStreamState,s,l);
	EBL_M_GET_INT(self,fPDConfig,s,l);
	EBL_M_GET_INT(self,fPageMakerMaxStayTime,s,l);
	EBL_M_GET_BOOL(self,fPixelMapProtectInMemoryCrisis,s,l);
	EBL_M_GET_BOOL(self,fPriorityOverMetaHTTPEquiv_cache_control,s,l);
	EBL_M_GET_BOOL(self,fPriorityOverMetaHTTPEquiv_refresh,s,l);
	EBL_M_GET_BOOL(self,fProgressiveOnlyDisplayed,s,l);
	EBL_M_GET_INT(self,fProxyHTTPPort,s,l);
	EBL_M_GET_INT(self,fProxyHTTPSPort,s,l);
	EBL_M_GET_FIXEDSTRING(self,fProxyHost,s,l);
	EBL_M_GET_INT(self,fQueryRequestInclMask,s,l);
	EBL_M_GET_BOOL(self,fRememberFormValue,s,l);
	EBL_M_GET_BOOL(self,fRunJavaScript,s,l);
	EBL_M_GET_INT(self,fSSLVersion,s,l);
	EBL_M_GET_INT(self,fScriptDisables,s,l);
	EBL_M_GET_INT(self,fScriptTimeout,s,l);
#ifndef SLIM_CONFIG_LOOM
	EBL_M_GET_INT(self,fJSGCDelayPeriodOnProg,s,l);
#else
	EBL_M_GET_INT(self,fJSGCHeartBeatPeriod,s,l);
	EBL_M_GET_INT(self,fJSGCHeadroom,s,l);
#endif
	EBL_M_GET_BOOL(self,fSendCookie,s,l);
	EBL_M_GET_BOOL(self,fSendProxyKeepAlive,s,l);
	EBL_M_GET_BOOL(self,fSendReferer,s,l);
	EBL_M_GET_BOOL(self,fSimpleImagePlaceHolder,s,l);
	EBL_M_GET_INT(self,fSingleSelectDefaultSize,s,l);
	EBL_M_GET_INT(self,fSplitBltThreshold,s,l);
	EBL_M_GET_URLSTRING(self,fStartPage,s,l);
	EBL_M_GET_INT(self,fTabOrder,s,l);
	EBL_M_GET_INT(self,fTabWidth,s,l);
	EBL_M_GET_INT(self,fTableLayout,s,l);
	EBL_M_GET_INT(self,fTextMag,s,l);
	EBL_M_GET_INT(self,fTextareaCols,s,l);
	EBL_M_GET_INT(self,fTextareaRows,s,l);
	EBL_M_GET_BOOL(self,fUTF8EncodedURL,s,l);
	EBL_M_GET_BOOL(self,fUseHTTP11OverProxy,s,l);
	EBL_M_GET_BOOL(self,fUseHTTP11PipeLine,s,l);
	EBL_M_GET_BOOL(self,fUseIDN,s,l);
	EBL_M_GET_BOOL(self,fUseProxy,s,l);
	EBL_M_GET_STRING(self,fUserStyleSheet,s,l);
	EBL_M_GET_BOOL(self,fWaitDecodeImage,s,l);
	EBL_M_GET_BOOL(self,fWaitStartMarquee,s,l);
	EBL_M_GET_INT(self,fWapMarqueeSpeedFast,s,l);
	EBL_M_GET_INT(self,fWapMarqueeSpeedNormal,s,l);
	EBL_M_GET_INT(self,fWapMarqueeSpeedSlow,s,l);
	EBL_M_GET_INT(self,fWindowInherits,s,l);
	EBL_M_GET_INT(self,fWindowInheritsX,s,l);
	EBL_M_GET_BOOL(self,fWordWrap,s,l);
#ifdef STB_PATCHES_111
	EBL_M_GET_BOOL(self,fFocusOutlineInside,s,l);
#endif
#ifdef STB_PATCHES_112
	EBL_M_GET_BOOL(self,fFocusOutlineCSSOverwrite,s,l);
#endif
#ifdef STB_PATCHES_169
	EBL_M_GET_BOOL(self,fHighlightLinkFocused,s,l);
#endif
#ifdef BROWSERLIB_NETTV_BILD
	EBL_M_GET_URLSTRING(self,fCustomHttp,s,l);
#endif
	return l;
}

/* protected */
static slim_int iTEBLChannel_DefaultWriteContent(iTEBLChannel *in_channel, TContentSpec in_spec, slim_split_ss *in_ss, slim_opaque in_userdata, slim_int *out_mimetype)
{
	slim_char *buf;
	slim_int buf_len, written_len, err, contlen;
	TEBLChannelClass *myclass = (TEBLChannelClass *)in_channel->fBase.fClass;
	TBrowser* iBrowser;

	written_len = slim_strlen(EBL_C_CHANNEL_START)+slim_strlen(EBL_C_CHANNEL_END);
	*out_mimetype = SLIM_MIME_TEXT_HTML;
	iBrowser = EBL_getBrowser(myclass->ebl);
	contlen = EBLChannelPref_Set(&iBrowser->fPref,slim_nil,slim_false);
	written_len += contlen;
	buf = TContentSpec_WriteStart(in_spec, written_len, &buf_len);
	if(!buf || buf_len < written_len){
		written_len = 0;
		err = SLIM_E_NOMEM;
	}else{
		slim_memcpy(buf, SLIM_T(EBL_C_CHANNEL_START), slim_strlen(EBL_C_CHANNEL_START));
		EBLChannelPref_Set(&iBrowser->fPref,buf+slim_strlen(EBL_C_CHANNEL_START),slim_true);
		slim_memcpy(buf+slim_strlen(EBL_C_CHANNEL_START)+contlen,
			SLIM_T(EBL_C_CHANNEL_END), slim_strlen(EBL_C_CHANNEL_START));
		err = SLIM_E_OK;
	}
	TContentSpec_WriteEnd(in_spec, written_len);
	return err;
}

static slim_int
iTEBLChannel_WriteContent(iTEBLChannel *self, TContentSpec in_spec)
{
	TURLString url;
	slim_int mimetype, err;
	slim_split_ss ss[2];
	TEBLChannelClass *myclass = (TEBLChannelClass *)self->fBase.fClass;

	url = TContentSpec_URL(in_spec);
	SLIM_SPLIT_SS_SET(ss[0], TURLString_Lock(url), TURLString_Length(url));
	SLIM_ASSERT(slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_T("about:"), 6));

	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 6);
	
	if(myclass->fWriteContent)
		err = (*myclass->fWriteContent)(self, in_spec, &ss[0], myclass->fBase.fUserData, &mimetype);
	else
		err = iTEBLChannel_DefaultWriteContent(self, in_spec, &ss[0], myclass->fBase.fUserData, &mimetype);

	TContentSpec_WriteClose(in_spec);
	TURLString_Unlock(url);

	if(err == SLIM_E_OK) {
		TContentSpec_SetContentType(in_spec, mimetype);
		TContentSpec_SetFlag(in_spec, SLIM_CONTENT_TYPEAVAIL, slim_true);
	}

	return err;
}

static slim_int
TEBLChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	TEBLChannel self = (TEBLChannel)base;
	iTEBLChannel *iself;
	slim_int poll, err;

	*out_sleep = 0;
	iself = TEBLChannel_Lock(self);
	switch (iself->fBase.fState){
	case SLIM_ABOUTCHANNEL_STATE_START:
		TContentSpec_WriteOpen(in_spec, -1);
		iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_WRITE;
		/* fall through */
	case SLIM_ABOUTCHANNEL_STATE_WRITE:
		err = iTEBLChannel_WriteContent(iself, in_spec);
		if(err != SLIM_E_OK){
			TContentSpec_SetErrorCode(in_spec, err);
			poll = SLIM_POLL_ERROR;
			break;
		}
		iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_DONE;
		/* fall through */
	case SLIM_ABOUTCHANNEL_STATE_DONE:
		poll = SLIM_POLL_DONE;
		break;
	default:
		poll = SLIM_POLL_ERROR;
		break;
	}
	TEBLChannel_Unlock(self);
	return poll;
}

static void
TEBLChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	TEBLChannel self = (TEBLChannel)base;
	TEBLChannel_Delete0(self);
}

static void
TEBLChannel_Abort(TContentChannel base, TContentSpec in_spec)
{
}

static void
TEBLChannel_MakePersistent(TContentChannel self, slim_bool in_persistent)
{
}

static void
TEBLChannel_SetCachePin(TContentChannel self, slim_bool in_pin)
{
}

static slim_int
TEBLChannel_DetermineRetriever(TContentChannelClass *in_class,
								 TURLString in_url, slim_int in_method, TPostData in_post_data,
								 slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type)
{
	if (out_cache_type)
		*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
	return SLIM_CONTENT_RETRIEVER_CHANNEL;
}

static void
TEBLChannel_SyncPersistentInfo(TContentChannelClass *in_class)
{
}

/* API */

slim_bool
EBLChannel_SetWriteContentProc(TEBLChannelClass *in_class, EBLChannel_WriteContentProc in_proc, slim_opaque in_userdata)
{
	if(!in_proc)
		return slim_false;
	in_class->fBase.fUserData = in_userdata;
	in_class->fWriteContent = in_proc;
	return slim_true;
}

slim_bool
EBLChannel_Initialize(hEBL ebl, TEBLChannelClass *in_class, TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	in_class->fBase.fNewProc = EBLChannel_New;
	in_class->fBase.fDeleteProc = TEBLChannel_Delete;
	in_class->fBase.fProgressProc = TEBLChannel_Progress;
	in_class->fBase.fAbortProc = TEBLChannel_Abort;
	in_class->fBase.fMakePersistentProc = TEBLChannel_MakePersistent;
	in_class->fBase.fSetCachePinProc = TEBLChannel_SetCachePin;
	in_class->fBase.fDetermineRetrieverProc = TEBLChannel_DetermineRetriever;
	in_class->fBase.fSyncPersistentInfoProc = TEBLChannel_SyncPersistentInfo;
	in_class->fBase.fMIMEInfoClass = in_mime_class;
	in_class->fBase.fURLSchemeInfoClass = in_scheme_class;
	in_class->fBase.fUserData = slim_nil;
	in_class->fWriteContent = slim_nil;
	in_class->ebl = ebl;
	return slim_true;
}

void
EBLChannel_Finalize(TEBLChannelClass *in_class)
{
}



