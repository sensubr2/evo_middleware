/*
	eblprivate.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include "eblprivate.h"
#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblsettingsmanager.h"
#endif

#define EBL_C_INI_BUFFER_LENGTH 512

/*
 *	Macros for setting values
 */

#define EBL_SET_INI_DATA_STRING(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			if (slim_strlen(in_str) > (slim_strlen((slim_char *)#in_pref"="))) \
			{ \
				stringValue = &substr[prefLen + 1]; \
				if (stringValue) \
					TBrowserPrefSet_Set(set, in_pref, \
										String_NewSS(stringValue, slim_strlen(in_str) - prefLen - 1)); \
			} \
			else \
				TBrowserPrefSet_Set(set, in_pref, 0); \
			set->fFlag.in_pref = 1; \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_INI_DATA_FIXEDSTRING(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			if (slim_strlen(in_str) > (slim_strlen((slim_char *)#in_pref"="))) \
			{ \
				stringValue = &substr[prefLen + 1]; \
				if (stringValue) \
					TBrowserPrefSet_Set(set, in_pref, \
										FixedString_NewSS(stringValue, slim_strlen(in_str) - prefLen - 1)); \
			} \
			set->fFlag.in_pref = 1; \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_INI_DATA_URLSTRING(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			if (slim_strlen(in_str) > (slim_strlen((slim_char *)#in_pref"="))) \
			{ \
				stringValue = &substr[prefLen + 1]; \
				if (stringValue) \
					TBrowserPrefSet_Set(set, in_pref, \
										URLString_NewSS(stringValue, slim_strlen(in_str) - prefLen - 1)); \
			} \
			set->fFlag.in_pref = 1; \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_INI_DATA_INT(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int  value = 0; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			stringValue = &substr[prefLen + 1]; \
			value = slim_ss_atoi(stringValue, slim_strlen(stringValue), slim_nil, slim_nil); \
			TBrowserPrefSet_Set(set, in_pref, value); \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_INI_DATA_BOOL(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int  value = 0; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			stringValue = &substr[prefLen + 1]; \
			if (slim_strncmp(stringValue, (slim_char *)"true", 4) == 0) \
				value = 1; \
				else if (slim_strncmp(stringValue, (slim_char *)"0", 1) != 0) \
					value = 1; \
			TBrowserPrefSet_Set(set, in_pref, value); \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_EBL_INI_DATA_STRING(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			if (slim_strlen(in_str) > (slim_strlen((slim_char *)#in_pref"="))) \
			{ \
				stringValue = &substr[prefLen + 1]; \
				if (stringValue) \
					EBL_setEBLPrefSet(set, in_pref, \
										String_NewSS(stringValue, slim_strlen(in_str) - prefLen - 1)); \
			} \
			set->fFlag.in_pref = 1; \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_EBL_INI_DATA_INT(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int  value = 0; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			stringValue = &substr[prefLen + 1]; \
			value = slim_ss_atoi(stringValue, slim_strlen(stringValue), slim_nil, slim_nil); \
			EBL_setEBLPrefSet(set, in_pref, value); \
			found = slim_true; \
		} \
	} \
}

#define EBL_SET_EBL_INI_DATA_BOOL(set, in_pref, in_str) \
{ \
	slim_char *stringValue = slim_nil; \
	slim_char *substr; \
	slim_int  value = 0; \
	slim_int prefLen = slim_strlen((slim_char *)#in_pref); \
	if (set->fFlag.in_pref == 0 && !found) \
	{ \
		substr = EBL_strstr((const slim_char *)in_str, (const slim_char *)#in_pref"="); \
		if (substr) \
		{ \
			stringValue = &substr[prefLen + 1]; \
			if (slim_strncmp(stringValue, (slim_char *)"true", 4) == 0) \
				value = 1; \
				else if (slim_strncmp(stringValue, (slim_char *)"0", 1) != 0) \
					value = 1; \
			EBL_setEBLPrefSet(set, in_pref, value); \
			found = slim_true; \
		} \
	} \
}

/*
 *	Macros for writing ini-file
 */
#define EBL_WRITE_INI_FILE_INTEGER(filehandle, in_pref, linefeed) \
{ \
	TString Tstr; \
	slim_int len = 0; \
	slim_char	tmpStr[10]; \
	Tstr = String_NewCS((slim_char *)#in_pref"="); \
	len = slim_format_int(tmpStr, browserPref->in_pref); \
	TString_AppendSS(Tstr, tmpStr, len); \
	TString_AppendCS(Tstr, (slim_char *)linefeed); \
	iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
	TString_Unlock(Tstr); \
	TString_Delete(Tstr); \
}

#define EBL_WRITE_INI_FILE_STRING(filehandle, in_pref, linefeed) \
{ \
	TString Tstr; \
	Tstr = String_NewCS((slim_char *)#in_pref"="); \
	if (browserPref->in_pref) \
	{ \
		TString_AppendTS(Tstr, browserPref->in_pref); \
	} \
	TString_AppendCS(Tstr, (slim_char *)linefeed); \
	iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
	TString_Unlock(Tstr); \
	TString_Delete(Tstr); \
}

#define EBL_WRITE_INI_FILE_FIXEDSTRING(filehandle, in_pref, linefeed) \
{ \
	TString Tstr;\
	Tstr = String_NewCS((slim_char *)#in_pref"="); \
	if (browserPref->in_pref) \
	{ \
		TString_AppendCS(Tstr, TFixedString_Lock(browserPref->in_pref)); \
		TFixedString_Unlock(browserPref->in_pref); \
	} \
	TString_AppendCS(Tstr, (slim_char *)linefeed); \
	iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
	TString_Unlock(Tstr); \
	TString_Delete(Tstr); \
}

#define EBL_WRITE_INI_FILE_URLSTRING(filehandle, in_pref, linefeed) \
{ \
	TString Tstr;\
	Tstr = String_NewCS((slim_char *)#in_pref"="); \
	if (browserPref->in_pref) \
	{ \
		TString_AppendCS(Tstr, TURLString_Lock(browserPref->in_pref)); \
		TURLString_Unlock(browserPref->in_pref); \
	} \
	TString_AppendCS(Tstr, (slim_char *)linefeed); \
	iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
	TString_Unlock(Tstr); \
	TString_Delete(Tstr); \
}

#define EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, in_pref, linefeed) \
{ \
	TString Tstr; \
	slim_int len = 0; \
	slim_char	tmpStr[10]; \
	Tstr = String_NewCS((slim_char *)#in_pref"="); \
	len = slim_format_int(tmpStr, EBLPref->in_pref); \
	TString_AppendSS(Tstr, tmpStr, len); \
	TString_AppendCS(Tstr, (slim_char *)linefeed); \
	iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
	TString_Unlock(Tstr); \
	TString_Delete(Tstr); \
}

#define EBL_WRITE_EBL_INI_FILE_STRING(filehandle, in_pref, linefeed) \
{ \
	TString Tstr; \
	if (EBLPref) \
	{ \
		Tstr = String_NewCS((slim_char *)#in_pref"="); \
		if (EBLPref->in_pref) \
		{ \
			TString_AppendTS(Tstr, EBLPref->in_pref); \
		} \
		TString_AppendCS(Tstr, (slim_char *)linefeed); \
		iPartWritten = slimFileWritePeer(filehandle, TString_Lock(Tstr), TString_Length(Tstr)); \
		TString_Unlock(Tstr); \
		TString_Delete(Tstr); \
	} \
}

slim_char* EBL_strstr(const slim_char * str1, const slim_char * str2)
{
	slim_char *cp = (slim_char *) str1;
	slim_char *s1, *s2;

	if (!*str2)
	{
		return((slim_char *)str1);
	}

	while (*cp)
	{
		s1 = cp;
		s2 = (slim_char *) str2;

        while ( *s1 && *s2 && !(*s1-*s2) )
		{
			s1++, s2++;
		}

		if (!*s2)
		{
			return(cp);
		}

		cp++;
	}

	return(NULL);
}


static slim_int EBL_EndofOneLine (hEBL self,slim_char *in_buffer, slim_int in_bufsize)
{
	sEBL			    *iself;
	slim_int			currentPos	= 0;
	slim_char			*linefeed	= slim_nil;
	slim_char			*testbuffer = slim_nil;
	slim_int			linefeedLen = 0;
	
	iself = slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	linefeedLen = slim_strlen(linefeed);
	slim_handle_unlock(self);
	
	testbuffer = in_buffer;
	
	if (linefeed != slim_nil)
	{
		/* Look for linefeed */
		while(slim_strncmp(testbuffer, linefeed, linefeedLen)
			&& currentPos < in_bufsize)
		{
			testbuffer++;
			currentPos++;
		}
		if (currentPos == in_bufsize)
		{
			return -1;  /*not found*/
		}
		else
			return currentPos;
	}
	return -2; /*no linefeed*/
}

static slim_int EBL_parseIniFileData(hEBL self,
										  slim_char *in_buffer,
										  slim_int in_len,
										  TBrowserPrefSet *browserPref,
										  sEBLPrefSet *EBLPref)
{
	slim_char			*str = slim_nil;
	TString				Tstr = slim_nil;
	slim_bool 			ret = slim_false;
	slim_char			*linefeed = slim_nil;
	sEBL			    *iself = slim_nil;
	slim_int			linefeedLen = 0;
	slim_bool			found = slim_false;

	iself = slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	linefeedLen = slim_strlen(linefeed);
	slim_handle_unlock(self);

	if (linefeed != slim_nil)
	{
		Tstr = String_NewSS(in_buffer, in_len);
		str = TString_Lock(Tstr);
				/* Look for settings */
		if (in_buffer[0] != '#')
		{
			/* Fill Browser Core Prefset */
			EBL_SET_INI_DATA_BOOL(browserPref, fAccesskeyFocusOnlySubmitReset, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fAllowHTTPandHTTPS, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fAnimateImage, str);
			EBL_SET_INI_DATA_INT(browserPref, fAnimationImageMaxLoops, str);
			EBL_SET_INI_DATA_INT(browserPref, fAutoLoadImageBound, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fAutoSetFocus, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlinkLimitTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlinkOffPeriod, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlinkOnPeriod, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlockHeightPolicy, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlockquoteMargin_bottom, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlockquoteMargin_left, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlockquoteMargin_right, str);
			EBL_SET_INI_DATA_INT(browserPref, fBlockquoteMargin_top, str);
			EBL_SET_INI_DATA_INT(browserPref, fCSSDisables, str);
			EBL_SET_INI_DATA_INT(browserPref, fCSSMediaTypes, str);
			EBL_SET_INI_DATA_INT(browserPref, fCacheExpirePeriod, str);
			EBL_SET_INI_DATA_INT(browserPref, fCacheMode, str);
			EBL_SET_INI_DATA_INT(browserPref, fCacheProtectInMemoryCrisis, str);
			EBL_SET_INI_DATA_INT(browserPref, fCanvasMarginHeight, str);
			EBL_SET_INI_DATA_INT(browserPref, fCanvasMarginWidth, str);
			EBL_SET_INI_DATA_INT(browserPref, fContentParserMaxStayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fContentPersistentMaxStayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fCookieMode, str);
			EBL_SET_INI_DATA_INT(browserPref, fDNSMaxCacheEntries, str);
			EBL_SET_INI_DATA_INT(browserPref, fDNSMaxRetry, str);
			EBL_SET_INI_DATA_INT(browserPref, fDNSPort, str);
			EBL_SET_INI_DATA_STRING(browserPref, fDNSPrimary, str);
			EBL_SET_INI_DATA_INT(browserPref, fDNSRetryInterval, str);
			EBL_SET_INI_DATA_STRING(browserPref, fDNSSecondary, str);
			EBL_SET_INI_DATA_INT(browserPref, fDOMSettings, str);
			EBL_SET_INI_DATA_INT(browserPref, fDaysToExpireVisits, str);
			EBL_SET_INI_DATA_STRING(browserPref, fDefaultStyleSheet, str);
			EBL_SET_INI_DATA_INT(browserPref, fDeleteImageBound, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fDisableFilep, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fDisplayCompact, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fDisplayTable, str);
			EBL_SET_INI_DATA_INT(browserPref, fDocTypeMode, str);
			EBL_SET_INI_DATA_INT(browserPref, fDragThreshold, str);
			EBL_SET_INI_DATA_INT(browserPref, fEditorDrawDelayPeriod, str);
			EBL_SET_INI_DATA_INT(browserPref, fEditorMaxStayTimeBG, str);
			EBL_SET_INI_DATA_INT(browserPref, fEditorMaxStayTimeFG, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableBlink, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableCanvasElement, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableClientPull, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableCursor, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableEmbed, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableFrameSet, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableIECompatDOM, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableIFrame, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableImageDefaultAlt, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableMarquee, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableTabIndex, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fEnableUserScript, str);
#ifdef SLIM_CONFIG_USE_USERSCRIPT
			EBL_SET_INI_DATA_STRING(browserPref, fUserScriptURL, str);
#endif
			EBL_SET_INI_DATA_INT(browserPref, fFilepCharSet, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fFitIntoPane, str);
			EBL_SET_INI_DATA_INT(browserPref, fFocusOutlineWidth, str);
			EBL_SET_INI_DATA_INT(browserPref, fFocusOutlineWidthForControl, str);
			EBL_SET_INI_DATA_INT(browserPref, fFocusOutlineWidthForIFrame, str);
			EBL_SET_INI_DATA_INT(browserPref, fFocusOutlineWidthForPlugin, str);
			EBL_SET_INI_DATA_INT(browserPref, fFrameSetThumbnail, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPConnectTimeout, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPKeepAliveTimeout, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPMaxPipelineRequests, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPMaxStreams, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPPort, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPReqTimeout, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPRspTimeout, str);
			EBL_SET_INI_DATA_INT(browserPref, fHTTPSPort, str);
			EBL_SET_INI_DATA_INT(browserPref, fI18NArchLangSet, str);
			EBL_SET_INI_DATA_INT(browserPref, fI18NAutoDetectLangSet, str);
			EBL_SET_INI_DATA_INT(browserPref, fI18NRequestedCharSet, str);
#ifdef STB_PATCHES_IGNORE_SOP
			EBL_SET_INI_DATA_BOOL(browserPref, fIgnoreSameOriginPolicy, str);			
#endif
			EBL_SET_INI_DATA_INT(browserPref, fImageDecodeMaxStayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fImageDisables, str);
			EBL_SET_INI_DATA_INT(browserPref, fImageMag, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fImageRectAlt, str);
#ifdef STB_PATCHES_118
						EBL_SET_INI_DATA_BOOL(browserPref, fImageRectFrame, str);
						EBL_SET_INI_DATA_BOOL(browserPref, fImageDisplayLoadingIcon, str);
#endif /* STB_PATCHES_118 */
			EBL_SET_INI_DATA_INT(browserPref, fImageResizeAlgorithm, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fIncrementalReflow, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fJavaScriptAdjustTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fJavaScriptSettings, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fKeepResizedImage, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fKinsoku, str);
			EBL_SET_INI_DATA_INT(browserPref, fL1ContentSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fL1Entries, str);
			EBL_SET_INI_DATA_INT(browserPref, fL1TotalSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fL2ContentSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fL2Entries, str);
			EBL_SET_INI_DATA_INT(browserPref, fL2TotalSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fLineHeightPolicy, str);
			EBL_SET_INI_DATA_INT(browserPref, fListMarkerPadding, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fLoadPageAsIs, str);
			EBL_SET_INI_DATA_INT(browserPref, fMag, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxActiveDecoders, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxCookiesPerDomain, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxHistories, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxImageDelayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxImageHeight, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxImageWidth, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxLenPerCookie, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxPageAuth, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxPixelsPerDecodedPixelMap, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxPixelsPerImage, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxProxyAuth, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxRedirect, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxRequestBody, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxRequestHeader, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxStreams, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxTotalContentsSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxTotalCookies, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxTotalCookiesLen, str);
			EBL_SET_INI_DATA_INT(browserPref, fMaxVisits, str);
			EBL_SET_INI_DATA_INT(browserPref, fMinImageDelayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fMinSleepTimeInNetworking, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fMobileLinkDiscovery, str);
			EBL_SET_INI_DATA_INT(browserPref, fMultipleSelectDefaultSize, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorAppCodeName, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorAppMinorVersion, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorAppName, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorAppVersion, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorBrowserLanguage, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorCPUClass, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorLanguage, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorOSCPU, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fNavigatorOnLine, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorPlatform, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorProduct, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorProductSub, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorSystemLanguage, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorUserAgent, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorUserLanguage, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorVendor, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNavigatorVendorSub, str);
			EBL_SET_INI_DATA_STRING(browserPref, fNoProxyHosts, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fNotifyFrameSetState, str);
			EBL_SET_INI_DATA_INT(browserPref, fNotifyInclError, str);
			EBL_SET_INI_DATA_INT(browserPref, fNotifyStreamState, str);
			EBL_SET_INI_DATA_INT(browserPref, fPDConfig, str);
			EBL_SET_INI_DATA_INT(browserPref, fPageMakerMaxStayTime, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fPixelMapProtectInMemoryCrisis, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fPriorityOverMetaHTTPEquiv_cache_control, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fPriorityOverMetaHTTPEquiv_refresh, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fProgressiveOnlyDisplayed, str);
			EBL_SET_INI_DATA_INT(browserPref, fProxyHTTPPort, str);
			EBL_SET_INI_DATA_INT(browserPref, fProxyHTTPSPort, str);
			EBL_SET_INI_DATA_FIXEDSTRING(browserPref, fProxyHost, str);
			EBL_SET_INI_DATA_INT(browserPref, fQueryRequestInclMask, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fQueryStartScript, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fRememberFormValue, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fRunJavaScript, str);
			EBL_SET_INI_DATA_INT(browserPref, fSSLVersion, str);
			/*EBL_SET_INI_DATA_INT(browserPref, fScriptDisables, str);*/
			EBL_SET_INI_DATA_INT(browserPref, fScriptMaxStayTime, str);
			EBL_SET_INI_DATA_INT(browserPref, fScriptTimeout, str);
#ifndef SLIM_CONFIG_LOOM
			EBL_SET_INI_DATA_INT(browserPref, fJSGCDelayPeriodOnProg, str);
#else
			EBL_SET_INI_DATA_INT(browserPref, fJSGCHeartBeatPeriod, str);
			EBL_SET_INI_DATA_INT(browserPref, fJSGCHeadroom, str);
#endif
			EBL_SET_INI_DATA_BOOL(browserPref, fSendCookie, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fSendProxyKeepAlive, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fSendReferer, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fSimpleImagePlaceHolder, str);
			EBL_SET_INI_DATA_INT(browserPref, fSingleSelectDefaultSize, str);
			EBL_SET_INI_DATA_INT(browserPref, fSplitBltThreshold, str);
			EBL_SET_INI_DATA_URLSTRING(browserPref, fStartPage, str);
			EBL_SET_INI_DATA_INT(browserPref, fTabOrder, str);
			EBL_SET_INI_DATA_INT(browserPref, fTabWidth, str);
			EBL_SET_INI_DATA_INT(browserPref, fTableLayout, str);
			EBL_SET_INI_DATA_INT(browserPref, fTextMag, str);
			EBL_SET_INI_DATA_INT(browserPref, fTextareaCols, str);
			EBL_SET_INI_DATA_INT(browserPref, fTextareaRows, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fUTF8EncodedURL, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fUseHTTP11OverProxy, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fUseHTTP11PipeLine, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fUseIDN, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fUseProxy, str);
			EBL_SET_INI_DATA_STRING(browserPref, fUserStyleSheet, str);
			EBL_SET_INI_DATA_INT(browserPref, fWaitDecodeImage, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fWaitStartMarquee, str);
			EBL_SET_INI_DATA_INT(browserPref, fWapMarqueeSpeedFast, str);
			EBL_SET_INI_DATA_INT(browserPref, fWapMarqueeSpeedNormal, str);
			EBL_SET_INI_DATA_INT(browserPref, fWapMarqueeSpeedSlow, str);
			EBL_SET_INI_DATA_INT(browserPref, fWindowInherits, str);
			EBL_SET_INI_DATA_INT(browserPref, fWindowInheritsX, str);
			EBL_SET_INI_DATA_BOOL(browserPref, fWordWrap, str);
#ifdef STB_PATCHES_111
			EBL_SET_INI_DATA_BOOL(browserPref, fFocusOutlineInside, str);
#endif
#ifdef STB_PATCHES_112
			EBL_SET_INI_DATA_BOOL(browserPref, fFocusOutlineCSSOverwrite, str);
#endif
#ifdef STB_PATCHES_169
			EBL_SET_INI_DATA_BOOL(browserPref, fHighlightLinkFocused, str);
#endif			
			/* Fill EBL Prefset */
#ifdef EBL_USE_SETTINGS_MANAGER
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fHeapSize, str);
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fWirelessProfile, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fWrapMode, str);
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fRapidRendering, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fDefaultBrowsingMode, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fBlockPopup, str);
#if defined (ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE)
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fActiveMemoryHandler, str);
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fMemoryHandlerInfo, str);
#endif
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fPanZoomMode, str);
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fEnableRedirectDialog, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fDefaultPanelWidth, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fDefaultPanelHeight, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fScrollbarSize, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fInsideScrolbarsize, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fMaxNumberCategories, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fMaxNumberBookmarks, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fBookmarkPath, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCookiePath, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fWebDataPath, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fAuthDataPath, str);
			EBL_SET_EBL_INI_DATA_BOOL(EBLPref, fEnableAutoSaveVisitList, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fVisitDataPath, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fSourceViewerCmdLine, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSwiftNaviStartMovePixel, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSwiftNaviAccelerateLimit, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSwiftNaviFriction, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSwiftNaviProcessCycle, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSwiftNaviFirstVelocity, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fSmartNaviStartTime, str);

			EBL_SET_EBL_INI_DATA_INT(EBLPref, fScriptInhibitExecute, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fScriptInhibitSrc, str);

			EBL_SET_EBL_INI_DATA_INT(EBLPref, fPanelMoveStep, str);

#ifdef BROWSERLIB_NETTV_BILD
			EBL_SET_INI_DATA_URLSTRING(browserPref, fCustomHttp, str);
#endif
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt1, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt2, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt3, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt4, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt5, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt6, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt7, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt8, str);
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCustomValueInt9, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCustomValueChar0, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCustomValueChar1, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCustomValueChar2, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCustomValueChar3, str);
			EBL_SET_EBL_INI_DATA_STRING(EBLPref, fCustomValueChar4, str);
#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
			EBL_SET_EBL_INI_DATA_BOOL(browserPref, fCookieAllowProtocols, str);
#endif /* STB_PATCHES_COOKIE_ALLOW_PROTOCOLS*/
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
			EBL_SET_EBL_INI_DATA_INT(EBLPref, fCookieListLength, str);
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

			ret = slim_true;
#endif
		}
		TString_Unlock(Tstr);
		TString_Delete(Tstr);
	}
	else
	{
		ret = slim_false;
	}

	return ret;
}

slim_int EBL_readEnvFromIniFile(hEBL self, sEBLEnvironmentPrefs *in_envPrefs)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_int		filehandle = -1;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	slim_int		iRead = 0;
#endif
	slim_int		iPartRead = 1;
	slim_int		posLinefeed = 0;
	slim_int		pos = 1;
	slim_int		bufferFilled = 0;
	slim_int		currentPos = 0;
	slim_char		str[EBL_C_INI_BUFFER_LENGTH];
	slim_char		buffer[EBL_C_INI_BUFFER_LENGTH];
	slim_int		bufSize = sizeof(buffer);
	slim_char		*substr = slim_nil;
	slim_char		*stringValue = slim_nil;
	slim_int		value = 0;
	slim_int		bufferLen = bufSize;

	if (in_envPrefs->iniPath)
	{
		filehandle = slimFileOpenPeer(in_envPrefs->iniPath, SLIM_STREAM_READ);
		if (filehandle != -1)
		{			
			if (buffer)
			{
				slim_memset(buffer, 0 , bufferLen);
				while (iPartRead > 0 || bufferFilled > 0)
				{
					iPartRead = slimFileReadPeer(filehandle, &buffer[pos-1], bufSize);
					if (iPartRead == 0)
						break;
					bufferFilled += iPartRead;

					/* Look for linefeed or end of file */
					currentPos = 0;
					while(buffer[currentPos] != '\n' && currentPos < EBL_C_INI_BUFFER_LENGTH-sizeof('\n'))
					{
						currentPos++;
					}

					posLinefeed = currentPos;
					if (posLinefeed > 1)
					{
						if (str)
						{
							slim_memcpy(str, buffer, currentPos);

							/* Look for settings */
							if (currentPos <= iPartRead)
							{
								if (buffer[0] != '#')
								{
									/* For now look for heap size and wireless profile */
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
									substr = EBL_strstr(buffer, (slim_char *)"fHeapSize=");
									if (substr)
									{
										stringValue = &substr[9 + 1];
										value = slim_ss_atoi(stringValue,
															 slim_strlen(stringValue),
															 slim_nil, slim_nil);
										in_envPrefs->heapSize = value;
									}
#endif
									substr = EBL_strstr(buffer, (slim_char *)"fWirelessProfile=");
									if (substr)
									{
										stringValue = &substr[16 + 1];
										value = slim_ss_atoi(stringValue,
															 slim_strlen(stringValue),
															 slim_nil, slim_nil);
										in_envPrefs->wirelessProfile = value;
									}
								}
							}
						}
					}
						
					bufSize = posLinefeed + 1;
					pos = bufferLen - bufSize;
					slim_memcpy(buffer, &buffer[bufSize], pos);
					slim_memset(&buffer[pos], 0, bufSize);
					bufferFilled -= (bufSize);
				}
			}
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			/* Check error */
#ifdef MEMORY_CRISIS_STB_PATCHES
			if (iRead >= 0)
#else
			if (iRead > 0)
#endif
			{	
				ret = SLIM_E_OK;
			}
#endif
			slimFileClosePeer(filehandle);
		}
	}

	return ret;
}

/* if original ebl.ini is currupt, then copy content from src file to dest file
   if src does not exist, will be created */
static slim_bool EBLSettingsManager_Copy_File(hEBL self, slim_char* in_src, slim_char* in_dest)
{
	slim_int filesize			= 0;
	slim_int src_filehandle		= -1;
	slim_int dest_filehandle	= -1;
	slim_bool ret				= slim_false;
	
	src_filehandle  = slimFileOpenPeer(in_src, SLIM_STREAM_READ);
	if (src_filehandle == -1)
	{
		SLIM_DP(("file %s does not exist", in_src));
		return slim_false;
	}

	filesize  = slimFileSeekPeer(src_filehandle, 0, SLIM_SEEK_END);
	if (filesize  > 0)
	{
		slim_char* buf = slim_memory_zeroalloc(filesize);
		slim_int success = 0;
		slimFileSeekPeer(src_filehandle, 0, SLIM_SEEK_SET);
		slimFileReadPeer(src_filehandle, buf,filesize );
		slimFileClosePeer(src_filehandle);
	
		/*slimFileClosePeer(dest_filehandle);*/	
		
		dest_filehandle = slimFileOpenPeer(in_dest, SLIM_STREAM_WRITE);
		if (dest_filehandle != -1) /*file exists*/
		{
			slimFileClosePeer(dest_filehandle);
			if (slimFileDeletePeer(in_dest) != SLIM_E_OK)
			{
				SLIM_DP(("file %s can not be deleted", in_dest));
				slim_memory_free(buf);
				return slim_false;
			}
			else
			{
				/* create new dest file*/
				dest_filehandle = slimFileOpenPeer(in_dest, SLIM_STREAM_CREATE | SLIM_STREAM_WRITE);
				if (dest_filehandle != -1)
				{
					SLIM_DP(("file %s created", in_dest));
				}
			}
		}
		else
		{
			SLIM_DP(("file %s does not exist", in_dest));
			dest_filehandle = slimFileOpenPeer(in_dest, SLIM_STREAM_CREATE | SLIM_STREAM_WRITE);
		}
		
		if (dest_filehandle == -1)
		{
			slim_memory_free(buf);
			SLIM_DP(("dest file %s can not be opened", in_dest));
			return slim_false;
		}
		success = slimFileWritePeer(dest_filehandle, (void*)buf, filesize );
		slimFileClosePeer(dest_filehandle);
		if (success > 0) ret = slim_true;
		slim_memory_free(buf);
	}
	else
		slimFileClosePeer(src_filehandle);

	return ret;
}

static slim_int EBL_findLinefeedFromBuffer(hEBL self, slim_char* in_buf, slim_int in_len)
{
	slim_char	*linefeed   = slim_nil;
	slim_int	linefeedlen = 0;
	sEBL		*iself      = slim_nil;
	slim_int    i           = 0;
	slim_int    ret         = 0; 

	if (in_buf == slim_nil) return -1;

	iself = (sEBL *)slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	linefeedlen = slim_strlen(linefeed);
	
	if (linefeedlen > 0)
	{
		for (; i<in_len;i++)
		{
			/*only check one of 0x0a or 0x0d*/
			if (in_buf[i]==linefeed[0])
			{
				ret++;
			}	
		}
	}

	slim_handle_unlock(self);
	return ret;
}

static slim_int EBL_fineLineNrFromFile(hEBL self, slim_char* in_file)
{
	slim_int line_number	= -1;
	slim_int filehandle		= -1;

	filehandle = slimFileOpenPeer(in_file, SLIM_STREAM_READ);
	if (filehandle != -1)
	{
		slim_int bufsize = slimFileSeekPeer(filehandle, 0, SLIM_SEEK_END);
		
		slim_char *buf = slim_nil;
		slim_int read = 0;
		slimFileSeekPeer(filehandle, 0, SLIM_SEEK_SET);
		buf = (slim_char*)slim_memory_zeroalloc(bufsize);

		read = slimFileReadPeer(filehandle,buf,bufsize);
		
		line_number = EBL_findLinefeedFromBuffer(self, buf, bufsize);
	
		slim_memory_free(buf);
		slimFileClosePeer(filehandle);
	}
	return line_number;
}

static slim_bool EBLSettingsManager_CheckIniValid(hEBL self, slim_char* in_file, int in_linenr)
{
	slim_int count		= 0;
	count = EBL_fineLineNrFromFile(self, in_file);
	if (count == 0)
	{
		return slim_false;
	}

	slim_handle_unlock(self);
	return count == in_linenr;
}

#ifdef STB_PATCHES_193
/* this function converts file in UNIX format to DOS format.
 * If file is passed in DOS format , no conversion is done.
 */
static slim_bool EBL_unix2dos(slim_char** in_buf_in, slim_char** in_buf_out, slim_int *in_write_pos, slim_int in_filesize) {
	slim_bool changed = slim_false;
	slim_int write_pos = 0;
	slim_int i = 0;
	slim_char *buf_in = *in_buf_in;
	slim_char *buf_out = *in_buf_out;
	
	while(i < in_filesize) {
		if (buf_in[i] == '\n' && ((i > 0 && buf_in[i-1] != '\r') || i == 0)) { /* detect \n, but not \r\n */
			buf_out[write_pos++] = '\r';
			buf_out[write_pos++] = '\n';
			changed = slim_true;
			i++;
		} else {
			buf_out[write_pos++] = buf_in[i++];
		}
	}
	if((write_pos > 1) && (buf_out[write_pos-2] != '\r' || buf_out[write_pos-1] != '\n')) { /* in case last line is not terminated */
		buf_out[write_pos++] = '\r';
		buf_out[write_pos++] = '\n';
		changed = slim_true;
	}

	*in_write_pos = write_pos;
	return changed;
}

/* this function converts file in DOS format to UNIX format.
 * If file is passed in UNIX format, no conversion is done.
 */
static slim_bool EBL_dos2unix(slim_char** in_buf_in, slim_char** in_buf_out, slim_int *in_write_pos, slim_int in_filesize) {
	slim_bool changed = slim_false;
	slim_int write_pos = 0;
	slim_int i = 0;
	slim_char *buf_in = *in_buf_in;
	slim_char *buf_out = *in_buf_out;
	
	while(i < in_filesize) {
		if ((buf_in[i] == '\r') && (i+1 < in_filesize) && (buf_in[i+1] == '\n')) { /* detect \r\n */
			buf_out[write_pos++] = '\n';
			changed = slim_true;
			i+=2;
		} else {
			buf_out[write_pos++] = buf_in[i++];
		}
	}
	if(buf_out[write_pos-1] != '\n') { /* in case last line is not terminated */
		buf_out[write_pos++] = '\n';
		changed = slim_true;
	}

	*in_write_pos = write_pos;
	return changed;
}

void EBL_checkIniFile(hEBL self, slim_char *in_path)
{
	sEBL*		iself = slim_nil;
	slim_int	linefeedLen = 0;
	slim_int	filehandle = -1;
	slim_int	filesize = 0;
	slim_char*	linefeed;
	
	iself = slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	linefeedLen = slim_strlen(iself->envSettings.platformLinefeed);
	slim_handle_unlock(self);
	
	if (linefeedLen <= 0) return;
	if (!in_path) return;
	
	filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_READ);
	if (filehandle == -1) return;
	
	filesize = slimFileSeekPeer(filehandle, 0, SLIM_SEEK_END);
	
	if (filesize <= 0) {
		slimFileClosePeer(filehandle);
	}
	else
	{
		slim_bool changed = slim_false;
		slim_int write_pos = 0;
		slim_char* buf_in = slim_memory_zeroalloc(filesize); /* TODO: check if memory was allocated */
		slim_char* buf_out = slim_memory_zeroalloc(filesize*2); /* TODO: check if memory was allocated */
		
		slimFileSeekPeer(filehandle, 0, SLIM_SEEK_SET);
		slimFileReadPeer(filehandle, buf_in, filesize);
		slimFileClosePeer(filehandle);
		
		if(linefeedLen == 2 && linefeed[0] == '\r' && linefeed[1] == '\n') { /* changing UNIX format to DOS format */
			changed = EBL_unix2dos(&buf_in, &buf_out, &write_pos, filesize);
		} else if(linefeedLen == 1 && linefeed[0] == '\n') { /* changing DOS format to UNIX format */
			changed = EBL_dos2unix(&buf_in, &buf_out, &write_pos, filesize);
		} else { /* linefeed is different than UNIX or DOS */
			slim_memory_free(buf_in);
			slim_memory_free(buf_out);
			return;
		}
		
		if (changed == slim_true) {
			filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE);
			if (filehandle != -1) {
				slimFileSeekPeer(filehandle, 0, SLIM_SEEK_SET);
				slimFileWritePeer(filehandle, buf_out, write_pos);
				slimFileClosePeer(filehandle);
			}
		}
		
		slim_memory_free(buf_in);
		slim_memory_free(buf_out);
	}		
}
#endif

#ifdef STB_PATCHES_232
slim_bool EBL_changeLinefeed(hEBL self, slim_char *in_path) {
	sEBL*		iself = slim_nil;
	slim_int	linefeedLen = 0;
	slim_int	filehandle = -1;
	slim_int	filesize = 0;
	slim_char*	linefeed;

	if (!in_path) return slim_false;
	
	iself = slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	linefeedLen = slim_strlen(iself->envSettings.platformLinefeed);
	slim_handle_unlock(self);
	
	if (linefeedLen <= 0) return slim_false;
	
	filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_READ);
	if (filehandle == -1) return slim_false;
	
	filesize = slimFileSeekPeer(filehandle, 0, SLIM_SEEK_END);
	if (filesize <= 0) {
		slimFileClosePeer(filehandle);
	}
	else
	{
		slim_char* buf = slim_memory_zeroalloc(filesize); /* TODO: check if memory was allocated */
		slim_int i;
		
		slimFileSeekPeer(filehandle, 0, SLIM_SEEK_SET);
		slimFileReadPeer(filehandle, buf, filesize);
		slimFileClosePeer(filehandle);
		
		if(linefeedLen == 2 && linefeed[0] == '\r' && linefeed[1] == '\n') { 
			for(i=1; i<filesize; i++) {
				if(buf[i] == '\n' && buf[i-1] != '\r') return slim_true;
			}
		} else if(linefeedLen == 1 && linefeed[0] == '\n') { 
			for(i=0; i<filesize-1; i++) {
				if(buf[i] == '\r' && buf[i+1] == '\n') return slim_true;
			}
		} else {
			slim_memory_free(buf);
			return slim_false;
		}
		
		slim_memory_free(buf);
	}		

	return slim_false;
}
#endif

slim_int EBL_readIniFile(hEBL self,
							  TBrowserPrefSet *inout_browserSet,
							  sEBLPrefSet	*inout_EBLSet,
							  slim_char *in_path)
{
	slim_int				ret			= SLIM_E_GENERIC;
	slim_int				filehandle	= -1;
/*	slim_bool				posLinefeed = 0;*/
	sEBL					*iself = slim_nil;
	slim_int				linefeedLen;
	slim_int				flag;
	slim_int				readpos = 0;
	slim_int				iniLineCount = 0;
	sEBLSettingsManager* settingsmanager = slim_nil;
	sEBLPref *EBLSettings = slim_nil;
	slim_int count = 0;
	slim_char* inibak = slim_nil;
	slim_int bakfilehandle = -1;
	slim_bool noanyinibile = slim_false;
	EBLINIStates  ini_state     = EBL_MSG_INI_DEFAULT;
	slim_int filesize = 0;

/********************************************************/
/* if ini bak file exists, then check the last entry
********************************************************/
	iself = slim_handle_lock(self);
	settingsmanager = slim_handle_lock(iself->fSettingsManager);
	EBLSettings = &settingsmanager->fEBLSettings;
	
#ifdef STB_PATCHES_232
	if(EBL_changeLinefeed(self, iself->envSettings.iniPath)) {				/* change linefeed ... */
		if(slim_strlen(iself->envSettings.platformLinefeed) == 2) {			/* ... from DOS to UNIX */
			iself->envSettings.platformLinefeed = (unsigned char *) "\n";
		} else {															/* ... from UNIX to DOS */
			iself->envSettings.platformLinefeed = (unsigned char *) "\r\n";
		}
	}
#endif
	iniLineCount = EBL_fineLineNrFromFile(self, iself->envSettings.iniPath);
	while(iself->envSettings.iniPath[count++]);
	inibak = slim_memory_zeroalloc(count+4+1);
	slim_strcpy(inibak, iself->envSettings.iniPath);
	slim_strcat(inibak, (slim_char*)".bak");	
	bakfilehandle = slimFileOpenPeer(inibak, SLIM_STREAM_READ);
	/* ebl.ini does not exist, but we have bak file */
	/* iniLineCount == -1, ini file can not be opened*/

	if (iniLineCount == -1 && bakfilehandle == -1)  
	{
		/* handle later*/
		noanyinibile = slim_true;
	}
	else if (iniLineCount != -1 && bakfilehandle == -1)
	{
		/*have ini file, but not backup file*/
		if (EBLSettingsManager_Copy_File(self, iself->envSettings.iniPath, inibak))
		{
			ini_state = EBL_MSG_CREATE_BAK;	
		}
		else
		{
			ini_state = EBL_MSG_CREATE_BAK | EBL_ERR_INI;	
		}
	}
	else if (iniLineCount == -1 && bakfilehandle != -1)
	{
		/* no ebl.ini, but have backup file*/
		slimFileClosePeer(bakfilehandle);
		if (!EBLSettingsManager_Copy_File(self,inibak, iself->envSettings.iniPath)) 	
		{
			ini_state = EBL_MSG_CREATE_INI | EBL_ERR_INI;
			SLIM_DP(("ini file can not be restored"));
		}
		else
		{
			ini_state = EBL_MSG_CREATE_INI ;
		}
	}
	else if (iniLineCount != -1 && bakfilehandle != -1)
	{
		 /* have the both files*/
		slim_bool valid= slim_false;
		slimFileClosePeer(bakfilehandle);
		valid = EBLSettingsManager_CheckIniValid(self, inibak,iniLineCount);
		if (!valid)
		{
			ini_state = EBL_MSG_CURRUPT_INI;
			if (!EBLSettingsManager_Copy_File(self,inibak,iself->envSettings.iniPath)) 	
			{
				ini_state |= EBL_MSG_CREATE_INI | EBL_ERR_INI;
				SLIM_DP(("ini file can not be restored"));
			}
			else
			{
				ini_state |= EBL_MSG_CREATE_INI;
			}	
		}	
	}
	else
	{
		SLIM_ASSERT(slim_false);
	}


	/*test open ini bak file*/
	slim_handle_unlock(iself->fSettingsManager);

	iself = slim_handle_lock(self);
	linefeedLen = slim_strlen(iself->envSettings.platformLinefeed);
	slim_handle_unlock(self);

 	if (linefeedLen > 0)
 	{
		if (in_path)
		{
			filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_READ);
			if (filehandle != -1)
			{
				filesize  = slimFileSeekPeer(filehandle, 0, SLIM_SEEK_END);
				if (filesize <= 0){
					slimFileClosePeer(filehandle);
				}
				else
				{
					slim_char* buf = slim_memory_zeroalloc(filesize);
					slim_int i = 0;
					slim_int linecount = 0;
					slim_char* cur_pos = slim_nil;
					slimFileSeekPeer(filehandle, 0, SLIM_SEEK_SET);
					slimFileReadPeer(filehandle, buf,filesize );
					slimFileClosePeer(filehandle);
					linecount = EBL_fineLineNrFromFile(self, in_path);
					cur_pos = buf;
					for(; i < linecount; i++)
					{
						readpos  = EBL_EndofOneLine(self, cur_pos, filesize);
						
						ini_state |= EBL_MSG_ATTR_INI;
						if (readpos + 1> EBL_C_INI_BUFFER_LENGTH)
						{
							ini_state |= EBL_ERR_INI;
						}
						else
						{
							ini_state |= EBL_MSG_PARSE;
							if (!EBL_parseIniFileData(self, cur_pos, readpos ,
												  inout_browserSet, inout_EBLSet))
								ini_state |= EBL_ERR_INI; 
								
						}
						cur_pos = cur_pos + readpos + linefeedLen;
						filesize = filesize - readpos- linefeedLen;

					}
					slim_memory_free(buf);
					buf = slim_nil;
				}
			
			}
		}		
	}		

	flag = SLIM_FLAG_NONE;
	if(inout_EBLSet->fFlag.fScriptInhibitExecute && inout_EBLSet->fPref.fScriptInhibitExecute)
	{
		flag |= SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE;
	}
	if(inout_EBLSet->fFlag.fScriptInhibitSrc && inout_EBLSet->fPref.fScriptInhibitSrc)
	{
		flag |= SLIM_DEPOT_DISABLE_SCRIPT_SRC;
	}
	TBrowserPrefSet_Set(inout_browserSet, fScriptDisables, flag);
	
	/* Clean up strings in prefsets */
	if (inout_browserSet->fFlag.fDNSPrimary
		&& !inout_browserSet->fPref.fDNSPrimary)
	{
		inout_browserSet->fFlag.fDNSPrimary = 0;
	}
	if (inout_browserSet->fFlag.fDNSSecondary
		&& !inout_browserSet->fPref.fDNSSecondary)
	{
		inout_browserSet->fFlag.fDNSSecondary = 0;
	}
	if (inout_browserSet->fFlag.fDefaultStyleSheet
		&& !inout_browserSet->fPref.fDefaultStyleSheet)
	{
		inout_browserSet->fFlag.fDefaultStyleSheet = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorAppCodeName
		&& !inout_browserSet->fPref.fNavigatorAppCodeName)
	{
		inout_browserSet->fFlag.fNavigatorAppCodeName = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorAppMinorVersion
		&& !inout_browserSet->fPref.fNavigatorAppMinorVersion)
	{
		inout_browserSet->fFlag.fNavigatorAppMinorVersion = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorAppName
		&& !inout_browserSet->fPref.fNavigatorAppName)
	{
		inout_browserSet->fFlag.fNavigatorAppName = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorAppVersion
		&& !inout_browserSet->fPref.fNavigatorAppVersion)
	{
		inout_browserSet->fFlag.fNavigatorAppVersion = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorBrowserLanguage
		&& !inout_browserSet->fPref.fNavigatorBrowserLanguage)
	{
		inout_browserSet->fFlag.fNavigatorBrowserLanguage = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorCPUClass
		&& !inout_browserSet->fPref.fNavigatorCPUClass)
	{
		inout_browserSet->fFlag.fNavigatorCPUClass = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorLanguage
		&& !inout_browserSet->fPref.fNavigatorLanguage)
	{
		inout_browserSet->fFlag.fNavigatorLanguage = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorOSCPU
		&& !inout_browserSet->fPref.fNavigatorOSCPU)
	{
		inout_browserSet->fFlag.fNavigatorOSCPU = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorPlatform
		&& !inout_browserSet->fPref.fNavigatorPlatform)
	{
		inout_browserSet->fFlag.fNavigatorPlatform = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorProduct
		&& !inout_browserSet->fPref.fNavigatorProduct)
	{
		inout_browserSet->fFlag.fNavigatorProduct = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorProductSub
		&& !inout_browserSet->fPref.fNavigatorProductSub)
	{
		inout_browserSet->fFlag.fNavigatorProductSub = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorSystemLanguage
		&& !inout_browserSet->fPref.fNavigatorSystemLanguage)
	{
		inout_browserSet->fFlag.fNavigatorSystemLanguage = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorUserAgent
		&& !inout_browserSet->fPref.fNavigatorUserAgent)
	{
		inout_browserSet->fFlag.fNavigatorUserAgent = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorUserLanguage
		&& !inout_browserSet->fPref.fNavigatorUserLanguage)
	{
		inout_browserSet->fFlag.fNavigatorUserLanguage = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorVendor
		&& !inout_browserSet->fPref.fNavigatorVendor)
	{
		inout_browserSet->fFlag.fNavigatorVendor = 0;
	}
	if (inout_browserSet->fFlag.fNavigatorVendorSub
		&& !inout_browserSet->fPref.fNavigatorVendorSub)
	{
		inout_browserSet->fFlag.fNavigatorVendorSub = 0;
	}
	if (inout_browserSet->fFlag.fNoProxyHosts
		&& !inout_browserSet->fPref.fNoProxyHosts)
	{
		inout_browserSet->fFlag.fNoProxyHosts = 0;
	}
	if (inout_browserSet->fFlag.fProxyHost
		&& !inout_browserSet->fPref.fProxyHost)
	{
		inout_browserSet->fFlag.fProxyHost = 0;
	}
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	if (inout_browserSet->fFlag.fUserScriptURL
		&& !inout_browserSet->fPref.fUserScriptURL)
	{
		inout_browserSet->fFlag.fUserScriptURL= 0;
	}
#endif
	if (inout_browserSet->fFlag.fStartPage
		&& !inout_browserSet->fPref.fStartPage)
	{
		inout_browserSet->fFlag.fStartPage = 0;
	}
	if (inout_browserSet->fFlag.fUserStyleSheet
		&& !inout_browserSet->fPref.fUserStyleSheet)
	{
		inout_browserSet->fFlag.fUserStyleSheet = 0;
	}
	if (inout_EBLSet->fFlag.fBookmarkPath
		&& !inout_EBLSet->fPref.fBookmarkPath)
	{
		inout_EBLSet->fFlag.fBookmarkPath = 0;
	}
	if (inout_EBLSet->fFlag.fCookiePath
		&& !inout_EBLSet->fPref.fCookiePath)
	{
		inout_EBLSet->fFlag.fCookiePath = 0;
	}
	if (inout_EBLSet->fFlag.fWebDataPath
		&& !inout_EBLSet->fPref.fWebDataPath)
	{
		inout_EBLSet->fFlag.fWebDataPath = 0;
	}
	if (inout_EBLSet->fFlag.fAuthDataPath
		&& !inout_EBLSet->fPref.fAuthDataPath)
	{
		inout_EBLSet->fFlag.fAuthDataPath = 0;
	}
	if (inout_EBLSet->fFlag.fVisitDataPath
		&& !inout_EBLSet->fPref.fVisitDataPath)
	{
		inout_EBLSet->fFlag.fVisitDataPath = 0;
	}
	if (inout_EBLSet->fFlag.fSourceViewerCmdLine
		&& !inout_EBLSet->fPref.fSourceViewerCmdLine)
	{
		inout_EBLSet->fFlag.fSourceViewerCmdLine = 0;
	}

	if (inout_EBLSet->fFlag.fSwiftNaviStartMovePixel
		&& !inout_EBLSet->fPref.fSwiftNaviStartMovePixel)
	{
		inout_EBLSet->fFlag.fSwiftNaviStartMovePixel = 0;
	}
	if (inout_EBLSet->fFlag.fSwiftNaviAccelerateLimit
		&& !inout_EBLSet->fPref.fSwiftNaviAccelerateLimit)
	{
		inout_EBLSet->fFlag.fSwiftNaviAccelerateLimit = 0;
	}
	if (inout_EBLSet->fFlag.fSwiftNaviFriction
		&& !inout_EBLSet->fPref.fSwiftNaviFriction)
	{
		inout_EBLSet->fFlag.fSwiftNaviFriction = 0;
	}
	if (inout_EBLSet->fFlag.fSwiftNaviProcessCycle
		&& !inout_EBLSet->fPref.fSwiftNaviProcessCycle)
	{
		inout_EBLSet->fFlag.fSwiftNaviProcessCycle = 0;
	}
	if (inout_EBLSet->fFlag.fSwiftNaviFirstVelocity
		&& !inout_EBLSet->fPref.fSwiftNaviFirstVelocity)
	{
		inout_EBLSet->fFlag.fSwiftNaviFirstVelocity = 0;
	}
	if (inout_EBLSet->fFlag.fSmartNaviStartTime
		&& !inout_EBLSet->fPref.fSmartNaviStartTime)
	{
		inout_EBLSet->fFlag.fSmartNaviStartTime = 0;
	}
	if (inout_EBLSet->fFlag.fScriptInhibitExecute
		&& !inout_EBLSet->fPref.fScriptInhibitExecute)
	{
		inout_EBLSet->fFlag.fScriptInhibitExecute = 0;
	}
	if (inout_EBLSet->fFlag.fScriptInhibitSrc
		&& !inout_EBLSet->fPref.fScriptInhibitSrc)
	{
		inout_EBLSet->fFlag.fScriptInhibitSrc = 0;
	}
#ifdef BROWSERLIB_NETTV_BILD
	if (inout_browserSet->fFlag.fCustomHttp
		&& !inout_browserSet->fPref.fCustomHttp)
	{
		inout_browserSet->fFlag.fCustomHttp= 0;
	}
#endif
	if (inout_EBLSet->fFlag.fCustomValueChar0
		&& !inout_EBLSet->fPref.fCustomValueChar0)
	{
		inout_EBLSet->fFlag.fCustomValueChar0 = 0;
	}
	if (inout_EBLSet->fFlag.fCustomValueChar1
		&& !inout_EBLSet->fPref.fCustomValueChar1)
	{
		inout_EBLSet->fFlag.fCustomValueChar1 = 0;
	}
	if (inout_EBLSet->fFlag.fCustomValueChar2
		&& !inout_EBLSet->fPref.fCustomValueChar2)
	{
		inout_EBLSet->fFlag.fCustomValueChar2 = 0;
	}
	if (inout_EBLSet->fFlag.fCustomValueChar3
		&& !inout_EBLSet->fPref.fCustomValueChar3)
	{
		inout_EBLSet->fFlag.fCustomValueChar3 = 0;
	}
	if (inout_EBLSet->fFlag.fCustomValueChar4
		&& !inout_EBLSet->fPref.fCustomValueChar4)
	{
		inout_EBLSet->fFlag.fCustomValueChar4 = 0;
	}

	if (noanyinibile)
	{
		/*create only backup file, ebl.ini will be created by finalizing*/
		if ( EBL_writeIniFile(self, &iself->browserLib->fBrowser->fPref,
							EBLSettings, inibak) == SLIM_E_OK)
		{
			ini_state     = EBL_MSG_CREATE_BAK;
		}
		else
			ini_state     = EBL_MSG_CREATE_BAK | EBL_ERR_INI;
		

	}
	iself->fIniState = ini_state;
	slim_handle_unlock(self);
	slim_memory_free(inibak);
	return 	ret;
}



#ifdef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST

void EBL_addExcludedExtension(hEBL self,slim_char *in_url_string)
{
	sEBL * iself;
	TString	url= String_NewCS(in_url_string);
	iself = slim_handle_lock(self);
	
	TSpecList_Append(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList,&url);
	
	slim_handle_unlock(self);


}

void EBL_removeAllExcludedExtensions(hEBL self)
{

	sEBL * iself;
	slim_pix pix;
	TString url;
	iself = slim_handle_lock(self);
	while (TSpecList_IsEmpty(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList) == slim_false)
	{
		pix = TSpecList_First(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList);
		if (pix)
		{
			TSpecList_GetItem(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList, pix, &url);
			TString_Delete(url);
			TSpecList_Remove(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList, pix);
			pix=0;
		}
	}
	slim_handle_unlock(self);

}
#endif /*SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/

#ifdef STB_PATCHES_SOP_WHITE_LIST

void EBL_addWhiteFile(hEBL self,slim_char *in_url_string)
{
	
	sEBL * iself;
	TURLString url;

	url=URLString_NewCS(in_url_string);
	iself = slim_handle_lock(self);
	
	EBLList_append(&iself->fEBLWhiteFilesPagesList,&url);
	
	slim_handle_unlock(self);
}

slim_int EBL_whiteFilesListLenght(hEBL self)
{
	
	sEBL * iself;
	slim_int lenght;
	iself = slim_handle_lock(self);
	
	
	lenght=EBLList_length(&iself->fEBLWhiteFilesPagesList);
	
	slim_handle_unlock(self);
	return lenght;
}

void EBL_deleteWhiteFile(hEBL self,slim_char *in_url_string)
{
	
	sEBL * iself;
	TURLString url;
	slim_char* url_string;
	slim_pix pix;
	iself = slim_handle_lock(self);
	pix= EBLList_first(&iself->fEBLWhiteFilesPagesList);
	while(pix){
			EBLList_getItem(&iself->fEBLWhiteFilesPagesList, pix, &url);
			url_string=TURLString_Lock(url);
			TURLString_Unlock(url);
			if(slim_strcmp(in_url_string,url_string)==0){
				TURLString_Delete(url);
				EBLList_remove(&iself->fEBLWhiteFilesPagesList,pix);
				pix=0;
				return;
			}
			pix=EBL_getNextWhiteFilePix(self,pix);
	}
	slim_handle_unlock(self);
}
slim_pix EBL_getFirstWhiteFilePix(hEBL self)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_first(&iself->fEBLWhiteFilesPagesList);
	
	slim_handle_unlock(self);
	return out_pix;

}
slim_pix EBL_getLastWhiteFilePix(hEBL self)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_last(&iself->fEBLWhiteFilesPagesList);
	
	slim_handle_unlock(self);
	return out_pix;
	
}
slim_pix EBL_getNextWhiteFilePix(hEBL self,slim_pix in_pix)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_next(&iself->fEBLWhiteFilesPagesList,in_pix);
	slim_handle_unlock(self);
	return out_pix;

}
slim_char* EBL_getWhiteFile(hEBL self,slim_pix in_pix)
{
	
	sEBL * iself;
	TURLString url;
	slim_char *file;

	iself = slim_handle_lock(self);
	EBLList_getItem(&iself->fEBLWhiteFilesPagesList, in_pix, &url);
	file=TURLString_Lock(url);
	TURLString_Unlock(url);
	slim_handle_unlock(self);
	return file;
}
void EBL_removeAllWhiteList(hEBL self)
{
	sEBL * iself;
	slim_pix pix;
	TURLString url;
	iself = slim_handle_lock(self);
	while (EBLList_isEmpty(&iself->fEBLWhiteFilesPagesList) == slim_false)
	{
		pix = EBLList_first(&iself->fEBLWhiteFilesPagesList);
		if (pix)
		{
			EBLList_getItem(&iself->fEBLWhiteFilesPagesList, pix, &url);
			TURLString_Delete(url);
			EBLList_remove(&iself->fEBLWhiteFilesPagesList, pix);
			pix=0;
		}
	}

}
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST

void EBL_enableBlackList(hEBL self,slim_bool in_enable)
{
	
	sEBL * iself;
	iself = slim_handle_lock(self);
	iself->fBlackListEnabled=in_enable;
	slim_handle_unlock(self);
}

slim_bool EBL_isBlackListEnabled(hEBL self)
{
	
	sEBL * iself;
	slim_bool ret;

	iself = slim_handle_lock(self);
	ret=iself->fBlackListEnabled;
	slim_handle_unlock(self);

	return ret;
}


void EBL_addBlackFile(hEBL self,slim_char *in_url_string)
{
	
	sEBL * iself;
	TURLString url;

	url=URLString_NewCS(in_url_string);
	iself = slim_handle_lock(self);
	
	EBLList_append(&iself->fEBLBlackFilesPagesList,&url);
	
	slim_handle_unlock(self);
}

slim_int EBL_blackFilesListLenght(hEBL self)
{
	
	sEBL * iself;
	slim_int lenght;
	iself = slim_handle_lock(self);
	
	
	lenght=EBLList_length(&iself->fEBLBlackFilesPagesList);
	
	slim_handle_unlock(self);
	return lenght;
}

void EBL_deleteBlackFile(hEBL self,slim_char *in_url_string)
{
	
	sEBL * iself;
	TURLString url;
	slim_char* url_string;
	slim_pix pix;
	iself = slim_handle_lock(self);
	pix= EBLList_first(&iself->fEBLBlackFilesPagesList);
	while(pix){
			EBLList_getItem(&iself->fEBLBlackFilesPagesList, pix, &url);
			url_string=TURLString_Lock(url);
			TURLString_Unlock(url);
			if(slim_strcmp(in_url_string,url_string)==0){
				TURLString_Delete(url);
				EBLList_remove(&iself->fEBLBlackFilesPagesList,pix);
				pix=0;
				return;
			}
			pix=EBL_getNextBlackFilePix(self,pix);
	}
	slim_handle_unlock(self);
}
slim_pix EBL_getFirstBlackFilePix(hEBL self)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_first(&iself->fEBLBlackFilesPagesList);
	
	slim_handle_unlock(self);
	return out_pix;

}
slim_pix EBL_getLastBlackFilePix(hEBL self)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_last(&iself->fEBLBlackFilesPagesList);
	
	slim_handle_unlock(self);
	return out_pix;
	
}
slim_pix EBL_getNextBlackFilePix(hEBL self,slim_pix in_pix)
{
	sEBL * iself;
	slim_pix out_pix;
	iself = slim_handle_lock(self);
	out_pix= EBLList_next(&iself->fEBLBlackFilesPagesList,in_pix);
	slim_handle_unlock(self);
	return out_pix;

}
slim_char* EBL_getBlackFile(hEBL self,slim_pix in_pix)
{
	
	sEBL * iself;
	TURLString url;
	slim_char *file;

	iself = slim_handle_lock(self);
	EBLList_getItem(&iself->fEBLBlackFilesPagesList, in_pix, &url);
	file=TURLString_Lock(url);
	TURLString_Unlock(url);
	slim_handle_unlock(self);
	return file;
}
void EBL_removeAllBlackList(hEBL self)
{
	sEBL * iself;
	slim_pix pix;
	TURLString url;
	iself = slim_handle_lock(self);
	while (EBLList_isEmpty(&iself->fEBLBlackFilesPagesList) == slim_false)
	{
		pix = EBLList_first(&iself->fEBLBlackFilesPagesList);
		if (pix)
		{
			EBLList_getItem(&iself->fEBLBlackFilesPagesList, pix, &url);
			TURLString_Delete(url);
			EBLList_remove(&iself->fEBLBlackFilesPagesList, pix);
			pix=0;
		}
	}

}
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
void EBL_UpdateHistoryBlacklistMask(hEBL self){
    sEBL     *iself = slim_handle_lock(self);

    iself->browserLib->fBrowser->fDisableHistoryBlackList=slim_true;
    iself->fErrorPage=slim_true;

    slim_handle_unlock(iself);
}
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/

slim_int EBL_writeIniFile(hEBL self,
							   TBrowserPref *browserPref,
							   sEBLPref *EBLPref,
							   slim_char *in_path)
{
	slim_int	ret = SLIM_E_OK;
	slim_int	iPartWritten = 0;
	slim_int	filehandle = -1;
	sEBL	*iself;
	slim_char	*linefeed;

	iself = slim_handle_lock(self);
	linefeed = iself->envSettings.platformLinefeed;
	slim_handle_unlock(self);

	if (in_path)
	{
		filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_READ);
		if (filehandle == -1)
		{
			/* first time ebl.ini does not exist*/
			iself->fIniState = EBL_MSG_CREATE_INI;
		}
		slimFileClosePeer(filehandle);
		filehandle = -1;
		
		filehandle = slimFileOpenPeer(in_path, SLIM_STREAM_WRITE |
											   SLIM_STREAM_CREATE |
											   SLIM_STREAM_TRUNCATE);
		if (filehandle != -1)
		{
			/* Browser Core Settings */
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAccesskeyFocusOnlySubmitReset, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAllowHTTPandHTTPS, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAnimateImage, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAnimationImageMaxLoops, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAutoLoadImageBound, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fAutoSetFocus, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlinkLimitTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlinkOffPeriod, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlinkOnPeriod, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlockHeightPolicy, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlockquoteMargin_bottom, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlockquoteMargin_left, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlockquoteMargin_right, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fBlockquoteMargin_top, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCSSDisables, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCSSMediaTypes, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCacheExpirePeriod, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCacheMode, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCacheProtectInMemoryCrisis, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCanvasMarginHeight, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCanvasMarginWidth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fContentParserMaxStayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fContentPersistentMaxStayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCookieMode, linefeed);
#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCookieAllowProtocols, linefeed);
#endif /* STB_PATCHES_COOKIE_ALLOW_PROTOCOLS*/
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fCookieListLength, linefeed);
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDNSMaxCacheEntries, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDNSMaxRetry, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDNSPort, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fDNSPrimary, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDNSRetryInterval, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fDNSSecondary, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDOMSettings, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDaysToExpireVisits, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fDefaultStyleSheet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDeleteImageBound, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDisableFilep, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDisplayCompact, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDisplayTable, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDocTypeMode, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fDragThreshold, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEditorDrawDelayPeriod, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEditorMaxStayTimeBG, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEditorMaxStayTimeFG, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableBlink, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableCanvasElement, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableClientPull, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableCursor, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableEmbed, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableFrameSet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableIECompatDOM, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableIFrame, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableImageDefaultAlt, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableMarquee, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableTabIndex, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fEnableUserScript, linefeed);
#ifdef SLIM_CONFIG_USE_USERSCRIPT
			EBL_WRITE_INI_FILE_STRING(filehandle,  fUserScriptURL, linefeed);
