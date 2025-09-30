/*
	slim_browser_pref.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/libwww.h>

/* function */

#ifdef SLIM_CONFIG_USE_HTTP
/* cookie */
static slim_bool
Browser_CookieCallback(THTTPCookies *in_cookies, TURLString in_url, slim_char *in_cookie_str, slim_int in_cookie_len,
						  slim_opaque in_aux)
{
	return TBrowser_PostCookieDialog((TBrowser *)in_aux, in_cookies, in_url, in_cookie_str, in_cookie_len);
}
#endif /* SLIM_CONFIG_USE_HTTP */

static slim_int
Browser_DetermineResizeAlgorithm_NearestNeighborFixedPoint(TWWWPixelMap *in_pixmap,
														   slim_int in_resize_width, slim_int in_resize_height)
{
	return SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT;
}

static slim_int
Browser_DetermineResizeAlgorithm_BilinearAndAverage(TWWWPixelMap *in_pixmap,
													slim_int in_resize_width, slim_int in_resize_height)
{
	if (in_resize_width * 2 < in_pixmap->fWidth && in_resize_height * 2 < in_pixmap->fHeight) {
		return SLIM_WWWPIXMAP_RESIZE_AVERAGE;
	} else if (in_resize_width < in_pixmap->fWidth && in_resize_height < in_pixmap->fHeight) {
		return SLIM_WWWPIXMAP_RESIZE_BILINEAR;
	} else {
		return SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR;
	}
}

/* API */

