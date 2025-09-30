/*
	slim_browser_pref0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/www/pref0.h>

#include <slim/libwww.h>

void
TBrowserPref_Set(TBrowserPref *self, TBrowserPrefSet *in_set)
{
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAccesskeyFocusOnlySubmitReset);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAllowHTTPandHTTPS);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAnimateImage);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAnimationImageMaxLoops);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAutoLoadImageBound);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fAutoSetFocus);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlinkLimitTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlinkOffPeriod);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlinkOnPeriod);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlockHeightPolicy);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlockquoteMargin_bottom);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlockquoteMargin_left);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlockquoteMargin_right);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fBlockquoteMargin_top);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCSSDisables);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCSSMediaTypes);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCacheExpirePeriod);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCacheMode);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCacheProtectInMemoryCrisis);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCanvasMarginHeight);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCanvasMarginWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fContentParserMaxStayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fContentPersistentMaxStayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCookieMode);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDNSMaxCacheEntries);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDNSMaxRetry);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDNSPort);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fDNSPrimary);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDNSRetryInterval);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fDNSSecondary);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDOMSettings);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDaysToExpireVisits);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fDefaultStyleSheet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDeleteImageBound);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDisableFilep);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDisplayCompact);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDisplayTable);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDocTypeMode);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fDragThreshold);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEditorDrawDelayPeriod);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEditorMaxStayTimeBG);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEditorMaxStayTimeFG);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableBlink);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableCanvasElement);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableClientPull);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableCursor);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableEmbed);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableFrameSet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableIECompatDOM);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableIFrame);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableImageDefaultAlt);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableMarquee);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableTabIndex);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fEnableUserScript);
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fUserScriptURL);
#endif
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFilepCharSet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFitIntoPane);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineWidthForControl);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineWidthForIFrame);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineWidthForPlugin);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFrameSetThumbnail);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPConnectTimeout);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPKeepAliveTimeout);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPMaxPipelineRequests);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPMaxStreams);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPPort);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPReqTimeout);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPRspTimeout);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHTTPSPort);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fI18NArchLangSet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fI18NAutoDetectLangSet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fI18NRequestedCharSet);
#ifdef STB_PATCHES_IGNORE_SOP
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fIgnoreSameOriginPolicy);
#endif
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageDecodeMaxStayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageDisables);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageMag);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageRectAlt);
#ifdef STB_PATCHES_118
                SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageRectFrame);
                SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageDisplayLoadingIcon);
#endif /* STB_PATCHES_118 */
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fImageResizeAlgorithm);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fIncrementalReflow);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fJavaScriptAdjustTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fJavaScriptSettings);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fKeepResizedImage);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fKinsoku);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL1ContentSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL1Entries);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL1TotalSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL2ContentSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL2Entries);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fL2TotalSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fLineHeightPolicy);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fListMarkerPadding);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fLoadPageAsIs);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMag);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxActiveDecoders);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxCookiesPerDomain);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxHistories);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxImageDelayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxImageHeight);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxImageWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxLenPerCookie);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxPageAuth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxPixelsPerDecodedPixelMap);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxPixelsPerImage);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxProxyAuth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxRedirect);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxRequestBody);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxRequestHeader);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxStreams);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxTotalContentsSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxTotalCookies);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxTotalCookiesLen);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMaxVisits);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMinImageDelayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMinSleepTimeInNetworking);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMobileLinkDiscovery);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fMultipleSelectDefaultSize);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorAppCodeName);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorAppMinorVersion);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorAppName);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorAppVersion);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorBrowserLanguage);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorCPUClass);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorLanguage);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorOSCPU);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fNavigatorOnLine);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorPlatform);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorProduct);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorProductSub);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorSystemLanguage);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorUserAgent);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorUserLanguage);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorVendor);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNavigatorVendorSub);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fNoProxyHosts);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fNotifyFrameSetState);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fNotifyInclError);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fNotifyStreamState);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fPDConfig);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fPageMakerMaxStayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fPixelMapProtectInMemoryCrisis);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fPriorityOverMetaHTTPEquiv_cache_control);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fPriorityOverMetaHTTPEquiv_refresh);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fProgressiveOnlyDisplayed);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fProxyHTTPPort);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fProxyHTTPSPort);
	SLIM_PREF_TEST_AND_SET_FIXEDSTRING(self,in_set,fProxyHost);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fQueryRequestInclMask);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fQueryStartScript);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fRememberFormValue);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fRunJavaScript);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSSLVersion);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fScriptDisables);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fScriptMaxStayTime);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fScriptTimeout);