#endif
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFilepCharSet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFitIntoPane, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineWidth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineWidthForControl, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineWidthForIFrame, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineWidthForPlugin, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFrameSetThumbnail, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPConnectTimeout, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPKeepAliveTimeout, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPMaxPipelineRequests, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPMaxStreams, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPPort, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPReqTimeout, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPRspTimeout, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHTTPSPort, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fI18NArchLangSet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fI18NAutoDetectLangSet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fI18NRequestedCharSet, linefeed);
#ifdef STB_PATCHES_IGNORE_SOP
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fIgnoreSameOriginPolicy, linefeed);
#endif
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageDecodeMaxStayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageDisables, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageMag, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageRectAlt, linefeed);
#ifdef STB_PATCHES_118
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageRectFrame, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageDisplayLoadingIcon, linefeed);
#endif /* STB_PATCHES_118 */
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fImageResizeAlgorithm, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fIncrementalReflow, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fJavaScriptAdjustTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fJavaScriptSettings, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fKeepResizedImage, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fKinsoku, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL1ContentSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL1Entries, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL1TotalSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL2ContentSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL2Entries, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fL2TotalSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fLineHeightPolicy, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fListMarkerPadding, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fLoadPageAsIs, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMag, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxActiveDecoders, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxCookiesPerDomain, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxHistories, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxImageDelayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxImageHeight, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxImageWidth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxLenPerCookie, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxPageAuth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxPixelsPerDecodedPixelMap, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxPixelsPerImage, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxProxyAuth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxRedirect, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxRequestBody, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxRequestHeader, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxStreams, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxTotalContentsSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxTotalCookies, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxTotalCookiesLen, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMaxVisits, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMinImageDelayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMinSleepTimeInNetworking, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMobileLinkDiscovery, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fMultipleSelectDefaultSize, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorAppCodeName, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorAppMinorVersion, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorAppName, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorAppVersion, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorBrowserLanguage, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorCPUClass, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorLanguage, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorOSCPU, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fNavigatorOnLine, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorPlatform, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorProduct, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorProductSub, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorSystemLanguage, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorUserAgent, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorUserLanguage, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorVendor, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNavigatorVendorSub, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fNoProxyHosts, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fNotifyFrameSetState, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fNotifyInclError, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fNotifyStreamState, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fPDConfig, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fPageMakerMaxStayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fPixelMapProtectInMemoryCrisis, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fPriorityOverMetaHTTPEquiv_cache_control, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fPriorityOverMetaHTTPEquiv_refresh, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fProgressiveOnlyDisplayed, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fProxyHTTPPort, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fProxyHTTPSPort, linefeed);
			EBL_WRITE_INI_FILE_FIXEDSTRING(filehandle, fProxyHost, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fQueryRequestInclMask, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fQueryStartScript, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fRememberFormValue, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fRunJavaScript, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSSLVersion, linefeed);
			/*EBL_WRITE_INI_FILE_INTEGER(filehandle, fScriptDisables, linefeed);*/
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fScriptMaxStayTime, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fScriptTimeout, linefeed);
#ifndef SLIM_CONFIG_LOOM
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fJSGCDelayPeriodOnProg, linefeed);
#else
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fJSGCHeartBeatPeriod, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fJSGCHeadroom, linefeed);
#endif
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSendCookie, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSendProxyKeepAlive, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSendReferer, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSimpleImagePlaceHolder, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSingleSelectDefaultSize, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fSplitBltThreshold, linefeed);
			EBL_WRITE_INI_FILE_URLSTRING(filehandle, fStartPage, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTabOrder, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTabWidth, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTableLayout, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTextMag, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTextareaCols, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fTextareaRows, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fUTF8EncodedURL, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fUseHTTP11OverProxy, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fUseHTTP11PipeLine, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fUseIDN, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fUseProxy, linefeed);
			EBL_WRITE_INI_FILE_STRING(filehandle, fUserStyleSheet, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWaitDecodeImage, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWaitStartMarquee, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWapMarqueeSpeedFast, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWapMarqueeSpeedNormal, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWapMarqueeSpeedSlow, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWindowInherits, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWindowInheritsX, linefeed);
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fWordWrap, linefeed);
#ifdef STB_PATCHES_111
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineInside, linefeed);
#endif
#ifdef STB_PATCHES_112
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fFocusOutlineCSSOverwrite, linefeed);
#endif
#ifdef STB_PATCHES_169
			EBL_WRITE_INI_FILE_INTEGER(filehandle, fHighlightLinkFocused, linefeed);