void
TBrowser_SetDefaultPref(TBrowser *self)
{
	TBrowserPrefSet set;
	TBrowserPrefSet_Initialize(&set, slim_false);
	TBrowserPrefSet_SetDefaultValue(&set);
	TBrowser_SetPref(self, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
}

void
TBrowser_InitPref(TBrowser *self)
{
	TBrowserPref_Initialize(&self->fPref);
}

void
TBrowser_FinPref(TBrowser *self)
{
	TBrowserPref_Finalize(&self->fPref);
}

SLIM_API void
TBrowser_SetPref(TBrowser *self, TBrowserPrefSet *in_set, slim_bool in_immed_apply/* not used */)
{
	/* guard */
	if (in_set->fFlag.fMag && in_set->fPref.fMag <= 0)
		in_set->fFlag.fMag = slim_false;
	if (in_set->fFlag.fTextMag && in_set->fPref.fTextMag <= 0)
		in_set->fFlag.fTextMag = slim_false;
	if (in_set->fFlag.fImageMag && in_set->fPref.fImageMag <= 0)
		in_set->fFlag.fImageMag = slim_false;
	if (in_set->fFlag.fEditorMaxStayTimeFG && in_set->fPref.fEditorMaxStayTimeFG < 0)
		in_set->fFlag.fEditorMaxStayTimeFG = slim_false;
	if (in_set->fFlag.fEditorMaxStayTimeBG && in_set->fPref.fEditorMaxStayTimeBG < 0)
		in_set->fFlag.fEditorMaxStayTimeBG = slim_false;


	TBrowserPref_Set(&self->fPref, in_set);

	
#ifdef SLIM_CONFIG_USE_HTTP
	/* DNS */
	if (in_set->fFlag.fDNSPort) {
		TDNS_SetDNSPort(TBrowser_DNSClass(self), self->fPref.fDNSPort);
	}
	if (in_set->fFlag.fDNSMaxRetry) {
		TDNS_SetMaxRetry(TBrowser_DNSClass(self), self->fPref.fDNSMaxRetry);
	}
	if (in_set->fFlag.fDNSRetryInterval) {
		TDNS_SetRetryInterval(TBrowser_DNSClass(self), self->fPref.fDNSRetryInterval);
	}
	if (in_set->fFlag.fDNSPrimary || in_set->fFlag.fDNSSecondary){
		slim_ip_addr prim, sec, *p, *s;
		p = s = slim_nil;
		if (self->fPref.fDNSPrimary
			&& slim_inet_read_netaddr(TString_Locate(self->fPref.fDNSPrimary), TString_Length(self->fPref.fDNSPrimary), &prim))
			p = &prim;
		if (self->fPref.fDNSSecondary
			&& slim_inet_read_netaddr(TString_Locate(self->fPref.fDNSSecondary), TString_Length(self->fPref.fDNSSecondary), &sec))
			s = &sec;
		TDNS_SetServer(TBrowser_DNSClass(self), p, s);
		if (self->fPref.fDNSPrimary)
			TString_Unlocate(self->fPref.fDNSPrimary);
		if (self->fPref.fDNSSecondary)
			TString_Unlocate(self->fPref.fDNSSecondary);
	}
	if (in_set->fFlag.fDNSMaxCacheEntries) {
		HTTPStream_SetDNSMaxCacheEntries(TBrowser_HTTPStreamClass(self), self->fPref.fDNSMaxCacheEntries);
	}

	/* Proxy */
	if (in_set->fFlag.fUseProxy) {
		HTTPStream_SetUseProxy(TBrowser_HTTPStreamClass(self), self->fPref.fUseProxy);
	}
	if (in_set->fFlag.fProxyHost || in_set->fFlag.fNoProxyHosts || in_set->fFlag.fProxyHTTPPort || in_set->fFlag.fProxyHTTPSPort) {
		HTTPStream_SetProxy(TBrowser_HTTPStreamClass(self), self->fPref.fProxyHost,
							self->fPref.fProxyHTTPPort, self->fPref.fProxyHTTPSPort, self->fPref.fNoProxyHosts);
	}
	if (in_set->fFlag.fUseHTTP11OverProxy) {
		HTTPStream_SetHTTP11OverProxy(TBrowser_HTTPStreamClass(self), self->fPref.fUseHTTP11OverProxy);
	}

	/* HTTP */
	if (in_set->fFlag.fHTTPPort) {
		HTTPStream_SetHTTPPort(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPPort);
		TBrowser_URLSchemeInfoClass(self)->fHTTPDefaultPort = self->fPref.fHTTPPort;
	}
	if (in_set->fFlag.fHTTPSPort) {
		HTTPStream_SetHTTPSPort(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPSPort);
		TBrowser_URLSchemeInfoClass(self)->fHTTPSDefaultPort = self->fPref.fHTTPSPort;
	}
	if (in_set->fFlag.fHTTPConnectTimeout) {
		HTTPStream_SetConnectTimeOut(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPConnectTimeout);
	}
	if (in_set->fFlag.fHTTPReqTimeout) {
		HTTPStream_SetReqTimeOut(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPReqTimeout);
	}
	if (in_set->fFlag.fHTTPRspTimeout) {
		HTTPStream_SetRspTimeOut(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPRspTimeout);
	}
	if (in_set->fFlag.fHTTPKeepAliveTimeout) {
		HTTPStream_SetMaxKeepAliveTimeout(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPKeepAliveTimeout);
	}
	if (in_set->fFlag.fHTTPMaxStreams) {
		TBrowser_HTTPChannelClass(self)->fHTTPMaxStreams = self->fPref.fHTTPMaxStreams;
	}
	if (in_set->fFlag.fUseHTTP11PipeLine) {
		HTTPChannel_SetPipeline(TBrowser_HTTPChannelClass(self), self->fPref.fUseHTTP11PipeLine);
	}
	if (in_set->fFlag.fCookieMode) {
		if (self->fPref.fCookieMode == SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET) {
			/* set callback function */
			HTTPStream_SetCookieMode(TBrowser_HTTPStreamClass(self), self->fPref.fCookieMode,
									 Browser_CookieCallback, (slim_opaque)self);
		} else {
			HTTPStream_SetCookieMode(TBrowser_HTTPStreamClass(self), self->fPref.fCookieMode,
									 slim_nil, slim_nil);
		}
#ifdef SLIM_CONFIG_DOM
		if ((self->fPref.fCookieMode == SLIM_HTTP_COOKIE_ALWAYS_SET)
			|| (self->fPref.fCookieMode == SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET)) {
			self->fJavaScriptClass.fDOMBindClass.fFlag |= SLIM_DOMBIND_COOKIE_ENABLED;
		} else {
			self->fJavaScriptClass.fDOMBindClass.fFlag &= ~SLIM_DOMBIND_COOKIE_ENABLED;
		}
#endif
	}
	if (in_set->fFlag.fMaxTotalCookiesLen) {
		HTTPStream_SetMaxTotalCookiesLen(TBrowser_HTTPStreamClass(self), self->fPref.fMaxTotalCookiesLen);
	}

#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
	if (in_set->fFlag.fCookieAllowProtocols) {
		THTTPCookies_SetAllowCookieProtocols(&TBrowser_HTTPStreamClass(self)->fCookie, self->fPref.fCookieAllowProtocols);
	}

#endif

	if (in_set->fFlag.fMaxStreams) {
		if ((0 < self->fPref.fMaxStreams) && (self->fPref.fMaxStreams <= SLIM_HTTP_STREAM_MAX_STREAMS))
			HTTPStream_SetMaxTCPStreams(TBrowser_HTTPStreamClass(self), self->fPref.fMaxStreams);
	}
	if (in_set->fFlag.fHTTPMaxPipelineRequests) {
		if (0 < self->fPref.fHTTPMaxPipelineRequests)
			HTTPStream_SetMaxPipelineRequests(TBrowser_HTTPStreamClass(self), self->fPref.fHTTPMaxPipelineRequests);
	}
	if (in_set->fFlag.fMaxRequestHeader) {
		HTTPStream_SetMaxRequestHeader(TBrowser_HTTPStreamClass(self), self->fPref.fMaxRequestHeader);
	}
	if (in_set->fFlag.fMaxRequestBody) {
		HTTPStream_SetMaxRequestBody(TBrowser_HTTPStreamClass(self), self->fPref.fMaxRequestBody);
	}
	if (in_set->fFlag.fMaxTotalCookies || in_set->fFlag.fMaxCookiesPerDomain || in_set->fFlag.fMaxLenPerCookie) {
		THTTPCookies_SetMax(&TBrowser_HTTPStreamClass(self)->fCookie,
							self->fPref.fMaxTotalCookies, self->fPref.fMaxCookiesPerDomain, self->fPref.fMaxLenPerCookie);
	}
#endif /* SLIM_CONFIG_USE_HTTP */
	if (in_set->fFlag.fMaxRedirect) {
		Content_SetMaxRedirect(&self->fContentClass, self->fPref.fMaxRedirect);
	}
	if (in_set->fFlag.fMaxPageAuth) {
		Content_SetMaxPageAuth(&self->fContentClass, self->fPref.fMaxPageAuth);
	}
	if (in_set->fFlag.fMaxProxyAuth) {
		Content_SetMaxProxyAuth(&self->fContentClass, self->fPref.fMaxProxyAuth);
	}
	if (in_set->fFlag.fContentPersistentMaxStayTime) {
		Content_SetPersistentMaxStayTime(&self->fContentClass, in_set->fPref.fContentPersistentMaxStayTime);
		SLIM_ASSERT(in_set->fPref.fContentPersistentMaxStayTime >= -1);
	}
#ifdef SLIM_CONFIG_USE_HTTP
	if (in_set->fFlag.fSendProxyKeepAlive) {
		HTTPStream_SetSendProxyKeepAlive(TBrowser_HTTPStreamClass(self), self->fPref.fSendProxyKeepAlive);
	}
	if (in_set->fFlag.fSendReferer) {
		HTTPStream_SetSendReferer(TBrowser_HTTPStreamClass(self), self->fPref.fSendReferer);
		if (self->fPref.fSendReferer)
			self->fContentClass.fFlag &= ~SLIM_CNTCLS_DISABLE_SEND_REFERER;
		else
			self->fContentClass.fFlag |= SLIM_CNTCLS_DISABLE_SEND_REFERER;
	}
	if (in_set->fFlag.fSendCookie) {
		HTTPStream_SetSendCookie(TBrowser_HTTPStreamClass(self), self->fPref.fSendCookie);
		if (self->fPref.fSendCookie)
			self->fContentClass.fFlag &= ~SLIM_CNTCLS_DISABLE_SEND_COOKIE;
		else
			self->fContentClass.fFlag |= SLIM_CNTCLS_DISABLE_SEND_COOKIE;
	}
#endif /* SLIM_CONFIG_USE_HTTP */

	/* FILE */
	if (in_set->fFlag.fDisableFilep) {
		if (self->fPref.fDisableFilep) {
			Content_UnregisterChannel(&self->fContentClass, SLIM_URL_SCHEME_FILEP);
		} else {
			Content_RegisterChannel(&self->fContentClass, SLIM_URL_SCHEME_FILEP,
									(TContentChannelClass *)&self->fFilepChannelClass);
		}
	}
	if (in_set->fFlag.fFilepCharSet) {
		self->fURLSchemeInfoClass.fFilepCharSet = self->fPref.fFilepCharSet;
	}

	/* URLs */
	if(in_set->fFlag.fUTF8EncodedURL){
		if(self->fPref.fUTF8EncodedURL)
			self->fURLSchemeInfoClass.fFlag |= SLIM_URLSCHEMEINFO_FLAG_USE_UTF8;
		else
			self->fURLSchemeInfoClass.fFlag &= ~SLIM_URLSCHEMEINFO_FLAG_USE_UTF8;
	}
	if (in_set->fFlag.fUseIDN) {
		if (self->fPref.fUseIDN)
			self->fURLSchemeInfoClass.fFlag |= SLIM_URLSCHEMEINFO_FLAG_USE_IDN;
		else
			self->fURLSchemeInfoClass.fFlag &= ~SLIM_URLSCHEMEINFO_FLAG_USE_IDN;
	}

	/* caches */
	if (in_set->fFlag.fL1Entries || in_set->fFlag.fL2Entries || in_set->fFlag.fL1TotalSize || in_set->fFlag.fL2TotalSize ||
		in_set->fFlag.fL1ContentSize || in_set->fFlag.fL2ContentSize) {

		THTTPContentCache_SetLimitSize(TBrowser_Cache(self),
									   &self->fPref.fL1Entries, &self->fPref.fL1TotalSize, &self->fPref.fL1ContentSize,
									   &self->fPref.fL2Entries, &self->fPref.fL2TotalSize, &self->fPref.fL2ContentSize);
	}
	if (in_set->fFlag.fCacheMode) {
		Content_SetDefaultCacheMode(&self->fContentClass, self->fPref.fCacheMode);
	}
#ifdef SLIM_CONFIG_USE_HTTP
	if (in_set->fFlag.fCacheExpirePeriod) {
		TBrowser_HTTPChannelClass(self)->fDefaultCacheExpirePeriod = self->fPref.fCacheExpirePeriod;
	}
#endif
	/* SSL */
	if (in_set->fFlag.fAllowHTTPandHTTPS) {

		PageDepot_AllowMixedSecureType(&self->fPageDepotClass, self->fPref.fAllowHTTPandHTTPS);
	}
#ifdef SLIM_CONFIG_USE_HTTP
	if (in_set->fFlag.fSSLVersion) {
		SSL_SetVersionFlag(TBrowser_SSLClass(self), SLIM_SSL_FLAG_CONN_V2V3TLS, slim_false);
		SSL_SetVersionFlag(TBrowser_SSLClass(self), self->fPref.fSSLVersion, slim_true);
		TBrowser_HTTPChannelClass(self)->fSSLFlag = self->fPref.fSSLVersion;
	}
#endif

#ifdef SLIM_CONFIG_DOM

	/* script */
	if (in_set->fFlag.fScriptTimeout) {
		self->fJavaScriptCoreClass.fExecutionTimeout = in_set->fPref.fScriptTimeout;
	}

#ifdef STB_PATCHES_IGNORE_SOP
	if (in_set->fFlag.fIgnoreSameOriginPolicy) {
		self->fJavaScriptCoreClass.fIgnoreSameOriginPolicy = in_set->fPref.fIgnoreSameOriginPolicy;
	}
#endif
	if (in_set->fFlag.fScriptMaxStayTime) {
		self->fJavaScriptClass.fMaxStayTime = in_set->fPref.fScriptMaxStayTime;
		self->fJavaScriptCoreClass.fMaxStayTime = in_set->fPref.fScriptMaxStayTime;
	}
	if (in_set->fFlag.fRunJavaScript) {

		PageDepot_EnableScriptEngine(&self->fPageDepotClass, &self->fJavaScriptClass, self->fPref.fRunJavaScript);
	}
	if (in_set->fFlag.fJavaScriptAdjustTime) {
#ifdef SLIM_CONFIG_LOOM /* todo */
		SLIM_DP(("LOOM todo: AdjustTime"));
#else
		if (self->fPref.fJavaScriptAdjustTime)
			self->fJavaScriptCoreClass.fExactTime.fFlag |= JS_EXACTTIME_ADUST_TIME;
		else
			self->fJavaScriptCoreClass.fExactTime.fFlag &= ~JS_EXACTTIME_ADUST_TIME;
#endif
	}
	if (in_set->fFlag.fJavaScriptSettings) {
#ifdef SLIM_CONFIG_LOOM /* limitation */
		SLIM_DP(("LOOM(Silkworm) limitation : no ESMP support"));
#else
		TJSClass *jsclass = &self->fJavaScriptCoreClass;
		jsclass->fFlag &= ~(JSCLASS_FLAG_SUPPORT_ESMP|JSCLASS_FLAG_ESMP_STRICT_READONLY|
			JSCLASS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL);
		if (self->fPref.fJavaScriptSettings & SLIM_PREF_JS_ENABLE_ESMP) {
			jsclass->fFlag |= JSCLASS_FLAG_SUPPORT_ESMP;
			if (self->fPref.fJavaScriptSettings & SLIM_PREF_JS_ESMP_STRICT_READONLY)
				jsclass->fFlag |= JSCLASS_FLAG_ESMP_STRICT_READONLY;
			if (self->fPref.fJavaScriptSettings & SLIM_PREF_JS_ESMP_IGNORE_ASSIGN_NEGVAL)
				jsclass->fFlag |= JSCLASS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL;
		}
		if (self->fPref.fJavaScriptSettings & SLIM_PREF_JS_DISABLE_AUTO_SEMICOLON)
			jsclass->fFlag |= JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON;
		else
			jsclass->fFlag &= ~JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON;
#endif
	}

	/* DOM */
	if (in_set->fFlag.fEnableIECompatDOM) {

		if (self->fPref.fEnableIECompatDOM)
			self->fJavaScriptClass.fDOMBindClass.fFlag |= SLIM_DOMBIND_IECOMPATIBLE;
		else
			self->fJavaScriptClass.fDOMBindClass.fFlag &= ~SLIM_DOMBIND_IECOMPATIBLE;
	}
	if (in_set->fFlag.fDOMSettings) {
		if (self->fPref.fDOMSettings & SLIM_PREF_DOM_DISABLE_XMLHTTPREQUEST)
			self->fJavaScriptClass.fDOMBindClass.fFlag |= SLIM_DOMBIND_DISABLE_XMLHTTPREQUEST;
		else
			self->fJavaScriptClass.fDOMBindClass.fFlag &= ~SLIM_DOMBIND_DISABLE_XMLHTTPREQUEST;
	}
	if (in_set->fFlag.fNavigatorAppCodeName) {

		if (self->fPref.fNavigatorAppCodeName) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_CODE_NAME,
				TString_Lock(self->fPref.fNavigatorAppCodeName));
			TString_Unlock(self->fPref.fNavigatorAppCodeName);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_CODE_NAME, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorAppName) {

		if (self->fPref.fNavigatorAppName) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_NAME,
				TString_Lock(self->fPref.fNavigatorAppName));
			TString_Unlock(self->fPref.fNavigatorAppName);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_NAME, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorAppVersion) {

		if (self->fPref.fNavigatorAppVersion) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_VERSION,
				TString_Lock(self->fPref.fNavigatorAppVersion));
			TString_Unlock(self->fPref.fNavigatorAppVersion);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_VERSION, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorAppMinorVersion) {

		if (self->fPref.fNavigatorAppMinorVersion) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_MINOR_VERSION,
				TString_Lock(self->fPref.fNavigatorAppMinorVersion));
			TString_Unlock(self->fPref.fNavigatorAppMinorVersion);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_APP_MINOR_VERSION, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorOSCPU) {

		if (self->fPref.fNavigatorOSCPU) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_OS_CPU,
				TString_Lock(self->fPref.fNavigatorOSCPU));
			TString_Unlock(self->fPref.fNavigatorOSCPU);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_OS_CPU, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorCPUClass) {

		if (self->fPref.fNavigatorCPUClass) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_CPU_CLASS,
				TString_Lock(self->fPref.fNavigatorCPUClass));
			TString_Unlock(self->fPref.fNavigatorCPUClass);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_CPU_CLASS, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorPlatform) {

		if (self->fPref.fNavigatorPlatform) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PLATFORM,
				TString_Lock(self->fPref.fNavigatorPlatform));
			TString_Unlock(self->fPref.fNavigatorPlatform);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PLATFORM, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorLanguage) {

		if (self->fPref.fNavigatorLanguage) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_LANGUAGE,
				TString_Lock(self->fPref.fNavigatorLanguage));
			TString_Unlock(self->fPref.fNavigatorLanguage);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_LANGUAGE, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorBrowserLanguage) {

		if (self->fPref.fNavigatorBrowserLanguage) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_BROWSER_LANGUAGE,
				TString_Lock(self->fPref.fNavigatorBrowserLanguage));
			TString_Unlock(self->fPref.fNavigatorBrowserLanguage);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_BROWSER_LANGUAGE, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorSystemLanguage) {

		if (self->fPref.fNavigatorSystemLanguage) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_SYSTEM_LANGUAGE,
				TString_Lock(self->fPref.fNavigatorSystemLanguage));
			TString_Unlock(self->fPref.fNavigatorSystemLanguage);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_SYSTEM_LANGUAGE, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorUserLanguage) {

		if (self->fPref.fNavigatorUserLanguage) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_USER_LANGUAGE,
				TString_Lock(self->fPref.fNavigatorUserLanguage));
			TString_Unlock(self->fPref.fNavigatorUserLanguage);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_USER_LANGUAGE, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorVendor) {

		if (self->fPref.fNavigatorVendor) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_VENDOR,
				TString_Lock(self->fPref.fNavigatorVendor));
			TString_Unlock(self->fPref.fNavigatorVendor);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_VENDOR, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorVendorSub) {

		if (self->fPref.fNavigatorVendorSub) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_VENDOR_SUB,
				TString_Lock(self->fPref.fNavigatorVendorSub));
			TString_Unlock(self->fPref.fNavigatorVendorSub);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_VENDOR_SUB, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorProduct) {

		if (self->fPref.fNavigatorProduct) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PRODUCT,
				TString_Lock(self->fPref.fNavigatorProduct));
			TString_Unlock(self->fPref.fNavigatorProduct);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PRODUCT, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorProductSub) {

		if (self->fPref.fNavigatorProductSub) {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PRODUCT_SUB,
				TString_Lock(self->fPref.fNavigatorProductSub));
			TString_Unlock(self->fPref.fNavigatorProductSub);
		} else {
			TBrowser_SetNavigatorAttr(self, SLIM_DOM0_NAVIGATOR_PRODUCT_SUB, slim_nil);
		}
	}
	if (in_set->fFlag.fNavigatorOnLine) {

		if (self->fPref.fNavigatorOnLine) {
			self->fJavaScriptClass.fDOMBindClass.fFlag &= ~SLIM_DOMBIND_OFFLINE;
		} else {
			self->fJavaScriptClass.fDOMBindClass.fFlag |= SLIM_DOMBIND_OFFLINE;
		}
	}

