/*
	custom_cehtml.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#define CEA_GETURI_MAXLENGTH		128
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

/* SLIM_T("Mozilla/5.0 (Standard; NF35SW/1.0; like Gecko) NetFront/3.5") */
#define CEA_USERAGENT_PREFIX	SLIM_T("Mozilla/5.0 (Standard; NF35SW/1.0; like Gecko; CE-HTML(")
#define CEA_USERAGENT_SUFFIX	SLIM_T(")) NetFront/3.5)")
#define CEA_USERAGENT_PROFILE_MAX	800

slim_int StandardBrowser_InquiryCapability();
slim_bool StandardBrowser_CEAHandleOpenURI(TBrowserLib *self, TBrowserWindow *in_window);
slim_bool StandardBrowser_CEAChangeUserAgent(TBrowserLib *self, TBrowserWindow *in_window);
slim_bool StandardBrowser_CEAChangeURI(TBrowserLib *self, TBrowserWindow *in_window);
#endif /* CE-HTML Extension */