#endif
			/* Write EBL Settings */
#ifdef EBL_USE_SETTINGS_MANAGER
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fHeapSize, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fWirelessProfile, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fWrapMode, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fRapidRendering, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fDefaultBrowsingMode, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fBlockPopup, linefeed);
#if defined (ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE)
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fActiveMemoryHandler, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fMemoryHandlerInfo, linefeed);
#endif
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fPanZoomMode, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fEnableRedirectDialog, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fDefaultPanelWidth, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fDefaultPanelHeight, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fScrollbarSize, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fInsideScrolbarsize, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fMaxNumberCategories, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fMaxNumberBookmarks, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fBookmarkPath, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCookiePath, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fWebDataPath, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fAuthDataPath, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fEnableAutoSaveVisitList, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fVisitDataPath, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fSourceViewerCmdLine, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSwiftNaviStartMovePixel, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSwiftNaviAccelerateLimit, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSwiftNaviFriction, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSwiftNaviProcessCycle, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSwiftNaviFirstVelocity, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fSmartNaviStartTime, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fScriptInhibitExecute, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fScriptInhibitSrc, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fPanelMoveStep, linefeed);
#ifdef BROWSERLIB_NETTV_BILD
			EBL_WRITE_INI_FILE_URLSTRING(filehandle, fCustomHttp, linefeed);