#endif/* SLIM_CONFIG_DOM */

	/* User Agent Name */
	if (in_set->fFlag.fNavigatorUserAgent) {

		if (self->fPref.fNavigatorUserAgent) {
			TBrowser_SetUserAgentName(self, TString_Lock(self->fPref.fNavigatorUserAgent));
			TString_Unlock(self->fPref.fNavigatorUserAgent);
		}
	}

	/* Rendering */
	if (in_set->fFlag.fAnimationImageMaxLoops) {

		self->fPageDepotClass.fWWWImageClass.fAnimationImageMaxLoops = self->fPref.fAnimationImageMaxLoops;
	}
	if (in_set->fFlag.fMaxImageDelayTime) {

		self->fPageDepotClass.fMaxImageDelayTime = self->fPref.fMaxImageDelayTime;
	}
	if (in_set->fFlag.fMinImageDelayTime) {

		self->fPageDepotClass.fMinImageDelayTime = self->fPref.fMinImageDelayTime;
	}
	if (in_set->fFlag.fMaxImageWidth) {

		self->fPageDepotClass.fMaxImageWidth = self->fPref.fMaxImageWidth;
	}
	if (in_set->fFlag.fMaxImageHeight) {

		self->fPageDepotClass.fMaxImageHeight = self->fPref.fMaxImageHeight;
	}
	if (in_set->fFlag.fMaxPixelsPerImage) {

		self->fPageDepotClass.fMaxPixelsPerImage = self->fPref.fMaxPixelsPerImage;
	}
	if (in_set->fFlag.fMaxPixelsPerDecodedPixelMap) {

		self->fPageDepotClass.fMaxPixelsPerDecodedPixelMap = self->fPref.fMaxPixelsPerDecodedPixelMap;
	}

	if (in_set->fFlag.fImageResizeAlgorithm) {
		WWWPixelMap_DetermineResizeAlgorithmProc proc;

		switch(self->fPref.fImageResizeAlgorithm) {
		case SLIM_PREF_IMAGERESIZE_NEARESTNEIGHBORFIXEDPOINT:
			proc = Browser_DetermineResizeAlgorithm_NearestNeighborFixedPoint;
			break;
		case SLIM_PREF_IMAGERESIZE_BILINEAR:
			proc = Browser_DetermineResizeAlgorithm_BilinearAndAverage;
			break;
		case SLIM_PREF_IMAGERESIZE_NEARESTNEIGHBOR: /* == SIMPLE */
		default:
			proc = slim_nil;
			break;
		}
		WWWPixelMap_SetDetermineResizeAlgorithmProc(&self->fPageDepotClass.fWWWPixelMapClassPool, proc);
	}

	if (in_set->fFlag.fMaxActiveDecoders) {

		self->fPageDepotClass.fMaxActiveDecoders = self->fPref.fMaxActiveDecoders;
	}
	if (in_set->fFlag.fImageDecodeMaxStayTime) {
		self->fPageDepotClass.fImageDecodeMaxStayTime = self->fPref.fImageDecodeMaxStayTime;
	}

	if (in_set->fFlag.fBlockquoteMargin_top || in_set->fFlag.fBlockquoteMargin_bottom ||
		in_set->fFlag.fBlockquoteMargin_right || in_set->fFlag.fBlockquoteMargin_left) {
		THTMLPageMakerStylePref *style_pref;

		/* obsolete pref */
		style_pref = &self->fHTMLPageMakerClass.fStylePref;
		if (self->fPref.fBlockquoteMargin_top >= 0) {
			style_pref->fBlockquoteTopMargin = self->fPref.fBlockquoteMargin_top;
			style_pref->fBlockquoteTopMarginDenom = 0;
			style_pref->fBlockquoteTopMarginUnit = SLIM_STYLE_UNIT_PX;
		}
		if (self->fPref.fBlockquoteMargin_right >= 0) {
			style_pref->fBlockquoteRightMargin = self->fPref.fBlockquoteMargin_right;
			style_pref->fBlockquoteRightMarginDenom = 0;
			style_pref->fBlockquoteRightMarginUnit = SLIM_STYLE_UNIT_PX;
		}
		if (self->fPref.fBlockquoteMargin_bottom >= 0) {
			style_pref->fBlockquoteBottomMargin = self->fPref.fBlockquoteMargin_bottom;
			style_pref->fBlockquoteBottomMarginDenom = 0;
			style_pref->fBlockquoteBottomMarginUnit = SLIM_STYLE_UNIT_PX;
		}
		if (self->fPref.fBlockquoteMargin_left >= 0) {
			style_pref->fBlockquoteLeftMargin = self->fPref.fBlockquoteMargin_left;
			style_pref->fBlockquoteLeftMarginDenom = 0;
			style_pref->fBlockquoteLeftMarginUnit = SLIM_STYLE_UNIT_PX;
		}
	}
	if (in_set->fFlag.fDefaultStyleSheet) {

		if (self->fPref.fDefaultStyleSheet) {
			CSSParser_SetDefaultStyleSheet(&self->fPageDepotClass.fCSSParserClass,
										   TString_Lock(self->fPref.fDefaultStyleSheet),
										   TString_Length(self->fPref.fDefaultStyleSheet));
			TString_Unlock(self->fPref.fDefaultStyleSheet);
		}
	}
	if (in_set->fFlag.fUserStyleSheet) {

		if (self->fPref.fUserStyleSheet) {
			CSSParser_SetUserStyleSheet(&self->fPageDepotClass.fCSSParserClass,
										TString_Lock(self->fPref.fUserStyleSheet),
										TString_Length(self->fPref.fUserStyleSheet));
			TString_Unlock(self->fPref.fUserStyleSheet);
		}
	}

	if (in_set->fFlag.fMaxTotalContentsSize) {

		self->fBrowserWindowClass.fTotalContentSizeLimit = self->fPref.fMaxTotalContentsSize;
	}
	if (in_set->fFlag.fTabWidth) {
		self->fPageOutlineClass.fTabWidth = self->fPref.fTabWidth;
		self->fPageEditorClass.fTabWidth = self->fPref.fTabWidth;
	}

	if (in_set->fFlag.fEnableImageDefaultAlt) {
		PageDepot_EnableImageDefaultAlt(&self->fPageDepotClass, in_set->fPref.fEnableImageDefaultAlt);
	}

	/* lang set */
	if (in_set->fFlag.fI18NRequestedCharSet) {
		self->fContentDeterminerClass.fDefaultGuessParam.fRequestedCharSet = self->fPref.fI18NRequestedCharSet;
	}
	if (in_set->fFlag.fI18NArchLangSet) {
		self->fI18NConverterClass.fArchLangSet = self->fPref.fI18NArchLangSet;
	}
	if (in_set->fFlag.fI18NAutoDetectLangSet) {
		self->fContentDeterminerClass.fDefaultGuessParam.fAutoDetectLangSet = self->fPref.fI18NAutoDetectLangSet;
	}

	/* history, visit */
	if (in_set->fFlag.fMaxHistories) {

		self->fBrowserHistoryClass.fMaxEntries = self->fPref.fMaxHistories;
	}
	if (in_set->fFlag.fDaysToExpireVisits) {

		self->fBrowserVisitClass.fDaysToExpire = self->fPref.fDaysToExpireVisits;
		TBrowserVisit_Expire(&self->fBrowserWindowClass.fBrowserVisit);
	}
	if (in_set->fFlag.fMaxVisits) {

		self->fBrowserVisitClass.fMaxEntries = self->fPref.fMaxVisits;
		TBrowserVisit_CutDown(&self->fBrowserWindowClass.fBrowserVisit);
	}
	if (in_set->fFlag.fRememberFormValue) {

		if (self->fPref.fRememberFormValue) {
			self->fPageDepotClass.fFlag &= ~SLIM_DEPOT_DISABLE_REMEMBER_FORM;
		} else {
			self->fPageDepotClass.fFlag |= SLIM_DEPOT_DISABLE_REMEMBER_FORM;
		}
	}

	/* refresh */
	if (in_set->fFlag.fEnableClientPull) {
		if (self->fPref.fEnableClientPull) {
			self->fPageDepotClass.fFlag &= ~SLIM_DEPOT_DISABLE_CLIENTPULL;
		} else {
			self->fPageDepotClass.fFlag |= SLIM_DEPOT_DISABLE_CLIENTPULL;
		}
	}

	/* page save */