#ifdef SLIM_CONFIG_LOOM
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fJSGCHeartBeatPeriod);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fJSGCHeadroom);
#else
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fJSGCDelayPeriodOnProg);	
#endif
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSendCookie);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSendProxyKeepAlive);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSendReferer);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSimpleImagePlaceHolder);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSingleSelectDefaultSize);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fSplitBltThreshold);
	SLIM_PREF_TEST_AND_SET_URLSTRING(self,in_set,fStartPage);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTabOrder);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTabWidth);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTableLayout);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTextMag);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTextareaCols);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fTextareaRows);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fUTF8EncodedURL);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fUseHTTP11OverProxy);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fUseHTTP11PipeLine);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fUseIDN);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fUseProxy);
	SLIM_PREF_TEST_AND_SET_STRING(self,in_set,fUserStyleSheet);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWaitDecodeImage);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWaitStartMarquee);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWapMarqueeSpeedFast);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWapMarqueeSpeedNormal);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWapMarqueeSpeedSlow);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWindowInherits);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWindowInheritsX);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWindowProgressUnit);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fWordWrap);
#ifdef STB_PATCHES_111
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineInside);
#endif
#ifdef STB_PATCHES_112
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fFocusOutlineCSSOverwrite);
#endif
#ifdef STB_PATCHES_169
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fHighlightLinkFocused);
#endif
#ifdef BROWSERLIB_NETTV_BILD
	SLIM_PREF_TEST_AND_SET_URLSTRING(self,in_set,fCustomHttp);
#endif

#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCookieAllowProtocols);
#endif /* STB_PATCHES_COOKIE_ALLOW_PROTOCOLS*/
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fCookieListLength);
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING */

}

void
TBrowserPref_Initialize(TBrowserPref *self)
{
	slim_memset(self, 0, sizeof(TBrowserPref));
}

void
TBrowserPref_Finalize(TBrowserPref *self)
{
	if(self->fDNSPrimary){
		TString_Delete(self->fDNSPrimary);
	}
	if(self->fDNSSecondary){
		TString_Delete(self->fDNSSecondary);
	}
	if(self->fDefaultStyleSheet){
		TString_Delete(self->fDefaultStyleSheet);
	}
	if(self->fNavigatorAppCodeName){
		TString_Delete(self->fNavigatorAppCodeName);
	}
	if(self->fNavigatorAppMinorVersion){
		TString_Delete(self->fNavigatorAppMinorVersion);
	}
	if(self->fNavigatorAppName){
		TString_Delete(self->fNavigatorAppName);
	}
	if(self->fNavigatorAppVersion){
		TString_Delete(self->fNavigatorAppVersion);
	}
	if(self->fNavigatorBrowserLanguage){
		TString_Delete(self->fNavigatorBrowserLanguage);
	}
	if(self->fNavigatorCPUClass){
		TString_Delete(self->fNavigatorCPUClass);
	}
	if(self->fNavigatorLanguage){
		TString_Delete(self->fNavigatorLanguage);
	}
	if(self->fNavigatorOSCPU){
		TString_Delete(self->fNavigatorOSCPU);
	}
	if(self->fNavigatorPlatform){
		TString_Delete(self->fNavigatorPlatform);
	}
	if(self->fNavigatorProduct){
		TString_Delete(self->fNavigatorProduct);
	}
	if(self->fNavigatorProductSub){
		TString_Delete(self->fNavigatorProductSub);
	}
	if(self->fNavigatorSystemLanguage){
		TString_Delete(self->fNavigatorSystemLanguage);
	}
	if(self->fNavigatorUserAgent){
		TString_Delete(self->fNavigatorUserAgent);
	}
	if(self->fNavigatorUserLanguage){
		TString_Delete(self->fNavigatorUserLanguage);
	}
	if(self->fNavigatorVendor){
		TString_Delete(self->fNavigatorVendor);
	}
	if(self->fNavigatorVendorSub){
		TString_Delete(self->fNavigatorVendorSub);
	}
	if(self->fNoProxyHosts){
		TString_Delete(self->fNoProxyHosts);
	}
	if(self->fProxyHost){
		TFixedString_Delete(self->fProxyHost);
	}
	if(self->fStartPage){
		TURLString_Delete(self->fStartPage);
	}
	if(self->fUserStyleSheet){
		TString_Delete(self->fUserStyleSheet);
	}
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	if(self->fUserScriptURL) {
		TString_Delete(self->fUserScriptURL);
	}
#endif
#ifdef BROWSERLIB_NETTV_BILD
	if(self->fCustomHttp){
		TURLString_Delete(self->fCustomHttp);
	}
#endif
}