#endif
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt1, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt2, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt3, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt4, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt5, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt6, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt7, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt8, linefeed);
			EBL_WRITE_EBL_INI_FILE_INTEGER(filehandle, fCustomValueInt9, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCustomValueChar0, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCustomValueChar1, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCustomValueChar2, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCustomValueChar3, linefeed);
			EBL_WRITE_EBL_INI_FILE_STRING(filehandle, fCustomValueChar4, linefeed);
#endif

			/* An error occured... may be disc is full */
			if (iPartWritten < 0)
			{
				ret = SLIM_E_GENERIC;
			}
			slimFileClosePeer(filehandle);
		}
		else
		{
			ret = SLIM_E_GENERIC;
		}
	}

	return ret;
}

void EBLList_initialize(EBLList* self, slim_int in_itemsize)
{
	TSpecList_Initialize((TSpecList*) self, in_itemsize);
}

void EBLList_finalize(EBLList* self)
{
	TSpecList_Finalize((TSpecList*) self);
}

void EBLList_remove(EBLList* self, slim_pix pix)
{
	TSpecList_Remove(self,pix);
}

/* bookmark use remove history use TBrowserVisit_RemovePix TODO conbind the both */
void EBLList_removeHistoryItem(TBrowserVisit* self, slim_pix pix)
{
	TBrowserVisit_RemovePix(self, pix);	
}