#ifdef SLIM_CONFIG_USE_PAGESAVE
	if(in_set->fFlag.fLoadPageAsIs){
		if(self->fPref.fLoadPageAsIs){
			self->fPageSaveContentClass.fDefaultFlag |= SLIM_PGSVCONT_FLAG_LOADASIS;
		}else{
			self->fPageSaveContentClass.fDefaultFlag &= ~SLIM_PGSVCONT_FLAG_LOADASIS;
		}
	}
#endif

	/* UI */

	if (in_set->fFlag.fPDConfig) {
		self->fPageEditorClass.fFlag = (self->fPageEditorClass.fFlag & ~SLIM_EDITOR_FLAG_PD_MASK) | self->fPref.fPDConfig;
	}
	if (in_set->fFlag.fDragThreshold) {
		self->fPageEditorClass.fMouseDragThreshold = self->fPref.fDragThreshold;
	}
	if(in_set->fFlag.fFocusOutlineWidth){
		self->fPageDepotClass.fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_GENERIC] = self->fPref.fFocusOutlineWidth;
	}
	if(in_set->fFlag.fFocusOutlineWidthForPlugin){
		self->fPageDepotClass.fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN] = self->fPref.fFocusOutlineWidthForPlugin;
	}
	if(in_set->fFlag.fFocusOutlineWidthForControl){
		self->fPageDepotClass.fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_INPUT] = self->fPref.fFocusOutlineWidthForControl;
	}
	if(in_set->fFlag.fFocusOutlineWidthForIFrame){
		self->fPageDepotClass.fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTH_IFRAME] = self->fPref.fFocusOutlineWidthForIFrame;
	}

	/* smoothness of pane progress */
	if (in_set->fFlag.fEditorMaxStayTimeFG){
		self->fPageEditorClass.fMaxStayTimeFG = self->fPref.fEditorMaxStayTimeFG;
		SLIM_ASSERT(self->fPref.fEditorMaxStayTimeFG >= 0);
	}
	if (in_set->fFlag.fEditorMaxStayTimeBG){
		self->fPageEditorClass.fMaxStayTimeBG = self->fPref.fEditorMaxStayTimeBG;
		SLIM_ASSERT(self->fPref.fEditorMaxStayTimeBG >= 0);
	}

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	/* draw optimization (experimental) */
	if (in_set->fFlag.fEditorDrawDelayPeriod)
		self->fPageEditorClass.fDrawDelayPeriod = self->fPref.fEditorDrawDelayPeriod;
#endif
}