void
TBrowserPrefSet_SetDefaultValue(TBrowserPrefSet *self)
{
	TBrowserPrefSet_Set(self, fAccesskeyFocusOnlySubmitReset, slim_false);
	TBrowserPrefSet_Set(self, fAllowHTTPandHTTPS, slim_false);
	TBrowserPrefSet_Set(self, fAnimateImage, slim_true);
	TBrowserPrefSet_Set(self, fAnimationImageMaxLoops, -1);
	TBrowserPrefSet_Set(self, fAutoLoadImageBound, -1);
	TBrowserPrefSet_Set(self, fAutoSetFocus, slim_false);
	TBrowserPrefSet_Set(self, fBlinkLimitTime, -1);
	TBrowserPrefSet_Set(self, fBlinkOffPeriod, 800);
	TBrowserPrefSet_Set(self, fBlinkOnPeriod, 1500);
	TBrowserPrefSet_Set(self, fBlockHeightPolicy, SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL);
	TBrowserPrefSet_Set(self, fBlockquoteMargin_bottom, -1);
	TBrowserPrefSet_Set(self, fBlockquoteMargin_left, -1);
	TBrowserPrefSet_Set(self, fBlockquoteMargin_right, -1);
	TBrowserPrefSet_Set(self, fBlockquoteMargin_top, -1);
	TBrowserPrefSet_Set(self, fCSSDisables, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fCSSMediaTypes, SLIM_CSS_MT_SCREEN);
	TBrowserPrefSet_Set(self, fCacheExpirePeriod, -1);
	TBrowserPrefSet_Set(self, fCacheMode, SLIM_CONTENT_CACHE_NETFIRST_ONCE);
	TBrowserPrefSet_Set(self, fCacheProtectInMemoryCrisis, SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT);
	TBrowserPrefSet_Set(self, fCanvasMarginHeight, 15);
	TBrowserPrefSet_Set(self, fCanvasMarginWidth, 10);
	TBrowserPrefSet_Set(self, fContentParserMaxStayTime, 100);
	TBrowserPrefSet_Set(self, fContentPersistentMaxStayTime, 500);
	TBrowserPrefSet_Set(self, fCookieMode, SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET);
	TBrowserPrefSet_Set(self, fDNSMaxCacheEntries, SLIM_HTTP_STREAM_MAX_DNS_CACHE);
	TBrowserPrefSet_Set(self, fDNSMaxRetry, SLIM_DNS_MAX_RETRY);
	TBrowserPrefSet_Set(self, fDNSPort, SLIM_DNS_PORT);
	TBrowserPrefSet_Set(self, fDNSPrimary, slim_nil);
	TBrowserPrefSet_Set(self, fDNSRetryInterval, SLIM_DNS_RETRY_INTERVAL);
	TBrowserPrefSet_Set(self, fDNSSecondary, slim_nil);
	TBrowserPrefSet_Set(self, fDOMSettings, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fDaysToExpireVisits, -1);
	TBrowserPrefSet_Set(self, fDeleteImageBound, -1);
	TBrowserPrefSet_Set(self, fDisableFilep, slim_false);
	TBrowserPrefSet_Set(self, fDisplayCompact, slim_false);
	TBrowserPrefSet_Set(self, fDisplayTable, slim_true);
	TBrowserPrefSet_Set(self, fDocTypeMode, SLIM_PREF_DOCTYPEMODE_AUTO);
	TBrowserPrefSet_Set(self, fDragThreshold, 10);
	TBrowserPrefSet_Set(self, fEditorDrawDelayPeriod, 300);
	TBrowserPrefSet_Set(self, fEditorMaxStayTimeBG, 150);
	TBrowserPrefSet_Set(self, fEditorMaxStayTimeFG, 150);
	TBrowserPrefSet_Set(self, fEnableBlink, slim_true);
	TBrowserPrefSet_Set(self, fEnableCanvasElement, slim_false);
	TBrowserPrefSet_Set(self, fEnableClientPull, slim_true);
	TBrowserPrefSet_Set(self, fEnableCursor, slim_true);
	TBrowserPrefSet_Set(self, fEnableEmbed, slim_true);
	TBrowserPrefSet_Set(self, fEnableFrameSet, slim_true);
	TBrowserPrefSet_Set(self, fEnableIECompatDOM, slim_false);
	TBrowserPrefSet_Set(self, fEnableIFrame, slim_true);
	TBrowserPrefSet_Set(self, fEnableImageDefaultAlt, slim_true);
	TBrowserPrefSet_Set(self, fEnableMarquee, slim_true);
	TBrowserPrefSet_Set(self, fEnableTabIndex, slim_false);
	TBrowserPrefSet_Set(self, fEnableUserScript, slim_false);
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	TBrowserPrefSet_Set(self, fUserScriptURL, slim_nil);
#endif
	TBrowserPrefSet_Set(self, fFilepCharSet, SLIM_CHARSET_UNCERTAIN);
	TBrowserPrefSet_Set(self, fFitIntoPane, slim_false);
	TBrowserPrefSet_Set(self, fFocusOutlineWidth, 1);
	TBrowserPrefSet_Set(self, fFocusOutlineWidthForControl, 1);
	TBrowserPrefSet_Set(self, fFocusOutlineWidthForIFrame, 1);
	TBrowserPrefSet_Set(self, fFocusOutlineWidthForPlugin, 1);
	TBrowserPrefSet_Set(self, fFrameSetThumbnail, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fHTTPConnectTimeout, 20 * 1000);
	TBrowserPrefSet_Set(self, fHTTPKeepAliveTimeout, -1);
	TBrowserPrefSet_Set(self, fHTTPMaxPipelineRequests, SLIM_HTTP_STREAM_MAX_REFCOUNT);
	TBrowserPrefSet_Set(self, fHTTPMaxStreams, -1);
	TBrowserPrefSet_Set(self, fHTTPPort, 80);
	TBrowserPrefSet_Set(self, fHTTPReqTimeout, 20 * 1000);
	TBrowserPrefSet_Set(self, fHTTPRspTimeout, 20 * 1000);
	TBrowserPrefSet_Set(self, fHTTPSPort, 443);
	TBrowserPrefSet_Set(self, fI18NArchLangSet, SLIM_I18N_LANGSET_JAPANESE);
	TBrowserPrefSet_Set(self, fI18NAutoDetectLangSet, SLIM_I18N_LANGSET_JAPANESE);
	TBrowserPrefSet_Set(self, fI18NRequestedCharSet, SLIM_CHARSET_UNKNOWN);
#ifdef STB_PATCHES_IGNORE_SOP
	TBrowserPrefSet_Set(self, fIgnoreSameOriginPolicy, slim_false);
#endif
	TBrowserPrefSet_Set(self, fImageDecodeMaxStayTime, 150);
	TBrowserPrefSet_Set(self, fImageDisables, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fImageMag, SLIM_FIXED_POINT(1, 1));
	TBrowserPrefSet_Set(self, fImageRectAlt, slim_false);
#ifdef STB_PATCHES_118
                TBrowserPrefSet_Set(self, fImageRectFrame, slim_false);
                TBrowserPrefSet_Set(self, fImageDisplayLoadingIcon, slim_false);
#endif /* STB_PATCHES_118 */
	TBrowserPrefSet_Set(self, fImageResizeAlgorithm, SLIM_PREF_IMAGERESIZE_NEARESTNEIGHBORFIXEDPOINT);
	TBrowserPrefSet_Set(self, fIncrementalReflow, slim_false);
	TBrowserPrefSet_Set(self, fJavaScriptAdjustTime, slim_true);
	TBrowserPrefSet_Set(self, fJavaScriptSettings, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fKeepResizedImage, slim_false);
	TBrowserPrefSet_Set(self, fKinsoku, slim_true);
	TBrowserPrefSet_Set(self, fLineHeightPolicy, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
	TBrowserPrefSet_Set(self, fListMarkerPadding, 10);
	TBrowserPrefSet_Set(self, fLoadPageAsIs, slim_false);
	TBrowserPrefSet_Set(self, fMag, SLIM_FIXED_POINT(1, 1));
	TBrowserPrefSet_Set(self, fMaxActiveDecoders, 3);
	TBrowserPrefSet_Set(self, fMaxCookiesPerDomain, 20);
	TBrowserPrefSet_Set(self, fMaxHistories, SLIM_CONFIG_HISTORY_MAX_ENTRIES);
	TBrowserPrefSet_Set(self, fMaxImageDelayTime, -1);
	TBrowserPrefSet_Set(self, fMaxImageHeight, 0);
	TBrowserPrefSet_Set(self, fMaxImageWidth, 0);
	TBrowserPrefSet_Set(self, fMaxLenPerCookie, 4096);
	TBrowserPrefSet_Set(self, fMaxPageAuth, SLIM_CONFIG_CONTENT_MAXPAGEAUTH);
	TBrowserPrefSet_Set(self, fMaxPixelsPerDecodedPixelMap, -1);
	TBrowserPrefSet_Set(self, fMaxPixelsPerImage, -1);
	TBrowserPrefSet_Set(self, fMaxProxyAuth, SLIM_CONFIG_CONTENT_MAXPROXYAUTH);
	TBrowserPrefSet_Set(self, fMaxRedirect, SLIM_CONFIG_CONTENT_MAXREDIRECT);
	TBrowserPrefSet_Set(self, fMaxRequestBody, -1);
	TBrowserPrefSet_Set(self, fMaxRequestHeader, -1);
#ifdef STB_PATCHES_121
	TBrowserPrefSet_Set(self, fMaxStreams, SLIM_HTTP_STREAM_MAX_STREAMS);
#else
	TBrowserPrefSet_Set(self, fMaxStreams, 4);
#endif /* STB_PATCHES_121 */
	TBrowserPrefSet_Set(self, fMaxTotalContentsSize, -1);
	TBrowserPrefSet_Set(self, fMaxTotalCookies, 1000);
	TBrowserPrefSet_Set(self, fMaxTotalCookiesLen, -1);
	TBrowserPrefSet_Set(self, fMaxVisits, SLIM_CONFIG_VISIT_MAX_ENTRIES);
	TBrowserPrefSet_Set(self, fMinImageDelayTime, -1);
	TBrowserPrefSet_Set(self, fMinSleepTimeInNetworking, -1);
	TBrowserPrefSet_Set(self, fMobileLinkDiscovery, slim_false);
	TBrowserPrefSet_Set(self, fMultipleSelectDefaultSize, 4);
	TBrowserPrefSet_Set(self, fNavigatorOnLine, slim_true);
	TBrowserPrefSet_Set(self, fNoProxyHosts, slim_nil);
	TBrowserPrefSet_Set(self, fNotifyFrameSetState, slim_false);
	TBrowserPrefSet_Set(self, fNotifyInclError, slim_false);
	TBrowserPrefSet_Set(self, fNotifyStreamState, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fPDConfig, SLIM_EDITOR_FLAG_RESTRICT_FOCUSBLUR);
	TBrowserPrefSet_Set(self, fPageMakerMaxStayTime, 100);
	TBrowserPrefSet_Set(self, fPixelMapProtectInMemoryCrisis, slim_true);
	TBrowserPrefSet_Set(self, fPriorityOverMetaHTTPEquiv_cache_control, slim_false);
	TBrowserPrefSet_Set(self, fPriorityOverMetaHTTPEquiv_refresh, slim_false);
	TBrowserPrefSet_Set(self, fProgressiveOnlyDisplayed, slim_true);
	TBrowserPrefSet_Set(self, fProxyHTTPPort, 8080);
	TBrowserPrefSet_Set(self, fProxyHTTPSPort, 8080);
	TBrowserPrefSet_Set(self, fProxyHost, slim_nil);
	TBrowserPrefSet_Set(self, fQueryRequestInclMask, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fQueryStartScript, slim_false);
	TBrowserPrefSet_Set(self, fRememberFormValue, slim_true);
	TBrowserPrefSet_Set(self, fRunJavaScript, slim_false);
	TBrowserPrefSet_Set(self, fSSLVersion, SLIM_SSL_FLAG_CONN_V3TLS);
	TBrowserPrefSet_Set(self, fScriptDisables, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fScriptMaxStayTime, 200);
	TBrowserPrefSet_Set(self, fScriptTimeout, 20 * 1000);
#ifdef SLIM_CONFIG_LOOM
	TBrowserPrefSet_Set(self, fJSGCHeartBeatPeriod, -1);	
	TBrowserPrefSet_Set(self, fJSGCHeadroom, (8 * 1024 * 1024));
#else
	TBrowserPrefSet_Set(self, fJSGCDelayPeriodOnProg, 5000);	
#endif
	TBrowserPrefSet_Set(self, fSendCookie, slim_true);
	TBrowserPrefSet_Set(self, fSendProxyKeepAlive, slim_true);
	TBrowserPrefSet_Set(self, fSendReferer, slim_true);
	TBrowserPrefSet_Set(self, fSimpleImagePlaceHolder, slim_true);
	TBrowserPrefSet_Set(self, fSingleSelectDefaultSize, 1);
	TBrowserPrefSet_Set(self, fSplitBltThreshold, SLIM_INT_MAX);
	TBrowserPrefSet_Set(self, fStartPage, slim_nil);
	TBrowserPrefSet_Set(self, fTabOrder, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fTabWidth, 8);
	TBrowserPrefSet_Set(self, fTableLayout, SLIM_PREF_TABLELAYOUT_ORDINARY);
	TBrowserPrefSet_Set(self, fTextMag, SLIM_FIXED_POINT(1, 1));
	TBrowserPrefSet_Set(self, fTextareaCols, 20);
	TBrowserPrefSet_Set(self, fTextareaRows, 4);
	TBrowserPrefSet_Set(self, fUTF8EncodedURL, slim_false);
	TBrowserPrefSet_Set(self, fUseHTTP11OverProxy, slim_false);
	TBrowserPrefSet_Set(self, fUseHTTP11PipeLine, slim_false);
	TBrowserPrefSet_Set(self, fUseIDN, slim_false);
	TBrowserPrefSet_Set(self, fUseProxy, slim_false);
	TBrowserPrefSet_Set(self, fWaitDecodeImage, SLIM_PREF_WAITDECODEIMAGE_DELAYED);
	TBrowserPrefSet_Set(self, fWaitStartMarquee, slim_false);
	TBrowserPrefSet_Set(self, fWapMarqueeSpeedFast, 60);
	TBrowserPrefSet_Set(self, fWapMarqueeSpeedNormal, 82);
	TBrowserPrefSet_Set(self, fWapMarqueeSpeedSlow, 100);
	TBrowserPrefSet_Set(self, fWindowInherits, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fWindowInheritsX, SLIM_FLAG_NONE);
	TBrowserPrefSet_Set(self, fWindowProgressUnit, -1);
	TBrowserPrefSet_Set(self, fWordWrap, slim_true);
#ifdef BROWSERLIB_NETTV_BILD
	TBrowserPrefSet_Set(self, fCustomHttp, slim_nil);
#endif
}

SLIM_API void
TBrowserPrefSet_Initialize(TBrowserPrefSet *self, slim_bool in_default)
{
	TBrowserPref_Initialize(&self->fPref);
	slim_memset(&self->fFlag, in_default ? 1 : 0, sizeof(TBrowserPrefFlag));
}

SLIM_API void
TBrowserPrefSet_Finalize(TBrowserPrefSet *self)
{
	TBrowserPref_Finalize(&self->fPref);
}