slim_pix EBLList_first(EBLList* self)
{
	return TSpecList_First((TSpecList*) self);
}

slim_pix EBLList_last(EBLList* self)
{
	return TSpecList_Last((TSpecList*) self);
}

void EBLList_getItem(EBLList* self, slim_pix pix, void* p)
{
	TSpecList_GetItem((TSpecList*)self,pix,p);
}

slim_pix EBLList_nth(EBLList* self, slim_int n)
{
	return TSpecList_Nth((TSpecList*)self,n);
}

slim_pix EBLList_next(EBLList* self, slim_pix pix)
{
	return TSpecList_Next((TSpecList*)self,pix);
}

slim_pix EBLList_prev(EBLList* self, slim_pix pix)
{
	return TSpecList_Prev((TSpecList*)self,pix);
}

slim_int EBLList_order(EBLList* self, slim_pix pix)
{
	return TSpecList_Order((TSpecList*)self,pix);
}

slim_bool EBLList_isEmpty(EBLList* self)
{
	return TSpecList_IsEmpty((TSpecList*)self);
}

slim_pix EBLList_append(EBLList* self, void* item)
{
	return TSpecList_Append((TSpecList*)self, item);
}

slim_pix EBLList_prepend(EBLList* self, void* item)
{
	return TSpecList_Prepend((TSpecList*)self, item);
}

slim_int EBLList_length(EBLList* self)
{
	return TSpecList_Length((TSpecList*)self);
}

void EBLList_chainFirst(EBLList* self, slim_pix item)
{
	TSpecList_ChainFirst((TSpecList*)self, item);
}

slim_pix EBLList_findItem(EBLList* self, slim_pix in_id, TBrowserVisitEntry* out_entry)
{
	slim_pix			curpix	= slim_nil;

	curpix = EBLList_first(self);
	if (curpix != in_id)
	{
		do{
			curpix = EBLList_next(self, curpix);	
			if (in_id == curpix)
			{
				break;
			}
		}while(curpix != in_id && curpix != slim_nil);
	}
	return curpix;
}

void EBLList_removeAll(TBrowserVisit* self)
{
	slim_pix curpix	= EBLList_first(&self->fList);
	while (TSpecList_Length(&self->fList) > 0)
	{	
		EBLList_removeHistoryItem(self, curpix);
		curpix = EBLList_first(&self->fList);
	}
}

slim_int EBL_GetIniState(hEBL self)
{
	slim_int ret	= -1;
	sEBL     *iself = slim_handle_lock(self);
	ret = iself->fIniState;
	slim_handle_unlock(self);
	return 	ret;
}


void EBL_setBrowserOnOfflineMode(hEBL in_ebl, slim_bool in_isOffline)
{
	TBrowserPrefSet		set;
	sEBL				*iself = slim_nil;
	
	iself = (sEBL *) slim_handle_lock(in_ebl);
	if (in_isOffline)
	{
		/* save last fCacheMode */
		TBrowserPref	pref;		
		EBL_getSettingsSnapshot(in_ebl, &pref, slim_nil);
		iself->fOnlineCacheMode = pref.fCacheMode;
	}
	
	EBL_initializeBrowserPrefSet(&set, 0);
	TBrowserPrefSet_Set(&set, fNavigatorOnLine, !in_isOffline);
	if (in_isOffline)
	{
		TBrowserPrefSet_Set(&set, fCacheMode, SLIM_CONTENT_CACHE_CACHEONLY);
	}
	else
	{
		/* restore last cache mode */
		TBrowserPrefSet_Set(&set, fCacheMode, iself->fOnlineCacheMode);
	}
	
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(in_ebl, &set, slim_nil, 0);
#else
	EBL_activatePrefSets(in_ebl, &set, slim_nil);
#endif
	EBL_finalizeBrowserPrefSet(&set);
	slim_handle_unlock(in_ebl);
}


void EBL_setBrowserMemoryCrisisMode(hEBL in_ebl)
{
	sEBLPrefSet			eblset;
	TBrowserPrefSet		set;

	EBL_initializeEBLPrefSet(&eblset, slim_false);
	EBL_initializeBrowserPrefSet(&set, slim_false);
	EBL_setBrowserPrefSet(&set, fMaxActiveDecoders, 1);
	EBL_setBrowserPrefSet(&set, fAutoLoadImageBound, -1);
	EBL_setBrowserPrefSet(&set, fPixelMapProtectInMemoryCrisis, 0);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(in_ebl, &set, &eblset, slim_nil);
#else
	EBL_activatePrefSets(in_ebl, &set, &eblset);
#endif
	EBL_finalizeBrowserPrefSet(&set);
	EBL_finalizeEBLPrefSet(&eblset);
}

#define TWnd_Locate(self) ((iTWnd *)slim_handle_locate(self))
#define TWnd_Unlocate(self) (slim_handle_unlocate(self))
void EBL_getDesktopRect(hEBL self, TRect* out_rect)
{
	TWnd desktop = slim_nil;
	sEBL* iself = slim_nil;
	iTWnd* idesktop = slim_nil;

	iself = slim_handle_lock(self);
	slim_handle_unlock(self);
	desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	idesktop = TWnd_Locate(desktop);
	TWnd_Unlocate(desktop);
	*out_rect = idesktop->fBoundRect;
}

