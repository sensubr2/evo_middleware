/*
	ebllib.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* Core related header files*/

#ifdef STB_PATCHES_193
#include "ebl.h"
#include "eblprivate.h"
#endif

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include <wmlspprt.h>
#include "slim/wave/wvpeer.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/sup/supplug.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#endif
#ifdef STB_PATCHES_106
#include "slim/package/wave/wave_compo_window.h"
#endif

#ifdef SLIM_CONFIG_USE_SVG
#include <slim/www/ml/svg/svgnpp.h>
#endif

#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/plate/pwspatch.h>
#endif
/* EBL related header files */
#include "ebl.h"
#include "eblprivate.h"

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#include "StdBrowser/windw3pn.h"
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

#ifdef EBL_USE_SCHEMEMANAGER
#include "eblschememanager.h"
#endif

#ifdef EBL_USE_DOWNLOADER
#include "ebldownloader.h"
#endif

#ifdef EBL_USE_SCHEME_MANAGER
#include "eblschememanager.h"
#endif

#ifdef EBL_USE_SECUREFILE_MANAGER
#include "eblsecurefilemanager.h"
#endif

#ifdef SLIM_CONFIG_USE_WEBGL
#include "eblwebglmanager.h"
#endif

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
#include "eblmediaplayermanager.h"
#endif

#ifdef EBL_USE_BOOKMARK_MANAGER
#include "eblbookmarkmanager.h"

#ifdef STB_PATCHES_133
#include "eblhistorymanager.h"
#endif /*STB_PATCHES_133*/

#endif /*EBL_USE_BOOKMARK_MANAGER*/

#ifdef EBL_USE_COOKIE_MANAGER
#include "eblcookiemanager.h"
#endif

#ifdef EBL_USE_CERTIFICATE_MANAGER
#include "eblcertificatemanager.h"
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
#include "eblwebdata.h"
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblfileupload.h"
#include "eblgeolocationmanager.h"
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblsettingsmanager.h"
#endif

#ifdef EBL_USE_HARDCODED_CERTIFICATES
#include <x509cert/x509cert.h>
#endif

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
#include <slim/package/wave/wavepws.h>
#include <slim/nf/browser/brwfocus.h>
#include <wave_compo_window.h>
#include "eblfocushandler.h"
#endif

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <slim/app/plginmgr.h>
#include <slim/cehtml/cehtml.h>
#include <custom/cehtml/custom_cehtml.h>
#endif /* CE-HTML Extension */
#if defined STB_PATCHES_132
#include <../../browserlib/src/slim/sdk/sup/supplug.h>
#endif /* STB_PATCHES_132 */

#ifdef SLIM_CONFIG_LOOM
/* init/fin NF4Libs */
extern     void sii_package_global_env_finalize(void);
#endif

#ifdef EBL_USE_JS_DEBUGGER
#include "ebljsdebugger.h"
#endif

#include "eblgeolocationmanger_private.h"

/* Forward Declarations */
void EBL_WakeUpCallback(TBrowserLib *lib);

#ifdef SLIM_CONFIG_USE_WML
void TPaneCompo_SetWMLSupport(TWnd self, TWMLSupport in_support);
TWMLSupport TPaneCompo_WMLSupport(TWnd self);
#endif

extern slim_bool appExAllocUserAgentPeer(slim_char **out_ua, slim_opaque in_commandline);
extern void appExFreeUserAgentPeer(void);

#ifdef EBL_USE_HARDCODED_CERTIFICATES

/* select required certificates */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1		/* Class 1 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2		/* Class 2 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3		/* Class 3 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_SECURESERVER	/* Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_TIMESTAMPCA	/* VeriSign Time Stamping Authority CA */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G2		/* Class 1 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G2		/* Class 2 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G2		/* Class 3 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G2		/* Class 4 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G3		/* VeriSign Class 1 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G3		/* VeriSign Class 2 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G3		/* VeriSign Class 3 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G3		/* VeriSign Class 4 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_2048			/* Entrust.net Certification Authority (2048) */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_SSLCPS			/* Entrust.net Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_CPS			/* Entrust.net Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_THAWTE					/* Thawte Server CA */
#define SLIM_CONFIG_USE_X509CERT_THAWTE_PREMIUM			/* Thawte Premium Server CA */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE_GLOBAL		/* GTE Cybertrust Global Root */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE				/* GTE CyberTrust Root */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE_CYBERTRUST	/* Baltimore CyberTrust Root */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBALEBUSINESS	/* GeoTrust Equifax Secure Global eBusiness CA-1 */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_EBUSINESS		/* GeoTrust Equifax Secure eBusiness CA-1 */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBAL		/* GeoTrust GeoTrust Global CA */
#define SLIM_CONFIG_USE_X509CERT_SECOM_CLASS1           /* Secom ValiCert Class 1 Policy Validation Authority */
#define SLIM_CONFIG_USE_X509CERT_SECOM_ROOTCA1          /* Security Communication RootCA1 */


/* setting to limit number of certificates so it matches ROM table */
/* selection has no serious reason */
#define SLIM_CONFIG_USE_SELECTED_CERTIFICATES


#ifdef SLIM_CONFIG_USE_SELECTED_CERTIFICATES

SLIM_ROM TCertListImportInfo * SLIM_ROM cSlim_X509CertificateInfos[] = {
#ifdef SLIM_CONFIG_USE_SSL
#ifdef SLIM_CONFIG_SSL_DEBUG
	PROTO_TEST_512_CLIENT_EXPERIMENTAL,
#endif /* SLIM_CONFIG_SSL_DEBUG */
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_SECURESERVER
	X509CERT_INFO_VERISIGN_SECURESERVER,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_TIMESTAMPCA
	X509CERT_INFO_VERISIGN_TIMESTAMPCA,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_SSLCPS
	X509CERT_INFO_ENTRUST_SSLCPS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE
	X509CERT_INFO_THAWTE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE_PREMIUM
	X509CERT_INFO_THAWTE_PREMIUM,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE_GLOBAL
	X509CERT_INFO_BALTIMORE_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE
	X509CERT_INFO_BALTIMORE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBAL
	X509CERT_INFO_GEOTRUST_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_CLASS1
	X509CERT_INFO_SECOM_CLASS1,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_ROOTCA1
	X509CERT_INFO_SECOM_ROOTCA1,
#endif
		slim_nil
#endif /* SLIM_CONFIG_USE_SSL */
};

#else /* SLIM_CONFIG_USE_SELECTED_CERTIFICATES */

SLIM_ROM TCertListImportInfo * SLIM_ROM cSlim_X509CertificateInfos[] = {
#ifdef SLIM_CONFIG_USE_SSL
#ifdef SLIM_CONFIG_SSL_DEBUG
	PROTO_TEST_512_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_1024_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_2048_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_512_CLIENT_EXPERIMENTAL,
	PROTO_TEST_1024_CLIENT_EXPERIMENTAL,
	PROTO_TEST_2048_CLIENT_EXPERIMENTAL,
	DCM_512_ROOTCA_EXPERIMENTAL,
	DCM_1024_ROOTCA_EXPERIMENTAL,
	DCM_2048_ROOTCA_EXPERIMENTAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1
	X509CERT_INFO_VERISIGN_CLASS1,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2
	X509CERT_INFO_VERISIGN_CLASS2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3
	X509CERT_INFO_VERISIGN_CLASS3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_SECURESERVER
	X509CERT_INFO_VERISIGN_SECURESERVER,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_TIMESTAMPCA
	X509CERT_INFO_VERISIGN_TIMESTAMPCA,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G2
	X509CERT_INFO_VERISIGN_CLASS1G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G2
	X509CERT_INFO_VERISIGN_CLASS2G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G2
	X509CERT_INFO_VERISIGN_CLASS3G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G2
	X509CERT_INFO_VERISIGN_CLASS4G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G3
	X509CERT_INFO_VERISIGN_CLASS1G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G3
	X509CERT_INFO_VERISIGN_CLASS2G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G3
	X509CERT_INFO_VERISIGN_CLASS3G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G3
	X509CERT_INFO_VERISIGN_CLASS4G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_2048
	X509CERT_INFO_ENTRUST_2048,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_SSLCPS
	X509CERT_INFO_ENTRUST_SSLCPS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_CPS
	X509CERT_INFO_ENTRUST_CPS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE
	X509CERT_INFO_THAWTE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE_PREMIUM
	X509CERT_INFO_THAWTE_PREMIUM,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE_GLOBAL
	X509CERT_INFO_BALTIMORE_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE
	X509CERT_INFO_BALTIMORE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE_CYBERTRUST
	X509CERT_INFO_BALTIMORE_CYBERTRUST,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBALEBUSINESS
	X509CERT_INFO_GEOTRUST_GLOBALEBUSINESS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_EBUSINESS
	X509CERT_INFO_GEOTRUST_EBUSINESS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBAL
	X509CERT_INFO_GEOTRUST_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_CLASS1
	X509CERT_INFO_SECOM_CLASS1,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_ROOTCA1
	X509CERT_INFO_SECOM_ROOTCA1,
#endif
#endif
	slim_nil
};
#endif /* SLIM_CONFIG_USE_SELECTED_CERTIFICATES */

#endif /* EBL_USE_HARDCODED_CERTIFICATES */

#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
/* global called by the TOIPFAppMgr_Initialize - do not use somewhere else !!!! */
TBrowser* gEBLBrowser;
#endif

/* Extern Variables */
#ifdef SLIM_CONFIG_USE_WAP_EFI
extern hEBL EBLefi;
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
static const TPaneCompoStyle cSlim_PaneCompoStyle =
{
	    0,
		SLIM_COLOR_WHITE,
		SLIM_COLOR_WHITE
};
#endif

slim_int point_x;
slim_int point_y;
slim_bool fContentMove = slim_false;



/*****************************************************************************
 *	Static Functions
 *****************************************************************************/
static slim_bool
EBL_ConnectCallback(TBrowser *self, THTTPChannel in_channel, TURLString in_url, slim_int in_method,
							TPostData in_post_data, slim_opaque in_aux)
{
	return slim_false; /* Call TBrowser_PostConnectDialog() always */
}

static void NotifyUiGuidanceProc(TBrowserLib *self,
						  TBrowserLibNotifyUIGuidance* in_notify)
{}

#ifdef EBL_USE_PAN_ZOOM
static void CheckRectRangeByPosition(TRect* self, TRect* in_ref, slim_int in_stepsize)
{
	if (self->fX < 0)
	{
		self->fX = 0;
	}
	if (self->fY < 0)
	{
		self->fY = 0;
	}
	if (self->fX+self->fWidth > in_ref->fX+in_ref->fWidth)
	{
		self->fX = in_ref->fX+in_ref->fWidth-self->fWidth;
	}
	if (self->fY+self->fHeight > in_ref->fY+in_ref->fHeight)
	{
		self->fY = in_ref->fY+in_ref->fHeight-self->fHeight;
	}
}
#endif

#ifdef EBL_USE_HARDCODED_CERTIFICATES
static slim_bool WirelessSystem_CertificatesSetup(TBrowser *in_browser)
{
	slim_bool ret = slim_false;

	TCertListImportInfo **info;
	TCertList list;
	slim_int a, b;

	if (TBrowser_OpenCertDB(in_browser, &list) == SLIM_E_OK)
	{	
		info = (TCertListImportInfo **)cSlim_X509CertificateInfos;
	
		a = SLIM_SSL_ROMSTORE_LIMIT_RECORDS + 1;
		b = SLIM_ARRAYSIZE(cSlim_X509CertificateInfos);
		if (b <= a)
		{
			ret = slim_true;
			while (*info)
			{				
				if (TCertList_ImportCert(list, *info, slim_false) < 0)
				{
					ret = slim_false;
					break;
				}
				info++;
			}
		}
		TBrowser_CloseCertDB(in_browser, list);
	}

	return ret;
}
#endif

static void EBL_NotifyScrollPosition(hEBLPanel self, slim_int in_scroll_type,
									 slim_int in_view_begin, slim_int in_view_length,
									 slim_int in_content_length)
{
	sEBLPanel					*iself = slim_handle_lock(self);
	sEBL						*iEBL = slim_handle_lock(iself->ebl);
	EBL_onScrollInfoType		proc = slim_nil;
	void						*proc_arg;

	proc = iEBL->scrollinfoproc;
	proc_arg = iEBL->scrollinfoproc_arg;

	if (proc)
	{
		(*proc)(self, proc_arg, in_scroll_type, in_view_begin, in_view_length,
				in_content_length);
	}
	
	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}

static void EBL_NotifyFocus(TAWSWindow in_focused_window, TAWSPane in_focused_pane,
							TAWSControl in_focused_control, TAWSWindow in_blur_window,
							TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
	sEBL				*iebl = slim_nil;
	TWindowCompo		*windowCompoFocused = slim_nil;
	TWindowCompo		*windowCompoPrevious = slim_nil;
	EBL_onFocusInfoType		proc = slim_nil;

	hEBLPanel			panelFocused = 0;
	sEBLPanel			*ipanelFocused = slim_nil;
#ifdef STB_PATCHES_101
	hEBLPanel			panelPrevious = 0;
#endif

	if (in_focused_window)
	{
		windowCompoFocused = TAWSWindow_GetWindowCompo(in_focused_window);
		panelFocused = (hEBLPanel)TWindowCompo_UserData(windowCompoFocused);
	}

	if (in_blur_window)
	{
		windowCompoPrevious = TAWSWindow_GetWindowCompo(in_blur_window);
#ifdef STB_PATCHES_101
		panelPrevious = (hEBLPanel)TWindowCompo_UserData(windowCompoPrevious);
#endif
	}

	if (panelFocused)
	{
		ipanelFocused = slim_handle_lock(panelFocused);
		iebl = (sEBL *)slim_handle_lock(ipanelFocused->ebl);

		proc = iebl->focusinfoproc;

		if (proc)
		{
/* If we use numpad the number of arguments of this callback is different from the case we don't use it */
#ifdef STB_PATCHES_101
#ifdef EZB_USE_NUMPAD_ENTRY
			hEBL self = slim_nil;
			self = ipanelFocused->ebl;
			(*proc)(self, iebl->focusinfoproc_arg, in_focused_window, in_focused_pane, in_focused_control, in_blur_window, in_blur_pane, in_blur_control);
#else
			(*proc)(iebl->focusinfoproc_arg, panelFocused, panelPrevious);
#endif
#else
			(*proc)(iebl->focusinfoproc_arg, panelFocused, panelPrevious);
#endif /* end of patch */
		}
		
		slim_handle_unlock(ipanelFocused->ebl);
		slim_handle_unlock(panelFocused);
	}
}

#ifdef WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
static void EBL_SetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
	hEBLPanel					panel = 0;
	sEBLPanel					*iself;
	sEBL					*iebl;
	EBL_onSetMouseCursorType	proc = slim_nil;
	void						*proc_arg;
	TWindowCompo				*windowCompoFocused = slim_nil;

	if (in_window)
	{
		windowCompoFocused = TAWSWindow_GetWindowCompo(in_window);
		panel = (hEBLPanel)TWindowCompo_UserData(windowCompoFocused);

		if (panel)
		{
			iself = slim_handle_lock(panel);
			iebl = slim_handle_lock(iself->ebl);

			proc = iebl->setmousecursorproc;
			proc_arg = iebl->setmousecursorproc_arg;

			if (proc)
			{
				(*proc)(panel, proc_arg, in_window, in_pane, in_info);
			}

			slim_handle_unlock(iself->ebl);
			slim_handle_unlock(panel);
		}
	}
}
#endif

static slim_bool EBL_PlateFileSelectControl(TAWSControl in_control, slim_opaque in_arg)
{
	sEBL*							iself;
	slim_bool							ret = slim_false;
	EBL_onFileControlBrowseType		proc;
	void*								proc_arg;

	if (in_arg)
	{
		iself = (sEBL *)slim_handle_lock((slim_handle)in_arg);
		proc = iself->filecontrolbrowseproc;
		proc_arg = iself->filecontrolbrowseproc_arg;
		
		TBrowserLib_Suspend(iself->browserLib);

		if (proc)
		{
			ret = (*proc)((slim_handle)in_arg, proc_arg, in_control);
		}
		if (ret == slim_false)
		{
			TBrowserLib_Resume(iself->browserLib);
		}

		slim_handle_unlock((slim_handle)in_arg);
	}
	
	return ret;
}
#ifdef STB_PATCHES_169
TColor gTextColor = SLIM_COLOR_WHITE;
TColor gBackgroundColor = SLIM_COLOR_BLUE;

void EBL_setFocusColor(hEBL self, TColor in_text_color, TColor in_bg_color)
{
	gTextColor = in_text_color;
	gBackgroundColor = in_bg_color;

	if(gBackgroundColor == gTextColor){
		SLIM_DP(("EBL_setFocusColorFocus :: WARNING! Same color used for text and background... Set to default values"));
		gTextColor = SLIM_COLOR_WHITE;
		gBackgroundColor = SLIM_COLOR_BLUE;
	}
}
#endif /* STB_PATCHES_169 */

static void EBL_getFocusColor(TPageEditor *self, slim_pix in_inline_pix,
										TColor *out_text_color, TColor *out_bg_color)
{
#ifdef STB_PATCHES_169
	TEditorItem_Inline *inline_item;

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);

	if (TPageEditor_BrowserPref(self)->fHighlightLinkFocused){
		*out_text_color = gTextColor;
		*out_bg_color = gBackgroundColor;
	}
	else
		*out_bg_color = SLIM_COLOR_TRANSPARENT;

	TPageEditor_UnlocateItem(self, in_inline_pix);
#endif /* STB_PATCHES_169 */
}

/*
static void EBL_getFocusColorFocus(TPageEditor *self, slim_pix in_inline_pix,
										TColor *out_text_color, TColor *out_bg_color)
{}
*/

static slim_bool EBL_WMLDoButtonAdd(TAWSPane in_pane, slim_char *in_label,
										 slim_int in_len, slim_int in_charset,
										 slim_int in_type, slim_bool in_optional,
										 slim_pix in_target)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support = 0;
	sEBL* iself;
	hEBL self;
	TWave* wave;
	TWnd desktop;
	EBL_onWMLButtonsType proc;
	void* proc_arg;
	sEBLWMLButtonEvent event;

	wave = TWnd_Wave((TWnd)in_pane);
	desktop = TWave_ActiveDesktopWnd(wave);
	self = (hEBL)TWnd_UserData(desktop);

	iself = (sEBL *)slim_handle_lock(self);
	proc = iself->wmlbuttonsproc;
	proc_arg = iself->wmlbuttonsproc_arg;
	iself->fWMLButtonsCount++;
	slim_handle_unlock(self);

	if (in_optional)
	{	
		return slim_true;
	}

	support = TPaneCompo_WMLSupport(in_pane);

	if(!support){
		support = WMLSupport_New(in_pane);
		if(!support)
			return slim_false;
		TPaneCompo_SetWMLSupport(in_pane, support);
	}
	if (proc)
	{
		event.fID = EBL_E_WML_BUTTONS_ADD;
		event.fLabel = in_label;
		event.fLen = in_len;
		event.fType = in_type;
		event.fArg = (slim_int)in_pane;
		event.fOptional = in_optional;
		(*proc)(self, proc_arg, &event);
	}
	return TWMLSupport_DoButtonAdd(support, in_pane, in_label, in_len, in_charset, in_type, in_optional, in_target);
#else
	return slim_false;
#endif
}

static void EBL_WMLDoButtonRemoveAll(TAWSPane in_pane)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;
	sEBL* iself;
	hEBL self;
	TWave* wave;
	TWnd desktop;
	EBL_onWMLButtonsType proc;
	void* proc_arg;
	sEBLWMLButtonEvent event;

	wave = TWnd_Wave((TWnd)in_pane);
	desktop = TWave_ActiveDesktopWnd(wave);
	self = (hEBL)TWnd_UserData(desktop);

	iself = (sEBL *)slim_handle_lock(self);
	proc = iself->wmlbuttonsproc;
	proc_arg = iself->wmlbuttonsproc_arg;
	iself->fWMLButtonsCount = 0;
	slim_handle_unlock(self);

	support = TPaneCompo_WMLSupport(in_pane);
	if(support){
		TWMLSupport_Delete(support);
		TPaneCompo_SetWMLSupport(in_pane, slim_nil);
	}
	if (proc)
	{
		event.fID = EBL_E_WML_BUTTONS_DELETEALL;
		event.fArg = (slim_int)in_pane;
		(*proc)(self, proc_arg, &event);
	}
#endif
}

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
static slim_bool EBL_ScrollBarIsDragging(hEBL self, slim_int in_x, slim_int in_y)
{
	sEBL *iself = slim_nil;
	TPLPlate target = slim_nil;
	slim_bool ret = slim_false;
	TPL *pl = slim_nil;
	TAWSEventListener listener;

	sEBLPanel *ipanel = slim_nil;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
#ifdef SLIM_CONFIG_USE_PLATE

	slim_memset(&listener, 0, sizeof(TAWSEventListener));

#ifdef EBL_USE_EVENTLISTENER
	slim_memcpy(&listener, &ipanel->fAWSEventListenerMouse, sizeof(TAWSEventListener));
#else
	TAWSPaneEventListener_Initialize(&listener, TBrowserWindow_RootPane(ipanel->bw));
#endif
	pl = PLEvent_GetPL(&listener);
	target = TPL_GetMouseTargettingCompo(pl);

	if (slim_nil != target)
	{
		ret = TPLScrollBar_IsDragging(target);
	}
#endif
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return ret;
}

static slim_bool EBL_ScrollBarIsMouseDown(hEBL self, slim_int in_x, slim_int in_y)
{
	sEBL *iself = slim_nil;
	sEBLPanel *ipanel = slim_nil;
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef EBL_USE_EVENTLISTENER
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowserPane *brpane = slim_nil;*/
#else
	TBrowserPane *brpane = slim_nil;
#endif
#endif
#endif
	TPWSContext *pws_context = slim_nil;
	TAWSPane pws_pane;
	TPLPlate capturing, target_parent;
	TPLPlate target = slim_nil;
	slim_bool ret;
	TAWSEventListener listener;
	slim_bool is_child_pane;

	ret = slim_false;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	slim_memset(&listener, 0, sizeof(TAWSEventListener));
	
#ifdef SLIM_CONFIG_USE_PLATE
	pws_context = TBrowserWindow_GetPWSContext(ipanel->bw);
	pws_pane = TPWSContext_GetPWSPaneByXY(pws_context, in_x, in_y);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPWSPane_GetBrowserPane(pws_pane);
#else
	brpane = TPWSPane_GetBrowserPane(pws_pane);
#endif
#else
	brpane = TBrowserWindow_RootPane(ipanel->bw)
#endif

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef EBL_USE_EVENTLISTENER
	slim_memcpy(&listener, &ipanel->fAWSEventListenerMouse, sizeof(TAWSEventListener));
#else
	TAWSPaneEventListener_Initialize(&listener, brpane);
#endif
	capturing = PLEvent_GetCapturing(&listener);
	if (capturing)
	{
		if (TPLPlate_IsPane(capturing))
		{
			target_parent = capturing;
			target = slim_nil;
		}
		else
		{
			target_parent = TPLPlate_GetParent(capturing);
			target = capturing;
		}
		SLIM_ASSERT(TPLPlate_IsClassId(target_parent, PLATE_CLASSID_PANE));
		is_child_pane = (TPLPane_IsRoot(target_parent)) ? slim_false : slim_true;
	}
	else
	{
		is_child_pane = slim_false;
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
		target = PLEvent_GetTargetByXY(&listener, in_x, in_y, slim_false);
#else
		target = PLEvent_GetTargetByXY(&listener, in_x, in_y);
#endif
		SLIM_ASSERT(target);
		if (TPLPlate_IsPane(target)) 
		{
			if (!TPLPane_IsRoot(target)) 
			{
				is_child_pane = slim_true;
			}
		}
	}
	if(!is_child_pane)
	{
		if(target && (PLATE_CLASSID_SCROLLBAR == TPLPlate_GetClassId(target)))
			ret = slim_true;
	}
	TAWSEventListener_Finalize(&listener);
#endif

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return ret;
}


static void 
EBL_HandleSwiftNavi(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	sEBL		*iself;
	sEBLPanel	*ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if ((in_x) || (in_y > 0))
	{
		switch (in_event_type)
		{
			case SLIM_EVENT_MOUSEDOWN:
			{
				iself->swiftX = in_x;
				iself->swiftY = in_y;
				if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
				{
					iself->fSwiftActive = slim_false;
				}
				else
				{
					iself->fSwiftActive = slim_true;
				}
				break;
			}
			case SLIM_EVENT_MOUSEUP:
			case SLIM_EVENT_MOUSEMOVE:
			{
				if (iself->fSwiftActive )/*&& !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
				{
					slim_int dx = 0, dy = 0;
					slim_int acclerate_limit = 0;
					
					dx = iself->swiftX - in_x;
					dy = iself->swiftY - in_y;
					acclerate_limit = iself->fAcclerateLimit;

					if (acclerate_limit <= 0)
					{
						acclerate_limit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
					}
					
					if (SLIM_ABS(dx) > iself->fStartMovePix || SLIM_ABS(dy) > iself->fStartMovePix)
					{
						TBrowserLib_SwiftNaviAccelerate(iself->browserLib, ipanel->bw, dx/acclerate_limit, dy/acclerate_limit);
					}
					else
					{
						if (TBrowserLib_SwiftNaviIsActive(iself->browserLib))
						{
							TBrowserLib_SwiftNaviBrake(iself->browserLib);
						}
					}	
				}

				if (SLIM_EVENT_MOUSEUP == in_event_type)
				{
					iself->fSwiftActive = slim_false;
				}
				break;
			}
			default:
			{
				break;
			}
		}
	}

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

#endif
}

static void 
EBL_HandleSmoothDrag(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	sEBL	*iself;

	iself = slim_handle_lock(self);

	switch (in_event_type)
	{
		case SLIM_EVENT_MOUSEMOVE:
		{
			slim_int dx, dy;
			
			if (iself->fSmoothDragActive)/* && !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
			{
				if (iself->fSmoothDragActive)
				{
					dx = iself->fSmoothDragStartX - in_x;
					dy = iself->fSmoothDragStartY - in_y;
					iself->fSmoothDragStartX = in_x;
					iself->fSmoothDragStartY = in_y;

					if (iself->fSmoothDragDestX != in_x || iself->fSmoothDragDestY != in_y)
					{
						sEBLPanel	*sPanel;

						sPanel = slim_handle_lock(iself->currentpanel);
						iself->fSmoothDragDestX = in_x;
						iself->fSmoothDragDestY = in_y;
						SLIM_DP(("smooth drag in_x=%d, in_y=%d, dx=%d, dy=%d", in_x, in_y, dx, dy));
						EBLPanel_scrollBy(iself->currentpanel, dx, dy);
#ifdef SLIM_CONFIG_USE_PLATE
						if (TBrowserWindow_IsPlateMode(sPanel->bw)) {
							TPWSContext_NotifyUpdate(sPanel->bw->fPlateWindowContext);
						}
#endif
						slim_handle_unlock(iself->currentpanel);
					}
				}
			}
			/*
			else
			{
				iself->fSmoothDragActive = slim_false;
			}*/

			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
			if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
			{
				iself->fSmoothDragActive = slim_false;
			}
			else
			{
				iself->fSmoothDragActive = slim_true;
			}
			iself->fSmoothDragStartX = in_x;
			iself->fSmoothDragStartY = in_y;
			iself->fSmoothDragDestX = in_x;
			iself->fSmoothDragDestY = in_y;

			break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			iself->fSmoothDragActive = slim_false;
			break;
		}
		default:
			break;
	}

	slim_handle_unlock(self);

#endif
}

static void 
EBL_HandleSmartNavi(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	slim_int dx = 0;
	slim_int dy = 0;
	sEBL		*iself;
	sEBLPanel	*ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	switch (in_event_type)
	{
		case SLIM_EVENT_MOUSEMOVE:
		{
			if (iself->fSmoothDragActive)/*&& !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
			{
				if (iself->fSmoothDragActive)
				{
					dx = iself->fSmoothDragStartX - in_x;
					dy = iself->fSmoothDragStartY - in_y;
					iself->fSmoothDragStartX = in_x;
					iself->fSmoothDragStartY = in_y;

					if (iself->fSmoothDragDestX != in_x || iself->fSmoothDragDestY != in_y)
					{
						sEBLPanel	*sPanel;


						iself->fSmoothDragDestX = in_x;
						iself->fSmoothDragDestY = in_y;

						if (!iself->fSwiftActive)
						{
							sPanel = slim_handle_lock(iself->currentpanel);
							EBLPanel_scrollBy(iself->currentpanel, dx, dy);
#ifdef SLIM_CONFIG_USE_PLATE
							if (TBrowserWindow_IsPlateMode(sPanel->bw)) {
								TPWSContext_NotifyUpdate(sPanel->bw->fPlateWindowContext);
							}
#endif					
							slim_handle_unlock(iself->currentpanel);
						}
					}
				}
			}
			else
			{
				iself->fSmoothDragActive = slim_false;
				iself->fSwiftActive = slim_false;
			}
			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
			if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
			{
				iself->fSmoothDragActive = slim_false;
			}
			else
			{
				iself->fSmoothDragActive = slim_true;
			}
			iself->fSmoothDragStartX = in_x;
			iself->fSmoothDragStartY = in_y;
			iself->fSmoothDragDestX = in_x;
			iself->fSmoothDragDestY = in_y;

			iself->swiftX = in_x;
			iself->swiftY = in_y;

			iself->fSmartNaviTickTime = slimGetTickCountPeer();

			if (iself->fSwiftActive)
			{
				if (TBrowserLib_SwiftNaviIsActive(iself->browserLib))
				{
					TBrowserLib_SwiftNaviBrake(iself->browserLib);
				}
				iself->fSwiftActive = slim_false;
			}
			break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			slim_int time_count = slimGetTickCountPeer();
			slim_int time_gap = time_count - iself->fSmartNaviTickTime;
			slim_int acclerate_limit = 0;

			if (iself->fSmartNaviStartTime <= 0)
			{
				iself->fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;
			}
	
			if (time_gap < iself->fSmartNaviStartTime && !EBL_ScrollBarIsDragging(self, in_x, in_y))
			{
				/* start swift navigation */
				dx = iself->swiftX - in_x;
				dy = iself->swiftY - in_y;
				acclerate_limit = (iself->fAcclerateLimit>0) ? iself->fAcclerateLimit : EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;

				if (0 != dx || 0 != dy)
				{
					TBrowserLib_SwiftNaviAccelerate(iself->browserLib, ipanel->bw, dx/acclerate_limit, dy/acclerate_limit);
					iself->fSwiftActive = slim_true;
				}
			}
			else
			{
				iself->fSwiftActive = slim_false;
			}

			iself->fSmoothDragActive = slim_false;
			break;
		}
		default:
			break;
	}

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

#endif
}
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */

#ifdef SLIM_CONFIG_USE_SVG

static TSVGTextDrawFont NFTextDraw_FindFontProc(TSVGTextDraw* self,
												TSVGTextDrawContext in_ctx,
												slim_char* in_family,
												TFontStyle* in_style,
												slim_int in_charset,
												slim_int *out_actual_font_size)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabase *db;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	db = TBrowserPane_AWSFontDatabase(pane);
	sz = TFontDatabase_GetActualFontSize(db, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(db, in_family, in_style, sz, in_charset);
	*out_actual_font_size = sz;
	return (TSVGTextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#else
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	sz = TFontDatabase_GetActualFontSize(window->fAWSInterface->fFontDatabase, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(window->fAWSInterface->fFontDatabase, in_family, in_style, sz, in_charset);
	*out_actual_font_size = sz;
	return (TSVGTextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#endif
}

static void 
NFTextDraw_ForgetFontProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSForgetFont(pane, (TAWSFont)in_font);
}

static void
NFTextDraw_GetFontMetricsProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_int in_actual_font_size, TFontMetrics *out_metrics)
{
	TFontMetricsInfo info;
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSGetFontMetricsInfo(pane, (TAWSFont)in_font, &info);

	out_metrics->fAscent  = info.fAscent;
	out_metrics->fDescent = info.fDescent;
	if (info.fHeight >= 0)
		out_metrics->fHeight = info.fHeight;
	else
		out_metrics->fHeight = in_actual_font_size;
	/* SVG does not use these */
	out_metrics->fMinWidth = out_metrics->fMaxWidth = 0; 
}



static slim_int
NFTextDraw_GetTextWidthProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	return TBrowserPane_AWSGetCharsWidth(pane, (TAWSFont)in_font, in_s, in_len, in_charset);
}

void nf3_DrawScreenText(TAWSPane in_pane, void* out_bitmap, slim_int in_rowbytes, slim_int in_pixmap_type, slim_int in_x, slim_int in_y, slim_char* in_text, slim_int in_len, TColor in_color, TAWSFont in_font, TRect *in_clip_rect, slim_int in_charset);

static void
NFTextDraw_DrawTextToPixelMapProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TWWWPixelMap *out_pixmap, TSVGTextDrawFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	TBrowserPane	*pane;
	TRect			r, dest_r;
	void			*bitmap;
	slim_int		rowbytes;
	slim_int		pixmap_type;
	slim_opaque		context = (slim_opaque)1;

	pane = (TBrowserPane*)in_ctx;

#ifdef SLIM_CONFIG_USE_PLATE

	pixmap_type = out_pixmap->fPixelMapType;
	TRect_SetXYWH(&r, in_x, in_y, in_width, in_height);
	TRect_SetXYWH(&dest_r, 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	TRect_IntersectRect(&r, &dest_r, &r);
	rowbytes = out_pixmap->fRowBytes;
	bitmap = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	waveDrawScreenTextPeer(context, bitmap, rowbytes, in_x, in_y, in_s, in_len, in_color, WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font), &r);
 
	TWWWPixelMap_UnlockPixel(out_pixmap);
#else
	/*SMIL_DrawTextToPixelMap(TBrowserPane_AWSPane(pane), out_pixmap, (TAWSFont)in_font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color);*/
#endif
}


void EBL_setSVGCallbacks(hEBL self)
{
	sEBL	*iself;

	iself = slim_handle_lock(self);

	slim_memset(&iself->fSVGPref, 0, sizeof(TNFTextDraw));
	iself->fSVGTextDraw.fBase.fFindFontProc = NFTextDraw_FindFontProc;
	iself->fSVGTextDraw.fBase.fForgetFontProc = NFTextDraw_ForgetFontProc;
	iself->fSVGTextDraw.fBase.fGetTextWidthProc = NFTextDraw_GetTextWidthProc;
	iself->fSVGTextDraw.fBase.fGetFontMetricsProc = NFTextDraw_GetFontMetricsProc;
	iself->fSVGTextDraw.fBase.fDrawTextToPixelMapProc = NFTextDraw_DrawTextToPixelMapProc;

	slim_handle_unlock(self);
}

#endif /* SLIM_CONFIG_USE_SVG */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
static void
EBL_externalAddFavorite(slim_opaque in_userdata, slim_char *in_url, slim_int in_url_len, slim_char *in_title, slim_int in_title_len, slim_int in_charset)
{
}

static slim_int
EBL_externalBindNotifyNew(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata)
{
	return SLIM_E_OK;
}

static void
EBL_externalBindNotifyDelete(slim_opaque in_userdata)
{
}

static void
EBL_setDOMExternalInterface(TDOMBindExternalInterface *out_external_if)
{
	slim_memset(out_external_if, 0, sizeof(TDOMBindExternalInterface));
	out_external_if->fNotifyNewProc = EBL_externalBindNotifyNew;
	out_external_if->fNotifyDeleteProc = EBL_externalBindNotifyDelete;
	out_external_if->fAddFavoriteProc = EBL_externalAddFavorite;
}
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */


static void EBL_notifyVPState(TBrowserLib *self, TBrowserWindow *in_window,
								   slim_int in_x, slim_int in_y, slim_int in_shape,
								   slim_bool in_show)
{
	hEBL								ebl = 0;
	sEBL								*iebl = slim_nil;
	hEBLPanel							panel = 0;
	EBL_onVirtualPointerStateInfoType	proc = 0;

	ebl = (hEBL)self->fUserData;
	panel = (hEBLPanel)in_window->fUserData;

	if (ebl)
	{
		iebl = slim_handle_lock(ebl);
		proc = iebl->virtualpointerproc;

		if (proc)
		{
				(*proc)(panel, iebl->virtualpointerproc_arg, in_window, in_x, in_y, in_shape, in_show);	
		}

		slim_handle_unlock(ebl);
	}
}

void EBL_recoverMemory(TBrowserMain *in_self, slim_int in_flag)
{
	sEBL* iself;
	EBL_onRecoverMemoryType proc;
	void* proc_arg;
	TBrowserLib *lib;

	lib = (TBrowserLib *)in_self->fUserData;
	iself = (sEBL *)slim_handle_lock((slim_handle)lib->fUserData);
	proc = iself->recoveryproc;
	proc_arg = iself->recoveryproc_arg;
	if (proc)
	{
		(*proc)(proc_arg,in_flag);
	}

	slim_handle_unlock((slim_handle)lib->fUserData);
}

#ifdef STB_PATCHES_123
slim_int EBL_loadFileToBuffer(hEBL self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len)
{
	slim_int		ret = SLIM_E_OK;
	slim_int		filehandle;
	slim_int		iPartRead = -1, bufSize = 512, iRead = 0;
	slim_byte		*buffer = slim_nil;
	slim_byte		*buffer2 = slim_nil;
	slim_bool		allocated = slim_false;

	filehandle = slimFileOpenPeer(in_file, SLIM_STREAM_READ);
	if (filehandle != 0)
	{
		if (out_buffer)
		{
			/* buffer was already allocated */
			buffer = out_buffer;
			bufSize = *inout_buffer_len;
		}
		else
		{
			/* buffer was not allocated, just deliver length of file */
			buffer = (slim_char *)slim_memory_alloc(bufSize);
			allocated = slim_true;
		}

		if (buffer)
		{
			iPartRead = 1;
			while (iPartRead > 0)
			{
				iPartRead = slimFileReadPeer(filehandle, buffer + iRead, bufSize - iRead);
				iRead += iPartRead;

				if (iRead == bufSize && allocated)
				{
					bufSize += 1024;
					buffer2 = slim_memory_realloc(buffer, bufSize);
					buffer = buffer2;

					if (!buffer)
					{
						/* no memory */
						ret = SLIM_E_GENERIC;
						break;
					}
				}
			}

			/* Free memory if allocted */
			if (allocated && buffer)
			{
				slim_memory_free(buffer);
			}
		}

		slimFileClosePeer(filehandle);
	}

	if (inout_buffer_len)
	{
		*inout_buffer_len = iRead;
	}

	return ret;
}

slim_int EBL_getFileLength(hEBL self, slim_char *in_file)
{
	slim_int	length = 0;

#if 0/*ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER*/

	slim_stat		fileStat;
	slim_memset(&fileStat, 0, sizeof(slim_stat));
	slimFileSystemStatPeer(in_file, &fileStat);

	if (fileStat.fSize > 0)
	{
		length = fileStat.fSize;
	}

#else

	slim_int ret = SLIM_E_OK;

	ret = EBL_loadFileToBuffer(self, in_file, slim_nil, &length);

	if (ret != SLIM_E_OK)
	{
		/* error occurs */
		length = 0;
	}

#endif

	return length;
}

#else /* !STB_PATCHES_123 */
slim_int EBL_Settings_loadFileToBuffer(hEBL self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len)
{
	slim_int		ret = SLIM_E_OK;
	slim_int		filehandle;
	slim_int		iPartRead = -1, bufSize = 512, iRead = 0;
	slim_byte		*buffer = slim_nil;
	slim_byte		*buffer2 = slim_nil;
	slim_bool		allocated = slim_false;

	filehandle = slimFileOpenPeer(in_file, SLIM_STREAM_READ);
	if (filehandle != 0)
	{
		if (out_buffer)
		{
			/* buffer was already allocated */
			buffer = out_buffer;
			bufSize = *inout_buffer_len;
		}
		else
		{
			/* buffer was not allocated, just deliver length of file */
			buffer = (slim_char *)slim_memory_alloc(bufSize);
			allocated = slim_true;
		}

		if (buffer)
		{
			iPartRead = 1;
			while (iPartRead > 0)
			{
				iPartRead = slimFileReadPeer(filehandle, buffer + iRead, bufSize - iRead);
				iRead += iPartRead;

				if (iRead == bufSize && allocated)
				{
					bufSize += 1024;
					buffer2 = slim_memory_realloc(buffer, bufSize);
					buffer = buffer2;

					if (!buffer)
					{
						/* no memory */
						ret = SLIM_E_GENERIC;
						break;
					}
				}
			}

			/* Free memory if allocted */
			if (allocated && buffer)
			{
				slim_memory_free(buffer);
			}
		}

		slimFileClosePeer(filehandle);
	}

	if (inout_buffer_len)
	{
		*inout_buffer_len = iRead;
	}
	
	return ret;
}

slim_int EBL_getFileLength(hEBL self, slim_char *in_file)
{
	slim_int	length = 0;

#ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER

	slim_stat		fileStat;
	slim_memset(&fileStat, 0, sizeof(slim_stat));
	slimFileSystemStatPeer(in_file, &fileStat);

	if (fileStat.fSize > 0)
	{
		length = fileStat.fSize;
	}

#else
	
	slim_int ret = SLIM_E_OK;

	ret = EBL_Settings_loadFileToBuffer(self, in_file, slim_nil, &length);

	if (ret != SLIM_E_OK)
	{
		/* error occurs */
		length = 0;
	}

#endif	

	return length;
}
#endif /* STB_PATCHES_123 */

#ifdef STB_PATCHES_132
void EBL_SetPluginsFocusable( hEBL self )
{
	TBrowser* browser = NULL;
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	if ( iself && iself->browserLib )
		browser = iself->browserLib->fBrowser;

	if ( browser )
	{
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
		/*	This Flag has to be set after the Plug-in registration: TNSPlugin_RegisterXXXXClass() */
		browser->fPageDepotClass.fFlag |= SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE;
#else
		TBrowser_Sup_EnablePluginFocus(browser);
		TBrowser_Sup_EnableUnsupportedPluginNotification(browser);

#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES */
#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH */
	}
	slim_handle_unlock(self);
}
#endif /* STB_PATCHES_132 */


#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
slim_bool TDOMExt_RegisterPlugins(TNSPlugin *self);
#endif
#endif /* SLIM_CONFIG_USE_HBBTV */


#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
#include <slim/slim.h>
#include <sdk/sup/focushdl.h>
#include <sdk/sup/focuscol.h>
#include <sdk/sup/focusanc.h>
#include <sdk/sup/certutil.h>
#include <sdk/sup/plgunsup.h>
#include <sdk/sup/supplug.h>
#include <sdk/sup/nettv.h>
#include <sdk/sup/brvisit.h>
#include <sdk/sup/brauth.h>
#include <sdk/sup/panescrl.h>
#include <sdk/sup/imagemap.h>
#include <slim/nf/browser/brwptr.h>
#include <slim/nf/browser/brwplvp.h>
#ifdef WIN32
#include <iplayer/wv_peer_cert_file.h>
#else
#include <peer/wv_peer_cert_file.h>
#endif

static void
standardbrowsercustomize_releasecertfiledatalist(TPtrList *in_list)
{
	slim_pix pix;
	TCertFileData *data;

	if (slim_nil == in_list) {
		return;
	}

	pix = TPtrList_First(in_list);
	while (slim_pix_nil != pix) {
		data = (TCertFileData*)TPtrList_GetItem(in_list, pix);
		SLIM_ASSERT(slim_nil != data);
		appExReleaseCertFileDataPeer(data);
		pix = TPtrList_Next(in_list, pix);
	}
	TPtrList_Finalize(in_list);
}

static slim_int
StandardBrowser_GetCertFileDataList(slim_int in_cert_type, slim_int in_enc_type, TPtrList *out_list, slim_opaque in_commandline)
{
	TCertFileData *data = slim_nil;
	slim_int result;
	slim_int count;
	slim_int i;

	if (slim_nil == out_list) {
		SLIM_DP(("appExGetCertFileDataPeer(): error - invalid argument"));
		return SLIM_E_INVAL;
	}

	TPtrList_Initialize(out_list);

	count = appExCertFileLengthPeer(in_cert_type, in_enc_type, in_commandline);
	if (count <= 0) {
		SLIM_ASSERT(0 == count);
		return SLIM_E_OK;
	}

	for (i=0; i < count; ++i) {
		result = appExGetCertFileDataPeer(i, in_cert_type, in_enc_type, &data, in_commandline);
		if (SLIM_E_OK != result) {
			goto error_exit;
		}
		TPtrList_Append(out_list, data);
	}

	return SLIM_E_OK;

error_exit:
	standardbrowsercustomize_releasecertfiledatalist(out_list);
	return result;
}

static void
standardbrowsercustomize_setuplocalclientcert(TCertList in_list, slim_opaque in_commandline)
{
	TPxImportMgr *mgr = slim_nil;
	slim_int result;
	TPtrList cert_list;
	TCertFileData *data = slim_nil;
	slim_pix pix;
	slim_bool checked_password;

	result = StandardBrowser_GetCertFileDataList(SLIM_CERT_FILE_TYPE_CLIENT, SLIM_CERT_FILE_ENCODE_TYPE_PKCS12, &cert_list, in_commandline);
	if (SLIM_E_OK != result) {
		SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - StandardBrowser_GetCertFileDataList()=%d", result));
		return;
	}
	if (0 == TPtrList_Length(&cert_list)) {
		SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): there isn't client certificate"));
		standardbrowsercustomize_releasecertfiledatalist(&cert_list);
		return;
	}

	mgr = PxImportMgr_New(SLIM_PX_IMPORTMGR_TYPE_P12);
	if (slim_nil == mgr) {
		SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - PxImportMgr_New()"));
		goto error_exit;
	}
	pix = TPtrList_First(&cert_list);
	while (slim_pix_nil != pix) {
		data = (TCertFileData*)TPtrList_GetItem(&cert_list, pix);
		SLIM_ASSERT(slim_nil != data);

		if (slim_nil != data) {
			if (!TPxImportMgr_Start(mgr, data->fData, data->fDataLength)) {
				SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - TPxImportMgr_Start()"));
				goto error_exit;
			}
			TPxImportMgr_SetCertList(mgr, in_list);

			checked_password = slim_false;
			do {
				result = TPxImportMgr_Progress(mgr);
				switch (result) {
				case SLIM_PX_E_NEED_PASSWORD:
					if (slim_false == checked_password) {
						TString pass;
						slim_bool ret;

						pass = String_NewSS(data->fPassword, data->fPasswordLength);
						if (slim_nil != pass) {
							ret = TPxImportMgr_SetPassword(mgr, TString_Lock(pass), TString_Length(pass));
							TString_Unlock(pass);
							TString_Delete(pass);
							if (!ret) {
								SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - TPxImportMgr_SetPassword()"));
								result = SLIM_E_GENERIC;
								goto error_exit;
							}
							result = SLIM_E_WOULDBLOCK;
						} else {
							SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - String_NewSS()"));
							result = SLIM_E_INVAL;
						}
						checked_password = slim_true;
					} else {
						SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): error - invalid password."));
						result = SLIM_E_GENERIC;
					}
					break;
				case SLIM_PX_E_NEED_CONFIRM:
					{
/*
						TCertList list;
						slim_int verify_result;

						list = TPxImportMgr_ExtractedCertList(mgr);
						 verify_result = TPxImportMgr_VerificationResults(mgr);
						 TODO: check results from the verification 
*/
						TPxImportMgr_Confirm(mgr, slim_true);
						result = SLIM_E_WOULDBLOCK;
					}
					break;
				default:
					break;
				}
			} while (SLIM_E_WOULDBLOCK == result);
			TPxImportMgr_End(mgr);
		}
		pix = TPtrList_Next(&cert_list, pix);
	}

	TPxImportMgr_Delete(mgr);
	standardbrowsercustomize_releasecertfiledatalist(&cert_list);
	return;

error_exit:
	SLIM_DP(("standardbrowsercustomize_setuplocalclientcert(): Failed to import cert."));
	if (slim_nil != mgr) {
		TPxImportMgr_Delete(mgr);
	}
	standardbrowsercustomize_releasecertfiledatalist(&cert_list);
	return;
}

static void 
standardbrowsercustomize_setuplocalrootcert(TCertList in_list, slim_opaque in_commandline)
{
	slim_int result;
	TPtrList cert_list;
	slim_pix pix;
	TCertFileData *data = slim_nil;
	TCertListImportInfo info;

	result = StandardBrowser_GetCertFileDataList(SLIM_CERT_FILE_TYPE_ROOT, SLIM_CERT_FILE_ENCODE_TYPE_DER, &cert_list, in_commandline);
	if (SLIM_E_OK != result) {
		SLIM_DP(("standardbrowsercustomize_setuplocalrootcert(): error - StandardBrowser_GetCertFileDataList()=%d", result));
		return;
	}
	if (0 == TPtrList_Length(&cert_list)) {
		SLIM_DP(("standardbrowsercustomize_setuplocalrootcert(): there isn't root certificate"));
		standardbrowsercustomize_releasecertfiledatalist(&cert_list);
		return;
	}

	pix = TPtrList_First(&cert_list);
	while (slim_pix_nil != pix) {
		data = (TCertFileData*)TPtrList_GetItem(&cert_list, pix);
		SLIM_ASSERT(slim_nil != data);

		if (slim_nil != data) {
			slim_memset(&info, 0, sizeof(TCertListImportInfo));
			info.fStoreType = SLIM_CERT_STORE_TYPE_MEM;
			info.fCertType = SLIM_CERT_TYPE_ROOT;
			info.fRecFlag = SLIM_CDBREC_FLAG_TRUST_FOR_ALL;
			info.fName = slim_nil;
			info.fDERCert = data->fData;
			info.fDERCertLen = data->fDataLength;
			info.fDERPrKey = slim_nil;
			info.fDERPrKeyLen = 0;
			TCertList_ImportCert(in_list, &info, slim_true);
		}
		pix = TPtrList_Next(&cert_list, pix);
	}
	standardbrowsercustomize_releasecertfiledatalist(&cert_list);
}

extern TWave_Event_ClearAllEvent(TWave*);
void EBL_abortCurrentWindow(hEBL self)
{
	TWave *wave;
	sEBL *iself = slim_handle_lock(self);
	TBrowser *browser;
	TBrowserWindow *bw;
	slim_int num;

	if (!self) {
		return;
	}

	wave = EBL_getWave(self);
	browser = EBL_getBrowser(self);
	bw = EBLPanel_getBrowserWindow(iself->currentpanel);;
	num = TBrowser_CommandNum(browser);

	TWave_Event_ClearAllEvent(wave);
	TBrowserWindow_Abort(bw, SLIM_PANE_ABORT_CONTENT);
	if (num > 0) {
		TBrowserCommand peek_cmd;
		TBrowserCommand *pCommand;
		slim_int no;

		for (no=num-1;no>=0;no--) {
			if (!TBrowser_CommandPeek(browser, no, &peek_cmd)){
				continue;
			}
			if (peek_cmd.fCommandID != SLIM_BRCOMMAND_QUERY_SETLOCATION &&
				peek_cmd.fCommandID != SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL) {
				continue;
			}
			pCommand = TBrowser_CommandFetch(browser, no);
			if (pCommand && !TBrowserCommand_IsTidied(pCommand)) {
				TBrowserCommand_Abort(pCommand);
				TBrowserCommand_Finalize(pCommand);
			}
		}
	}
}


#endif /* SLIM_CONFIG_WEB_MODE_IPLAYER */


/*****************************************************************************
 *	API
 *****************************************************************************/
hEBL EBL_initialize(void* pd, EBL_onSetTimerType timerproc,
							 void* timerprocarg,
							 EBL_onCommandType precommandproc,
							 EBL_onCommandType postcommandproc,
							 sEBLEnvironmentPrefs in_envPrefs,
							 void* in_arg)
{
	sEBL					*iself;
	hEBL					self = slim_nil;
	void						*heap = slim_nil;
	TRect						rect;
	TWnd						desktop;
	slim_int					pixelmap_type, pixelmap_typeA;
	TPWSGlobalContext			*pws_gctx;
	slim_bool					wirelessprofile = slim_false;
	TBrowserPrefSet				browserSet;
	sEBLPrefSet			EBLSet;
	slim_int					retIni = SLIM_E_GENERIC;
	slim_int					retInit = SLIM_E_GENERIC;
	slim_bool					ret = slim_false;
	slim_bool					heapAllocated = slim_false;
	TMIMEInfoClass				*mime_class;

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TDOMBindExternalInterface external_if;
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
#ifdef STB_PATCHES_172
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	TBrowserPref	pref;
#endif /*SLIM_CONFIG_USE_USERSCRIPT*/
#endif /*STB_PATCHES_172*/
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

	if (in_envPrefs.heap)
	{
		if (in_envPrefs.heapSize > 0)
		{
			heap = in_envPrefs.heap;
		}
	}
	else
	{
		if (in_envPrefs.heapSize <= 0)
		{
			in_envPrefs.heapSize = 5 * 1024 * 1024;
		}
		if (in_envPrefs.mallocProc)
		{
			heap = in_envPrefs.mallocProc(in_envPrefs.heapSize);
			heapAllocated = slim_true;
		}
	}

	if (slim_nil != heap)
	{
#endif
		wirelessprofile = in_envPrefs.wirelessProfile;

		ret = EBL_initSlimWave(heap, in_envPrefs);
		if (ret)
		{
			self = slim_handle_alloc(sizeof(sEBL));
		}

		if (slim_nil != self)
		{
			iself = (sEBL *)slim_handle_lock(self);

			/* Tidy up EBL structure */
			slim_memset((void *)iself, 0, sizeof(sEBL));

			slim_memcpy((void *)&iself->envSettings, (void *)&in_envPrefs, sizeof(sEBLEnvironmentPrefs));
			iself->fEBLState = EBL_E_STATE_RUNNING;
			iself->fBrowserHeap = heap;
			iself->fHeapAllocated = heapAllocated;

			/* initialization of platform dependent stuff */
			EBLPorting_initialize(pd);
			waveGetPixelMapTypePeer((void *)1, &pixelmap_type, &pixelmap_typeA);

			iself->iIsMemmapOptional = in_envPrefs.memmap_optional;

			retInit = EBL_initInstance(self, pixelmap_type, pixelmap_typeA);
			if (SLIM_E_OK == retInit)
			{
				/* Change WML functions to use EBL WML procs */
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_PWSPATCH
				iself->fAWSInterface.fWMLDoButtonAddProc = EBL_WMLDoButtonAdd;
				iself->fAWSInterface.fWMLDoButtonRemoveAllProc
														 = EBL_WMLDoButtonRemoveAll;

				/* set static EBL functions */
				iself->fAWSInterface.fNotifyFocusProc = EBL_NotifyFocus;
#ifdef WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
				iself->fAWSInterface.fSetCursorProc = EBL_SetCursor;
#endif /* WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR */
#endif /* SLIM_CONFIG_USE_PWSPATCH */
#endif /* SLIM_CONFIG_USE_PLATE */
				iself->fScrollPositionProc = EBL_NotifyScrollPosition;

				iself->mallocproc = in_envPrefs.mallocProc;
				iself->freeproc = in_envPrefs.freeProc;
#ifdef SLIM_CONFIG_MOD_MEMORY
				iself->reallocproc = in_envPrefs.reallocProc;
#endif
				iself->settimerproc = timerproc;
				iself->settimerprocarg = timerprocarg;
				iself->precallback = precommandproc;
				iself->postcallback = postcommandproc;
				iself->callback_arg = in_arg;
				iself->fWirelessProfile = wirelessprofile;
				iself->fUpdateURLTitle = slim_false;
				iself->fSaveProgress = 0;

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
				iself->fSwiftNaviType = EBL_E_SWIFTNAVI_TYPES;
				iself->fSwiftActive = slim_false;
				iself->fSmoothDragActive = slim_false;
#endif

#ifdef EBL_USE_JAVASCRIPT_EXT
				iself->fNF3JSExtClassFactory.fClassArray = slim_nil;
#endif

				/* Initialize EBL event queue list */
				EBLList_initialize(&iself->fEBLEventQueueList, sizeof(TEvent));
				
#ifdef STB_PATCHES_SOP_WHITE_LIST
				/* Initialize EBL white files list */
				EBLList_initialize(&iself->fEBLWhiteFilesPagesList, sizeof(TURLString));
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
				/* Initialize EBL white files list */
				EBLList_initialize(&iself->fEBLBlackFilesPagesList, sizeof(TURLString));
				iself->fBlackListEnabled=slim_false;			
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
				EBLList_initialize(&iself->fEBLCookieList, sizeof(THTTPCookieEntry));
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

				/* Initialize EBL panel list */
				EBLList_initialize(&iself->fEBLPanelList, sizeof(hEBLPanel));

				TWave_PaneCompo_SetClassStyle(&iself->fWave,
											  (TPaneCompoStyle *)&cSlim_PaneCompoStyle);


				/* create BrowserLib */
				iself->browserLib = EBL_createBrowserLib(self);
				
				if (iself->browserLib)
				{
					/* registering focus color callback */
					iself->browserLib->fBrowser->fPageEditorClass.fGetFocusColor
												= EBL_getFocusColor;

					/* Set BrowserLib properties and callback functions */
					TBrowserLib_SetWakeUpCallBackProc(iself->browserLib,
													  EBL_WakeUpCallback);
					TBrowserLib_SetUIGuidanceProc(iself->browserLib,
												  NotifyUiGuidanceProc);

					iself->browserLib->fBrowser
						 ->fPageDepotClass.fCheckSpecialFileControlValueCallBack
						 = EBL_FileUploadCheckSpecialFile;

#ifdef SLIM_CONFIG_OBJECT_FOCUS		/*(wildcat 20100316)*/

#ifdef SDK_CONFIG_USE_POLYGON_FOCUS
					TBrowser_Sup_EnableFocusHighlight(iself->browserLib->fBrowser, slim_false);
#else /* SDK_CONFIG_USE_POLYGON_FOCUS */
	/*TBrowser_Sup_EnableFocusHighlight(iself->browserLib->fBrowser, slim_true);*/
	/*TBrowser_Sup_SetFocusColor(iself->browserLib->fBrowser, SDK_CONFIG_FOCUS_TEXT_COLOR, SDK_CONFIG_FOCUS_BACKGROUND_COLOR);*/
#endif /* SDK_CONFIG_USE_POLYGON_FOCUS */

#ifdef SDK_CONFIG_USE_UNSUPPORTED_PLUGIN
					TBrowser_Sup_EnableUnsupportedPluginNotification(iself->browserLib->fBrowser);
#endif
#ifdef SDK_CONFIG_USE_PLUGIN_FOCUS
					TBrowser_Sup_EnablePluginFocus(iself->browserLib->fBrowser);
#endif
#ifdef SDK_CONFIG_USE_NETTV
					TBrowser_Sup_UseNetTV(iself->browserLib->fBrowser);
#endif

#endif  /*SLIM_CONFIG_OBJECT_FOCUS*/
#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
					iself->browserLib->fBrowser->fDisableAppConsuming = slim_false;
#endif /* STB_PATCHES_DISABLE_APP_CONSUMING_KEY*/
#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
                    iself->browserLib->fBrowser->fDisableHistoryBlackList = slim_false;
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/
#ifdef EBL_USE_DRAWATONCE
					iself->browserLib->fBrowser->fApp = self;
					iself->browserLib->fBrowser->fSyncCommandhandler = EBL_SyncCommand; 
#endif

#ifdef EBL_USE_JAVASCRIPT_EXT
					iself->browserLib->fBrowser->fStartJsExthandler = EBL_StartJSExtCommand;
#endif
					pws_gctx = iself->browserLib->fBrowser->fPlateGlobalContext;
					TPWSGlobalContext_FileSelectControl_SetEnterProc
					(pws_gctx, EBL_PlateFileSelectControl, (slim_opaque)self);

#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					TBrowserLib_SetProperty(iself->browserLib,
											BROWSERLIB_PROPERTY_MOVE_PAGE_SCROLL,
											(slim_opaque)50);
					TBrowserLib_SetProperty(iself->browserLib,
											BROWSERLIB_PROPERTY_MOVE_SCROLL, 
											(slim_opaque)50);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					TBrowserLib_SetUserData(iself->browserLib,
											(slim_opaque)self);
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
					TBrowserLib_PlateVP_SetNotifyPointerStatesProc(iself->browserLib,
																   EBL_notifyVPState);
#endif
					/* Avoid automatically opening of editor line
					   when getting focus */
					iself->browserLib->fBrowser->fJavaScriptClass.fDOMBindClass.fFlag
											|= SLIM_DOMBIND_NOENTERCONTROL_WHEN_FOCUS;

					/* Setup command handler */
					
					TBrowserCommandHandler_Initialize
					(&iself->browserLib->fBrowserCommandHandler,
					 iself->browserLib->fBrowser, EBL_coreCommandHandler,
					 (slim_opaque)self);

#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					TBrowserMain_SetDefaultCommandHandler
					(&iself->browserLib->fBrowserMain,
					 &iself->browserLib->fBrowserCommandHandler);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					/* Register memory recovery callback function */
					TBrowserMain_SetRecoverMemoryProc
					(&iself->browserLib->fBrowserMain, EBL_recoverMemory);

					/* Prepare progress functions */

					TBrowserMain_SetPreProgressProc
					(&iself->browserLib->fBrowserMain, EBL_preProgress);
					TBrowserMain_SetPostProgressProc
					(&iself->browserLib->fBrowserMain, EBL_postProgress);

					/* Enable horizontal scrollbars */
					TFocusHandler_SetNoHScroll
					((TFocusHandler *)&iself->browserLib->fDefaultFocusHandler,
					 slim_false);

#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					/* Redirect MAX Refresh Size */
					iself->browserLib->fMaxRefresh = 3;
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					/* Push EBL handle into WAVE desktop for later use */
					desktop = TWave_ActiveDesktopWnd(&iself->fWave);
					TWnd_SetUserData(desktop,(slim_opaque)self);
					
#ifdef EBL_USE_WML
					/* Initialize WML functionality */
					if (wirelessprofile)
					{
						TBrowser_WP_Initialize(iself->browserLib->fBrowser,
											   slim_nil);
						TBrowser_SetWMLMaxLoopCount(iself->browserLib->fBrowser,
													10);
						WMLParser_IgnoreUnknowns
						(&iself->browserLib->fBrowser->fWMLParserClass, slim_true);
					}
#endif

					/* Enable window progress info */
					iself->browserLib->fBrowser->fBrowserFlag |=
					SLIM_BROWSER_FLAG_NOTIFY_WINDOWPROGRESSINFO;

					/* Register schemes */
#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_HTTP,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fHTTPChannelClass);

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_HTTPS,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fHTTPChannelClass);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_FILEP,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fFilepChannelClass);

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_ABOUT,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fAboutChannelClass);

#ifdef SLIM_CONFIG_USE_PICTP
					PictpChannel_SetDefaultPictogram(&iself->browserLib->fBrowser->fPictpChannelClass);
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_PICTP, 
					(TContentChannelClass *)&iself->browserLib->fBrowser->fPictpChannelClass);
#endif
					
#ifdef SLIM_CONFIG_USE_DATAP
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_DATAP, 
					(TContentChannelClass *)&iself->browserLib->fBrowser->fDatapChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
					TBrowser_RegisterChannel
						(iself->browserLib->fBrowser, SLIM_URL_SCHEME_DVB,
						(TContentChannelClass *)&iself->browserLib->fBrowser->fDVBChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_WAP_EFI
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_EFI,
					(TContentChannelClass *)&iself->browserLib->fBrowser
																.fEFIChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_WAP_WTAI
					URLSchemeInfo_Register
					(&iself->browserLib->fBrowser->fURLSchemeInfoClass,
					 SLIM_T("wtai:"), SLIM_URL_SCHEMEFLAG_CONVERT_CHSET);
#endif

#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					/* Set pixelmap types */
					TBrowser_SetNativePixelMapType(iself->browserLib->fBrowser,
												   SLIM_WWWPIXMAP_RGB32, pixelmap_type);
					TBrowser_SetNativePixelMapType(iself->browserLib->fBrowser,
												   SLIM_WWWPIXMAP_ARGB32, pixelmap_typeA);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */
					
					/* Set JavaScript to standard mode */
#ifndef SLIM_CONFIG_LOOM
					JS_SetStandardMode(&iself->browserLib->fBrowser->fJavaScriptCoreClass);
#endif

#ifdef EBL_USE_HARDCODED_CERTIFICATES
					/* Enable hardcoded certificates */
					WirelessSystem_CertificatesSetup(iself->browserLib->fBrowser);
#endif

					/* Select commands that will be sent to Browser Application */
					TBrowser_EnableRedirectDialog(iself->browserLib->fBrowser);
					TBrowser_EnableConnectDialog(iself->browserLib->fBrowser, EBL_ConnectCallback, (slim_opaque)TBrowserLib_Browser(iself->browserLib));
#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					TBrowser_EnableAuthDialog(iself->browserLib->fBrowser);
					TBrowser_EnableServerCertConfirmDialog(iself->browserLib->fBrowser);
					TBrowser_EnableClientCertSelectDialog(iself->browserLib->fBrowser);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					/* Initialize EBL modules */
#ifdef EBL_USE_DOWNLOADER
					EBLDownloader_initialize(&iself->fDownloader, self);
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
					EBLWebGLManager_initialize(&iself->fWebGLManager,self);
#endif
#ifdef EBL_USE_SCHEMEMANAGER
					EBLSchemeManager_initialize(&iself->fSchemeManager, self);
#endif
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
					EBLMediaPlayerManager_initialize(&iself->fMediaPlayerManager);
#endif
#ifdef SLIM_CONFIG_USE_SVG

					EBL_setSVGCallbacks(self);

					TNFSVGPluginPref_Initialize(&iself->fSVGPref);
					TNFSVGPluginPref_Set(&iself->fSVGPref, fSystemLanguage, String_NewSS(SLIM_T("ja,en"), 5));

					TNSPlugin_RegisterSVGClass(&iself->browserLib->fBrowser->fNSPlugin,
											   &iself->fSVGTextDraw.fBase, &iself->fSVGPref);

#endif
#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
					TDOMExt_RegisterPlugins(&iself->browserLib->fBrowser->fNSPlugin);/* TODO: #ifdef */
#endif
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef STB_PATCHES_WMP_COMPAT
					/* register wmp plugin */
					mime_class = TBrowser_MIMEInfoClass(EBL_getBrowser(self));
					MIMEInfo_Register(mime_class, SLIM_T("video/wmp-plugin"), SLIM_T("mpeg,wmv,WMV,mpg"), 
						SLIM_MIME_VIDEO_MPEG);
#endif
					EBL_registerPlugin(self, TNSPlugin_RegistermpClass);
#ifdef EBL_USE_SECUREFILE_MANAGER
					EBLSecureFileManager_initialize(self);
#endif
#ifdef EBL_USE_SETTINGS_MANAGER
					EBLSettingsManager_initialize(&iself->fSettingsManager, self);
#endif

#ifdef EBL_USE_GEOLOCATION_MANAGER
					EBLGeolocationManager_initialize(&iself->fGeolocationManager, self);
#endif

#ifdef EBL_USE_BOOKMARK_MANAGER
					EBLBookmarkCategoryManager_initialize(&iself->fBookmarkManager, self);
#ifdef STB_PATCHES_138
 #ifdef EZB_USE_HISTORY_MANAGER
					iself->fHistoryManager = iself->fBookmarkManager;
 #endif /*EZB_USE_HISTORY_MANAGER*/
#endif /*STB_PATCHES_138*/
#endif /* EBL_USE_BOOKMARK_MANAGER */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#ifdef SLIM_CONFIG_USE_HBBTV_3PN
					if (!TStandardBrowser_3PN_Initialize((slim_opaque)self)) {
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
						TPluginManager_Finalize((TPluginManager *)(iself->fTpluginMgr));
#endif /* SLIM_CONFIG_USE_TPLUGINMANAGER */

					}
					if ( !Standard3PNPolling_Initialize((slim_opaque)self)) {
						Standard3PNPolling_Finalize((slim_opaque)self);
					}
#endif /* SLIM_CONFIG_USE_HBBTV_3PN */
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
					TBrowserLib_HookBrowserCommand(iself->browserLib, SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION,
														(TBrowserLib_HookBrCmdProc)(StandardBrowser_CommandProc),
														(slim_opaque)self);
#endif

					/* Set preferences */
					TBrowserPrefSet_Initialize(&browserSet, 0);

					/* Default values */
#ifdef STB_PATCHES_139
					TBrowserPrefSet_Set(&browserSet, fMaxActiveDecoders, 2);
#else
					TBrowserPrefSet_Set(&browserSet, fMaxActiveDecoders, 1);
#endif
					TBrowserPrefSet_Set(&browserSet, fCanvasMarginWidth, 10);
					TBrowserPrefSet_Set(&browserSet, fCanvasMarginHeight, 15);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_top, 19);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_right, 30);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_bottom, 19);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_left, 30);
					TBrowserPrefSet_Set(&browserSet, fMaxImageWidth, 0); /* 0 means don't resize */
					TBrowserPrefSet_Set(&browserSet, fMaxImageHeight, 0); /* 0 means don't resize */
					TBrowserPrefSet_Set(&browserSet, fI18NRequestedCharSet, SLIM_CHARSET_UNKNOWN);
					TBrowserPrefSet_Set(&browserSet, fI18NArchLangSet, SLIM_I18N_LANGSET_UNIVERSAL);
					TBrowserPrefSet_Set(&browserSet, fI18NAutoDetectLangSet, SLIM_I18N_LANGSET_JAPANESE);
					TBrowserPrefSet_Set(&browserSet, fSingleSelectDefaultSize, 1);
					TBrowserPrefSet_Set(&browserSet, fMultipleSelectDefaultSize, 4);
					TBrowserPrefSet_Set(&browserSet, fTextareaRows, 4);
					TBrowserPrefSet_Set(&browserSet, fTextareaCols, 20);
					TBrowserPrefSet_Set(&browserSet, fRunJavaScript, slim_true);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidth, 3);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidthForControl, 3);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidthForIFrame, 3);
					TBrowserPrefSet_Set(&browserSet, fQueryRequestInclMask, SLIM_FLAG_NONE);
					TBrowserPrefSet_Set(&browserSet, fUseProxy, slim_false);
					TBrowserPrefSet_Set(&browserSet, fRunJavaScript, slim_true);

					EBL_initializeEBLPrefSet(&EBLSet, 0);

					/* Load Ini-File */
#ifdef EBL_LOAD_INI_FILE_AUTOMATICALLY
					if (in_envPrefs.iniPath)
					{
						TBrowserPrefSet_Initialize(&browserSet, 0);
#ifndef WIN32
#ifdef STB_PATCHES_193
						(void) EBL_checkIniFile(self, in_envPrefs.iniPath);	
#endif
#endif /*!WIN32*/

						retIni = EBL_readIniFile(self, &browserSet, &EBLSet,
													  in_envPrefs.iniPath);	
						SLIM_DP(("Reading ini file %s with status %d", in_envPrefs.iniPath, retIni));
					}
#endif
#ifdef SLIM_CONFIG_OBJECT_FOCUS 	/*wildcat 20100309 for object & plugin inclusion set*/
					if(0 == browserSet.fPref.fQueryRequestInclMask)
						TBrowserPrefSet_Set(&browserSet, fQueryRequestInclMask,
											SLIM_BRWIN_QUERY_REQINCL_IMAGE
											| SLIM_BRWIN_QUERY_REQINCL_EXT_CSS
											| SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT
											| SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM
											| SLIM_BRWIN_QUERY_REQINCL_OBJECT);

#endif


#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
#ifdef EBL_USE_SETTINGS_MANAGER
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE, (slim_opaque)EBLSet.fPref.fSwiftNaviProcessCycle);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY, (slim_opaque)EBLSet.fPref.fSwiftNaviFirstVelocity);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION, (slim_opaque)EBLSet.fPref.fSwiftNaviFriction);
					iself->fStartMovePix = EBLSet.fPref.fSwiftNaviStartMovePixel;
					iself->fAcclerateLimit = EBLSet.fPref.fSwiftNaviAccelerateLimit;
					iself->fSmartNaviStartTime = EBLSet.fPref.fSmartNaviStartTime;
#else
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE, EBL_C_SWIFTNAVI_DEFAULT_PROCESSCYCLE);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY, EBL_C_SWIFTNAVI_DEFAULT_FIRST_VELOCITY);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION, EBL_C_SWIFTNAVI_DEFAULT_FRICTION);
					iself->fStartMovePix = EBL_C_SWIFTNAVI_DEFAULT_START_MOVE_PIX;
					iself->fAcclerateLimit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
					iself->fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;
#endif					
#endif
					

#ifdef EBL_USE_WEBDATA_MANAGER
					TWebDataManager_Initialize(&iself->fWebDataManager);
					WebDataManager_SetDataChangedProc(&iself->fWebDataManager,(slim_opaque)self,EBL_webdataChangedProc);
					WebDataManager_SetCryptProc(&iself->fWebDataManager,
						EBL_webdataHashProc,
						EBL_webdataEncodeProc,
						EBL_webdataDecodeProc);
					
					EBL_webdataDeserialize(self);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
					EBL_activatePrefSets(self, &browserSet, &EBLSet, slim_nil);
#else
					EBL_activatePrefSets(self, &browserSet, &EBLSet);
#endif

#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
					{
						slim_byte *buf = slim_nil;
 
 						/* Read the user agent peer from outside */
 						if (appExAllocUserAgentPeer((slim_char **)&buf, slim_nil)) {
 							if ((buf != slim_nil) && (slim_strlen(buf) >= 0)) {
 								TBrowserPrefSet_Set(&browserSet, fNavigatorUserAgent, String_NewCS(buf));
 								appExFreeUserAgentPeer();
 								TBrowser_SetPref(EBL_getBrowser(self), &browserSet, slim_true);
 							}
 						}
 					}
 					{
 						TCertList list;
						if (TBrowserLib_OpenCertDB(iself->browserLib, &list) == SLIM_E_OK) {
							standardbrowsercustomize_setuplocalclientcert(list, slim_nil);
 							standardbrowsercustomize_setuplocalrootcert(list, slim_nil);
 							TBrowserLib_CloseCertDB(iself->browserLib, list);
 						}
 					}
#endif /* SLIM_CONFIG_WEB_MODE_IPLAYER */


					EBL_finalizeEBLPrefSet(&EBLSet);
					TBrowserPrefSet_Finalize(&browserSet);
					/* Activate browser frame */
					/* TBrowserCompo_Activate(iself->browserFrame); */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
					EBL_setDOMExternalInterface(&external_if);
					TBrowser_SetDOMExternalInterface(EBL_getBrowser(self), &external_if);
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
					/* Initialize waiting TBrowserCommand */
					iself->fWaitingBrowserCommandStatus = EBL_BROWSERCOMMAND_NOWAIT;
					TBrowserCommand_Initialize(&iself->fWaitingBrowserCommand);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
					/* LP_DEBUG: if set the browser will delete also the content not only the decoded pixmaps
					for the swapped images i.e. images that are not used anywhere on the page anymore */
					EBL_getBrowser(self)->fPageDepotClass.fFlag |= SLIM_DEPOT_DELETE_IMAGE_CONTENT;
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
					StandardBrowser_InquiryCapability();
					StandardBrowser_CEAChangeUserAgent(iself->browserLib,slim_nil);
#endif /* CE-HTML Extension */

#ifndef STB_PATCHES_LINUX_OPTIMIZATION
					/* Start main loop */
					TBrowserMain_Run(&iself->browserLib->fBrowserMain);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */

					slim_handle_unlock(self);
					TRect_SetXYXY(&rect,0,0,0,0);
					EBL_setPanZoomInfo(self,slim_false,&rect);

#ifdef EBL_USE_JS_DEBUGGER

					EBLJSDebugger_initialize(&iself->fJSDebugger);

					TPageDepot_SetAddScriptFileProc(&iself->browserLib->fBrowser->fPageDepotClass,EBL_onScriptFileAdd,self);
					TPageDepot_SetOnTidyScriptsListProc(&iself->browserLib->fBrowser->fPageDepotClass,EBL_onTidyScriptsList,self);
					TPageDepot_SetAppendScriptSourceProc(&iself->browserLib->fBrowser->fPageDepotClass,EBL_onScriptFileSourceAppend,self);
					JS_SetDebugProc(&iself->browserLib->fBrowser->fJavaScriptCoreClass,self, EBL_onJSScriptError);

#endif /*EBL_CONFIG_JS_DEBUGGER*/

#ifdef STB_PATCHES_132
					EBL_SetPluginsFocusable( self );
#endif /* STB_PATCHES_132 */
#ifdef STB_PATCHES_172
#ifdef SLIM_CONFIG_USE_USERSCRIPT
					EBL_getSettingsSnapshot(self, &pref, slim_nil);
					if (pref.fUserScriptURL)
					{
						slim_char* url = TString_Lock(pref.fUserScriptURL);
						if (url){
							TBrowser_SetUserScriptURL(EBL_getBrowser(self), url, slim_strlen(url), SLIM_CHARSET_US_ASCII, SLIM_FLAG_NONE);
						}
						TString_Unlock(pref.fUserScriptURL);
					}
#endif /* SLIM_CONFIG_USE_USERSCRIPT */
#endif /*STB_PATCHES_172*/
#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
					gEBLBrowser = EBL_getBrowser(self);
#endif
				} /* create BrowserLib successful*/
				else
				{
					/*EBL_deleteAllPanels(self);
					EBL_finalize(self, slim_nil);*/
					self = slim_nil;
				}
			
			} /* EBL_initInstance successful*/
			else
			{
				/*EBL_deleteAllPanels(self);
				EBL_finalize(self, slim_nil);*/
				self = slim_nil;
			}
		}

#ifdef SLIM_CONFIG_USE_WAP_EFI
		EBLefi = self;
#endif

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	}
#endif

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
	EBLConsumptionMemory_exampleOfUse(self);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

	return self;
}

void EBL_deleteAllPanels(hEBL self)
{
	hEBLPanel			panel = 0;
	sEBL			*iself = slim_nil;
	slim_pix			pix = 0;
	slim_int	prevState;
	iself = slim_handle_lock(self);
	prevState = iself->fEBLState;
	iself->fEBLState = EBL_E_STATE_STOPPING;

	while (EBLList_isEmpty(&iself->fEBLPanelList) == slim_false)
	{
		pix = EBLList_first(&iself->fEBLPanelList);
		if (pix)
		{
			EBLList_getItem(&iself->fEBLPanelList, pix, &panel);

			/* pix will be removed in EBLPanel_delete */
			EBLPanel_delete(panel);
			pix = 0;
		}
	}
	iself->fEBLState = prevState;
#ifdef STB_PATCHES_140
#ifdef EZB_USE_SETTINGS_MANAGER
    EBLSettingsManager_UnsetPref(iself->fSettingsManager, 0, 0);
#endif
#endif /* STB_PATCHES_140 */
	slim_handle_unlock(self);
}
void EBL_finalize(hEBL self, void* pd)
{
	sEBL			*iself = slim_nil;

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	EBL_onFreeType		freeproc = 0;
	slim_bool			heapAllocated = slim_false;
	void				*heap = slim_nil;
#endif


#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager *settingsmanager = slim_nil;
	sEBLPref		*EBLSettings = slim_nil;
#endif

#if defined (ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE)
	slim_char	tempStack[256];
#endif
	iself = slim_handle_lock(self);
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
	iself->fEBLState = EBL_E_STATE_STOPPING;
#endif

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	heapAllocated = iself->fHeapAllocated;
	/* iself->fSWKBFormInputCtrl = slim_nil; */ /* deprecated */
		switch (iself->fWaitingBrowserCommandStatus) {
			case EBL_BROWSERCOMMAND_WAIT:
			{
				TBrowserCommand_Abort(&iself->fWaitingBrowserCommand);
			}
			/* through */
			case EBL_BROWSERCOMMAND_ZAPPED:
			{
				TBrowserCommand_Finalize(&iself->fWaitingBrowserCommand);
				break;
			}
			default:
			{
				break;
			}
		}

	if (heapAllocated)
	{
		freeproc = iself->freeproc;

		heap = iself->fBrowserHeap;
	}
#endif


#ifdef EBL_SAVE_INI_FILE_AUTOMATICALLY
	if ( !iself->browserLib->fBrowser->fPref.fNavigatorOnLine ) {		
		/* when navigator is in offline mode, restore last online cache mode */
		iself->browserLib->fBrowser->fPref.fCacheMode = iself->fOnlineCacheMode;
	}
#ifdef EBL_USE_SETTINGS_MANAGER 
	settingsmanager = slim_handle_lock(iself->fSettingsManager);
	EBLSettings = &settingsmanager->fEBLSettings;
#if (defined EBL_SAVE_COOKIE_FILE_AUTOMATICALLY) && (defined EBL_USE_COOKIE_MANAGER)
	if ( EBLSettings->fCookiePath != slim_nil ) {
		EBL_saveCookiesToFile(self, TString_Lock(EBLSettings->fCookiePath));
		TString_Unlock(EBLSettings->fCookiePath);
	}
#endif /* EBL_SAVE_COOKIE_FILE_AUTOMATICALLY && EBL_USE_COOKIE_MANAGER */
#endif /* EBL_USE_SETTINGS_MANAGER */

#ifndef STB_PATCHES_243
	EBL_writeIniFile(self, &iself->browserLib->fBrowser->fPref,
						  EBLSettings, iself->envSettings.iniPath);
#if defined (ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE)
	slim_strcpy(tempStack, iself->envSettings.iniPath);
	slim_strcat(tempStack, (slim_char *)".bak");
	EBL_writeIniFile(self, &iself->browserLib->fBrowser->fPref,
						  EBLSettings, tempStack);
#endif /* ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE */
#endif /* STB_PATCHES_243 */

#ifdef EBL_USE_SETTINGS_MANAGER
	slim_handle_unlock(iself->fSettingsManager);
#endif /* EBL_USE_SETTINGS_MANAGER */
#endif /* EBL_SAVE_INI_FILE_AUTOMATICALLY */

	/* Delete all EBL panels */
	EBL_deleteAllPanels(self);
	EBLList_finalize(&iself->fEBLPanelList);

#ifdef STB_PATCHES_SOP_WHITE_LIST
	EBL_removeAllWhiteList(self);
	EBLList_finalize(&iself->fEBLWhiteFilesPagesList);
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
	EBL_removeAllBlackList(self);
	EBLList_finalize(&iself->fEBLBlackFilesPagesList);
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	EBLList_finalize(&iself->fEBLCookieList);
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

#ifdef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST
	EBL_removeAllExcludedExtensions(self);
	TSpecList_Finalize(&iself->browserLib->fBrowser->fHTTPChannelClass.fExcludedList);
#endif /* SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/

	/* Get infos collected by the webdata manager*/
	
	EBL_visitSerialize(self);
#ifdef EBL_USE_WEBDATA_MANAGER
	if (((&iself->fWebDataManager)->fMasterHash && (&iself->fWebDataManager)->fWebdataPwdValid)
		|| !((&iself->fWebDataManager)->fMasterHash))
	{
		EBL_authcacheSerialize(self);
		EBL_webdataSerialize(self);
	}
	TWebDataManager_Finalize(&iself->fWebDataManager);
#endif

#ifdef EBL_USE_GEOLOCATION_MANAGER

	EBLGeolocationManager_finalize(iself->fGeolocationManager);

#endif

/* Finalize EBL modules */

#ifdef EBL_USE_BOOKMARK_MANAGER
	EBLBookmarkCategoryManager_finalize(iself->fBookmarkManager);
#endif
#ifdef EBL_USE_DOWNLOADER
	EBLDownloader_finalize(iself->fDownloader);
#endif
#ifdef EBL_USE_SCHEMEMANAGER
	EBLSchemeManager_finalize(iself->fSchemeManager);
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	EBLWebGLManager_finalize(iself->fWebGLManager);
#endif
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	EBLMediaPlayerManager_finalize(iself->fMediaPlayerManager);
#endif
#ifdef EBL_USE_WML
	/* Finalize WML */
	if (iself->fWirelessProfile)
	{
		TBrowser_WP_Finalize(iself->browserLib->fBrowser);
	}
#endif

#ifdef SLIM_CONFIG_USE_SVG
	TNFSVGPluginPref_Finalize(&iself->fSVGPref);
#endif
#ifdef EBL_USE_SETTINGS_MANAGER
	EBLSettingsManager_finalize(self);
#endif
#ifdef EBL_USE_SECUREFILE_MANAGER
	EBLSecureFileManager_finalize(iself->fSecureFileManager);
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	TStandardBrowser_3PN_Finalize((slim_opaque)self);
	Standard3PNPolling_Finalize( (slim_opaque)self);
#endif
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
	TPluginManager_Finalize((TPluginManager *)(iself->fTpluginMgr));
#endif	/* SLIM_CONFIG_USE_TPLUGINMANAGER	*/

	/* Finalization of platform dependent stuff */
	EBLPorting_finalize(pd);

	EBL_deleteBrowserLib(self);
	EBL_finalizeInstance(self);

	slim_handle_unlock(self);
#ifdef EBL_USE_JAVASCRIPT_EXT
	{
		if (iself->fUserRegisteredExtClass == slim_true)
		{
			EBL_JSExt_finalize(self);
		}
	}
#endif

#ifdef EBL_USE_JS_DEBUGGER
		EBLJSDebugger_finalize(iself->fJSDebugger);
#endif

	EBLList_finalize(&iself->fEBLEventQueueList);
	slim_handle_free(self);

	wave_tidy_global_variables();

	slim_lib_finalize();

#ifdef SLIM_CONFIG_LOOM
	/* finalize NF4Libs */
	sii_package_global_env_finalize();
#endif
	
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	if(heap && freeproc && heapAllocated)
	{
		freeproc(heap);
	}
#endif
}

void EBL_getFullscreenRect(hEBL self, TRect* out_r)
{
	sEBL				*iself = slim_nil;
	sEBLSettingsManager		*isettings = slim_nil;

	iself = slim_handle_lock(self);
	isettings = slim_handle_lock(iself->fSettingsManager);
	out_r->fX = 0;
	out_r->fY = 0;
	out_r->fWidth = isettings->fEBLSettings.fDefaultPanelWidth;
	out_r->fHeight = isettings->fEBLSettings.fDefaultPanelHeight;
	slim_handle_unlock(iself->fSettingsManager);
	slim_handle_unlock(self);
}

hEBLPanel EBL_createPanel(hEBL self, TRect *in_rect, slim_bool in_canResize,  slim_int in_type)
{
	sEBLPanel			*panel;
	sEBLSettingsManager		*isettings;
	hEBLPanel			pnel = slim_false;
	sEBL				*iself = slim_handle_lock(self);
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
/*	TWnd				desktop;
	TRect				r;*/
	TWave				*in_wave = &iself->fWave;
#endif
	TBrowserWindow			*bw = slim_nil;
	slim_int			pos = 0;
	EBL_onUIUpdateType		uiproc = slim_nil;
	sEBLUIEvent			uievent;
#ifdef SLIM_CONFIG_USE_PLATE
	TPLPlate			right_scrollbar, bottom_scrollbar;
	TPLPlate			root_pane;
	TPL				*pwscontext;
#endif
	TWnd	active_desktop;
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
	TWindowCompoContext		*windowCompoCtx;
	TWindowCompoAuxData		*auxdata;
#endif
	TRect fullscreenrect;

	pnel = slim_handle_alloc(sizeof(sEBLPanel));
	if (pnel != slim_nil)
	{
		panel = (sEBLPanel*)slim_handle_lock(pnel);
		panel->ebl = self;
		panel->currentbookmarkhistoryid = -1;
		panel->presentinbookmarkhistory = slim_false;
		panel->currentProgress = 100;
		panel->fAlreadySthOpened = slim_false;
		panel->lastURLByUser = 0;
		panel->fPaneFirstOpen = slim_true;
		panel->fIsFullscreen = slim_false;
#ifdef EBL_USE_PAN_ZOOM
		panel->fPanZoomMode = slim_false;
		panel->fZoomed = slim_false;
		panel->fNumeratorZoomed = 1;
		panel->fDenominatorZoomed = 1;
		panel->fPanZoomMinPercentage = 100;
		panel->fPanZoomStepSize = 1;
		panel->fNumerator = 1;
		panel->fDenominator = 1;
		panel->fDocWidth = 1;
		panel->fDocHeight = 1;
		panel->fScrollRequested = slim_false;
		panel->fScrollRequestedWithRect = slim_false;
		panel->fScrollX = 0;
		panel->fScrollY = 0;
		panel->fOriginal = slim_true;
#endif
		panel->fFixedWindowMode = slim_false;
		panel->fVirtualWidth = -1;
		panel->fVirtualHeight = -1;
		panel->fPaneType = EBLPANEL_U;
		panel->fPaneType |= in_type;
		panel->fCanResize = in_canResize;
		/*
		desktop = TWave_ActiveDesktopWnd(in_wave);
		TWnd_ContentRect(desktop, &r);
		*/

#ifdef EBL_USE_SETTINGS_MANAGER

		isettings = slim_handle_lock(iself->fSettingsManager);
		/*
		r.fWidth = isettings->fEBLSettings.fDefaultPanelWidth;
		r.fHeight = isettings->fEBLSettings.fDefaultPanelHeight;
		*/
		slim_handle_unlock(iself->fSettingsManager);

#endif
		panel->fCurrentZoom = 100;
		panel->fCurrentZoomDenom = 100;
/*	Create the browser compo into the desktop */
		active_desktop = TWave_ActiveDesktopWnd(&iself->fWave);
		panel->browserPanel = TWave_BrowserCompo_New(&iself->fWave, active_desktop, in_rect, iself->browserLib->fBrowser);

		TBrowserCompo_SetGlueApp(panel->browserPanel, self);
		TWnd_Show(panel->browserPanel);
/*	Create the window compo into the TBrowserCompo */
		panel->m_window = EBLPanel_NewWindowCompo((hEBLPanel)pnel, &pos);
		
		if(!panel->m_window)
		{
			slim_handle_free(pnel);
			return slim_nil;
		}

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
		/* Adapt custom focus handler */
		windowCompoCtx = (TWindowCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW);

		auxdata = TWindowCompo_LockAuxData(panel->m_window, windowCompoCtx);
		
		EBLUtil_FocusHandler_Initialize(auxdata->fDefaultFocusHandler, iself->browserLib->fBrowser,
										SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);

		TFocusHandler_SetAutoClear(auxdata->fDefaultFocusHandler, slim_true);
		TFocusHandler_SetNoHScroll(auxdata->fDefaultFocusHandler, slim_false);
		TFocusHandler_SetYBasicScrollAmount(auxdata->fDefaultFocusHandler,
											SLIM_CONFIG_WAVE_PWS_FONTDB_SIZE_NORMAL,
											SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);

		EBLUtil_FocusHandler_Initialize(&auxdata->fScrollHandler, iself->browserLib->fBrowser,
										SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);

		TFocusHandler_SetNoHScroll(&auxdata->fScrollHandler, slim_false);
		TFocusHandler_SetHandlerType(&auxdata->fScrollHandler, SLIM_NF_BRFOCUS_TYPE_SCROLL);
		TFocusHandler_SetAutoClear(&auxdata->fScrollHandler, slim_true);

		TWindowCompo_UnlockAuxData(panel->m_window, windowCompoCtx);
#endif

		bw = TWindowCompo_BrowserWindow(panel->m_window);
		panel->bw = bw;
		panel->bw->fUserData = (slim_opaque)self;

#ifdef SLIM_CONFIG_USE_PLATE

		/* Customizing scrollbars */
		pwscontext = (TPL *)TBrowserWindow_GetPWSContext(panel->bw)->fImplementation;
		root_pane = TPL_GetRootPane(pwscontext);

		right_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
		bottom_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);

#ifdef EBL_USE_SETTINGS_MANAGER
		TPLScrollBar_SetWidth(right_scrollbar, isettings->fEBLSettings.fScrollbarSize);
		TPLScrollBar_SetWidth(bottom_scrollbar, isettings->fEBLSettings.fScrollbarSize);
		{
			TPLGlobal *plglobal;
			plglobal = TPLPlate_GetGlobal(root_pane);
			if(isettings->fEBLSettings.fScrollbarSize >= 0)
			{
				plglobal->fPref.fPaneScrollBarWidth = isettings->fEBLSettings.fScrollbarSize;
			}else
			{
				plglobal->fPref.fPaneScrollBarWidth = 0;
			}

			if(isettings->fEBLSettings.fInsideScrolbarsize >= 0)
			{
				plglobal->fPref.fInsidePaneScrollBarWidth = isettings->fEBLSettings.fInsideScrolbarsize;
			}else
			{
				plglobal->fPref.fInsidePaneScrollBarWidth = 0;
			}
		}
#else
		TPLScrollBar_SetWidth(right_scrollbar, 10);
		TPLScrollBar_SetWidth(bottom_scrollbar, 10);
		{
			TPLGlobal *plglobal;
			plglobal = TPLPlate_GetGlobal(root_pane);
			plglobal->fPref.fInsidePaneScrollBarWidth = 15;
			plglobal->fPref.fPaneScrollBarWidth = 10;
		}
#endif

#ifdef EBL_USE_EVENTLISTENER

		TAWSWindowEventListener_Initialize(&panel->fAWSEventListenerKey, panel->bw);
		TAWSPaneEventListener_Initialize(&panel->fAWSEventListenerMouse,
										 TBrowserWindow_RootPane(panel->bw));
#endif

#endif
		if(TBrowserPane_OpenBlankPage(panel->bw->fRootPane, slim_nil,
			SLIM_CONTENT_BY_SCRIPT |
			SLIM_CONTENT_BY_DOCWRITE))
		{
			panel->bw->fRootPane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
		}
		if  (iself->currentpanel == 0)
		iself->currentpanel = pnel;

		/* Use default setting for new tab */
		EBLPanel_setBrowsingMode(pnel, EBL_E_BROWSING_FULL);
		EBLPanel_setWrapMode(pnel, EBL_E_WRAP_AS_IS);
		EBLPanel_setFontSizeId(pnel, EBL_E_TEXTSIZE_MEDIUM);
		EBLPanel_setAutoDetectLangset(pnel, SLIM_I18N_LANGSET_JAPANESE);

		panel->pix = EBLList_append(&iself->fEBLPanelList,&pnel);
		slim_handle_unlock(pnel);
			
		uiproc = EBL_getUIControlProc(self);
		if (uiproc)
		{
			slim_memset(&uievent, 0, sizeof (sEBLUIEvent));
			uievent.fID = EBL_E_UI_PANEL_NEW;
			uievent.fPanel = pnel;
			uievent.fPanelIndex = EBLPanel_getPanelIndex(pnel);
			(*uiproc)(self, EBL_getUIControlProcArg(self), &uievent);
		}
		
		TWindowCompo_SetUserData(panel->m_window, (slim_opaque)pnel);

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		/* Default Virtual Pointer as default */
		EBLPanel_enableVirtualPointer(pnel, slim_false);
#endif
	
	    /* set focus handler */
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
		EBLPanel_setFocusHandlerType(pnel, SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);
#else
		EBLPanel_setFocusHandlerType(pnel, SLIM_NF_BRFOCUS_TYPE_SEARCH_4WAY);
#endif

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
		TBrowserWindow_SetDeleteImageContent(bw, slim_true);
#endif

#ifdef EBL_USE_MEDIAPLAYER_MANAGER		
		panel->fListExists=slim_true;
		TPtrList_Initialize(&panel->fMPInstanceList);
#endif
#ifdef STB_PATCHES_171
		TBrowserWindow_SetTransparentRootPane(bw, slim_true);
#endif
#ifdef SLIM_CONFIG_USE_WEBGL		
		EBLList_initialize(&panel->fWebGLInstanceList,sizeof(slim_handle));
#endif

		EBLPanel_activate(pnel);
	
		EBL_getFullscreenRect(self, &fullscreenrect);
		panel->fIsFullscreen = TRect_IsEqual(in_rect, &fullscreenrect);
	}
	slim_handle_unlock(self);
	return (hEBLPanel)pnel;
}




void EBL_deletePanelByIndex(hEBL self, slim_int in_index)
{
	hEBLPanel	panel;
	sEBL	*iself;
	slim_pix	pix;

	iself = (sEBL *)slim_handle_lock(self);

	pix = EBLList_nth(&iself->fEBLPanelList, in_index);
	if (pix)
	{
		EBLList_getItem(&iself->fEBLPanelList, pix, &panel);
		EBLPanel_delete(panel);
	}

	slim_handle_unlock(self);
}

#if !defined STB_PATCHES_WIDGET || defined SLIM_CONFIG_WEB_MODE_IPLAYER
slim_int EBL_getPanelCount(hEBL self) 
{
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);
	slim_handle_unlock(self);
	return EBLList_length(&iEBL->fEBLPanelList);
}

hEBLPanel EBL_getPanelByIndex(hEBL self, slim_int in_index)
{
	hEBLPanel pnel = slim_nil;
	slim_pix pix;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);
	
	pix = EBLList_nth(&iEBL->fEBLPanelList, in_index);
	if (pix)
	{
		EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);
	}
	
	slim_handle_unlock(self);
	return pnel;
}

hEBLPanel EBL_getPanelByWindow(hEBL self,TBrowserWindow* in_window)
{
	hEBLPanel pnel = slim_nil;
	slim_pix pix;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);
	
	pix = EBLList_first(&iEBL->fEBLPanelList);
	
	while(pix)
	{
		EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);
		if(in_window==EBLPanel_getBrowserWindow(pnel))
		{
			break;
		}
		
		pix = EBLList_next(&iEBL->fEBLPanelList,pix);
	}
	
	
	slim_handle_unlock(self);
	return pnel;
}
void EBL_activateByIndex(hEBL self, slim_int in_index)
{
	hEBLPanel pnel = slim_nil;
	slim_pix pix;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);

	pix = EBLList_nth(&iEBL->fEBLPanelList, in_index);
	if (pix)
	{
		EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);
	}

	slim_handle_unlock(self);

	if (pnel)
	{
		EBLPanel_activate(pnel);
	}
}
#endif /* !STB_PATCHES_WIDGET */

void EBL_activateByKey(hEBL self, slim_word keycode)
{

	hEBLPanel pnel = slim_nil;
	hEBLPanel panel = slim_nil;
	sEBLPanel* ezpanel;
	slim_pix pix;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);
	
	panel = EBL_GetCurrentPanel(self);
	ezpanel = (sEBLPanel*)slim_handle_lock(panel);
	pix = ezpanel->pix;
	slim_handle_unlock(panel);

	if (EBLList_length(&iEBL->fEBLPanelList) > 1) {

		switch(keycode)
		{
		case SLIM_VK_A:/*A key for pane forward switch*/
			pix = EBLList_prev(&iEBL->fEBLPanelList, pix);
			fContentMove = slim_false;
			break;		
		case SLIM_VK_D:/*D key for pane back switch*/
			pix = EBLList_next(&iEBL->fEBLPanelList, pix);	
			fContentMove = slim_false;
			break;
		default:
			break;
		}
		if (pix) {
			EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);	
		}
	}
	slim_handle_unlock(self);
	if (pnel)
	{
		EBLPanel_activate(pnel);
	}
}

#ifdef STB_PATCHES_WIDGET
#define DRAWN_BORDER_WIDTH 5
static void _refreshPanelRect( hEBLPanel in_panel, TRect *in_rect )
{
	TRect rect;
	EBLPanel_getPanelRect( in_panel, &rect );
	TRect_Inset( &rect, -DRAWN_BORDER_WIDTH, -DRAWN_BORDER_WIDTH );
	{
		TRect panel_rect;
/*		TGraphicsCaps out_caps;
		TRect screen;

		waveGetGraphicsCapsPeer( WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps );
		screen.fX = 0;
		screen.fY = 0;
		screen.fWidth = out_caps.fWidth;
		screen.fHeight = out_caps.fHeight;
		waveCleanBuffer( WAVE_SCREEN_CONTEXT_PRIMARY, &screen );*/

		EBLPanel_getPanelRect( in_panel, &panel_rect );
		TRect_Inset( &panel_rect, -DRAWN_BORDER_WIDTH, -DRAWN_BORDER_WIDTH );
		waveDrawBorder( WAVE_SCREEN_CONTEXT_PRIMARY, &panel_rect, SLIM_COLOR_RED );
	}
/*	waveCleanBuffer( WAVE_SCREEN_CONTEXT_PRIMARY, &rect );*/
	EBLPanel_Reshape( in_panel, in_rect->fX, in_rect->fY, in_rect->fWidth, in_rect->fHeight );
	return;
}
#endif

slim_bool EBL_MoveByKey(hEBL self, slim_word keycode)
{
	hEBLPanel panel = slim_nil;
	sEBL* iself		= slim_nil;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings = slim_nil;
	slim_int step = 0;
#endif
	TRect rect;

	iself = slim_handle_lock(self);
	slim_handle_unlock(self);
#ifdef EBL_USE_SETTINGS_MANAGER
	isettings = slim_handle_lock(iself->fSettingsManager);
	step = isettings->fEBLSettings.fPanelMoveStep;	
	slim_handle_unlock(iself->fSettingsManager);
#endif

	panel = EBL_GetCurrentPanel(self);
	slim_handle_unlock(panel);

	EBLPanel_getPanelRect(panel,&rect);

	switch(keycode)
	{
	case SLIM_VK_UP:
		rect.fY -= step;
		if (!fContentMove)
#ifdef STB_PATCHES_WIDGET
		{
			_refreshPanelRect(panel, &rect);
#else /* !STB_PATCHES_WIDGET */
			EBLPanel_Move(panel, rect.fX, rect.fY);
#endif /* STB_PATCHES_WIDGET */
#ifdef STB_PATCHES_WIDGET
		}
#endif /* STB_PATCHES_WIDGET */
		break;		
	case SLIM_VK_DOWN:
		rect.fY += step;
		if (!fContentMove)
#ifdef STB_PATCHES_WIDGET
		{
			_refreshPanelRect(panel, &rect);
#else /* !STB_PATCHES_WIDGET */
			EBLPanel_Move(panel, rect.fX, rect.fY);
#endif /* STB_PATCHES_WIDGET */
#ifdef STB_PATCHES_WIDGET
		}
#endif /* STB_PATCHES_WIDGET */
		break;
	case SLIM_VK_LEFT:
		rect.fX -= step;
		if (!fContentMove)
#ifdef STB_PATCHES_WIDGET
		{
			_refreshPanelRect(panel, &rect);
#else /* !STB_PATCHES_WIDGET */
			EBLPanel_Move(panel, rect.fX, rect.fY);
#endif /* STB_PATCHES_WIDGET */
#ifdef STB_PATCHES_WIDGET
		}
#endif /* STB_PATCHES_WIDGET */
		break;		
	case SLIM_VK_RIGHT:
		rect.fX += step;
 		if (!fContentMove)
#ifdef STB_PATCHES_WIDGET
		{
 			_refreshPanelRect(panel, &rect);
#else /* !STB_PATCHES_WIDGET */
 			EBLPanel_Move(panel, rect.fX, rect.fY);
#endif /* STB_PATCHES_WIDGET */
#ifdef STB_PATCHES_WIDGET
		}
#endif /* STB_PATCHES_WIDGET */
		break;
	case SLIM_VK_SPACE:
		if (!fContentMove)
#ifdef STB_PATCHES_WIDGET
		{
#endif /* STB_PATCHES_WIDGET */
			fContentMove = slim_true;
#ifdef STB_PATCHES_WIDGET
			return slim_false;
		}
#endif /* STB_PATCHES_WIDGET */
		break;
	case SLIM_VK_ESCAPE:
		if (fContentMove)
			fContentMove = slim_false;
	default:
		break;
	}

	return fContentMove;
}

slim_bool EBL_DeleteAllBlankPanel(hEBL self)
{
	hEBLPanel panel = slim_nil;
	slim_pix pix;
	sEBL *iself;
	TBrowserWindow *brw_window;
	TBrowserPane *pane;
	TURLString url_string;
	slim_char *url = slim_nil;

	slim_bool ret = slim_false;

	iself = (sEBL *)slim_handle_lock(self);

	pix = EBLList_first(&iself->fEBLPanelList);

	while (pix)
	{
		EBLList_getItem(&iself->fEBLPanelList, pix, &panel);
		pix = EBLList_next(&iself->fEBLPanelList, pix);

		if (panel)
		{
			brw_window = EBLPanel_getBrowserWindow(panel);
			pane = brw_window->fRootPane;

			if (slim_nil != pane->fContent)
			{
				url_string = TContent_URL(pane->fContent);
				
				if (slim_nil != url_string)
				{
					url = TURLString_Lock(url_string);

					if (0 == slim_strncmp(url, (slim_char *)"about:blank", 11))
					{
						EBLPanel_delete(panel);
						ret = slim_true;
					}
					TURLString_Unlock(url_string);
					url = slim_nil;
				}
				
			}
			else
			{
				EBLPanel_delete(panel);
				ret = slim_true;
			}
		}
	}

	slim_handle_unlock(self);
	return ret;
}

void EBL_setMouseMoveRate(hEBL self, slim_int in_rate)
{
	sEBL	*iself = slim_handle_lock(self);
	TWave_Event_SetMouseMoveRate(&iself->fWave, in_rate);
	slim_handle_unlock(self);
}

void EBL_setRecoverMemoryCB(hEBL self,
							EBL_onRecoverMemoryType in_proc, void* in_arg)
{
	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);
	iself->recoveryproc = in_proc;
	iself->recoveryproc_arg = in_arg;
	slim_handle_unlock(self);
}

slim_int EBL_setCachePath(hEBL self, slim_char* in_path)
{
	sEBL*			iself;
	slim_int			ret;

	iself = (sEBL *)slim_handle_lock(self);
	ret = TBrowser_ChangeL2CacheDir(iself->browserLib->fBrowser, in_path, slim_strlen(in_path));
	slim_handle_unlock(self);

	return ret;
}

void EBL_clearL1Cache(hEBL self)
{
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowser_ClearL1Cache(iself->browserLib->fBrowser);
	slim_handle_unlock(self);
}

void EBL_clearL2Cache(hEBL self)
{
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowser_ClearL2Cache(iself->browserLib->fBrowser);
	slim_handle_unlock(self);
}

#ifdef EBL_USE_COOKIE_MANAGER
void EBL_saveCookiesToBuffer(hEBL self, slim_char* out_buf, slim_int* inout_bufLen)
{
	EBLCookieManager_getCookieBuffer(self, out_buf, inout_bufLen);
}

slim_bool EBL_loadCookiesFromBuffer(hEBL self, slim_char* in_buf, slim_int in_bufLen)
{
	return EBLCookieManager_setCookieBuffer(self, in_buf, in_bufLen);
}

void EBL_enumAllCookies(hEBL self, void* in_arg, EBL_onEnumCookiesType in_proc)
{
	EBLCookieManager_getAllCookies(self, in_arg, in_proc);
}

void EBL_deleteAllCookies(hEBL self)
{
	EBLCookieManager_clearCookieBuffer(self);
}

slim_int EBL_deleteCookie(hEBL self, slim_char* in_name,
								 slim_char* in_value, slim_char* in_domain,
								 slim_char* in_path)
{
	return EBLCookieManager_deleteCookie(self, in_name, in_value, in_domain, in_path);
}

void EBL_clearCookiesAndDeleteFile(hEBL self,
										 slim_char* in_filename)
{
	EBLCookieManager_clearAndDeleteAllCookies(self, in_filename);
}

void EBL_loadCookiesFromFile(hEBL self, slim_char* in_filename)
{
	EBLCookieManager_loadCookiesFromFile(self, in_filename);
}

void EBL_saveCookiesToFile(hEBL self, slim_char* in_filename)
{
	EBLCookieManager_saveCookiesToFile(self, in_filename);
}
#endif /* COOKIE MANAGER */

/* ### debug code activation ### */
#define CISCO_DEBUG

#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
void EBLCookie_AppendSpecialCookiesToList(hEBL self, slim_char* in_domain)
{

	sEBL*					iself;
	THTTPCookies*			cookies;
	THTTPCookieEntry		entry;
	iTHTTPCookieEntry*		ientry;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager*	isettings = slim_nil;
#endif

/* debug code */
#ifdef CISCO_DEBUG
	slim_char* tmp_str = slim_nil;
	slim_int tmp_int = 0;
#endif
/* debug code */

	iself = slim_handle_lock(self);
	isettings = slim_handle_lock(iself->fSettingsManager);

/* debug code */
#ifdef CISCO_DEBUG
SLIM_DP(("[COOKIE] EBLCookie_AppendSpecialCookiesToList ###START\n"));
SLIM_DP(("[COOKIE] settings max cookies:%d\n",isettings->fEBLSettings.fCookieListLength));
SLIM_DP(("[COOKIE] CISCO in_domain:%s\n", in_domain));
#endif
/* debug code */

	cookies = &TBrowser_HTTPStreamClass(iself->browserLib->fBrowser)->fCookie;

	entry = cookies->fHead;

	while(!EBLList_isEmpty(&iself->fEBLCookieList))
	{	
		EBLList_remove(&iself->fEBLCookieList, EBLList_last(&iself->fEBLCookieList));
	}

	while (entry != slim_nil)
	{
		ientry = THTTPCookieEntry_Lock(entry);
/* debug code */
#ifdef CISCO_DEBUG
	tmp_str = TString_Lock(ientry->fDomain);
	SLIM_DP(("[COOKIE] cookie fDomain:%s\n", tmp_str));
	TString_Unlock(ientry->fDomain);
	tmp_int = EBLList_length(&iself->fEBLCookieList);
	SLIM_DP(("[COOKIE] cookie list length:%d\n",tmp_int));
#endif
/* debug code */
		if(!ientry->fExpires.day || !ientry->fExpires.msec)	{
		
			if(in_domain!=slim_nil)
			{
				/*given URL and cookie URL check*/

				
#ifdef SLIM_CONFIG_MORESPEED
				if(	slim_strlen(in_domain)==(ientry->fDomainLen)){
#else
				if(	slim_strlen(in_domain)==TString_Length(ientry->fDomain)){
#endif /*SLIM_CONFIG_MORESPEED*/

					/*Configured for only domain check and the length of the domain*/
					if(slim_strncmp(TString_Lock(ientry->fDomain),in_domain,slim_strlen(in_domain))==0){ 
/* debug code */
#ifdef CISCO_DEBUG
							SLIM_DP(("[COOKIE] cookie matched string!\n"));
#endif
/* debug code */
							/*check ebl.ini fCookieListLength*/
						if( EBLList_length(&iself->fEBLCookieList) < isettings->fEBLSettings.fCookieListLength){
							EBLList_append(&iself->fEBLCookieList, &entry);
/* debug code */
#ifdef CISCO_DEBUG
							SLIM_DP(("[COOKIE] cookie added to list!\n"));
#endif
/* debug code */
						}
						else{
							if(isettings->fEBLSettings.fCookieListLength>0){/*prevent crash when list is not set in config.ini*/
								EBLList_remove(&iself->fEBLCookieList,EBLList_first(&iself->fEBLCookieList));
								EBLList_append(&iself->fEBLCookieList, &entry);
							}
							/* debug code */
#ifdef CISCO_DEBUG
							SLIM_DP(("[COOKIE] cookie list limit reached, deleted first entry and added new cookie!\n"));
#endif
/* debug code */
						}
					}
					TString_Unlock(ientry->fDomain);
					THTTPCookieEntry_Unlock(entry);
				}
			}
		}
		entry = ientry->fNext;
	}
	slim_handle_unlock(iself->fSettingsManager);
	slim_handle_unlock(self);
	/* debug code */
#ifdef CISCO_DEBUG
SLIM_DP(("[COOKIE] EBLCookie_AppendSpecialCookiesToList END###\n"));
#endif
/* debug code */						
}


void
EBLCookie_GetSpecialCookieList(hEBL self, slim_char* in_url, slim_int* cookie_amount, TEBLCookiePairValue** inout_cookie_array){

	sEBL* iself;
	slim_pix pix =		slim_nil;	
	THTTPCookieEntry cookie_entry;
	iTHTTPCookieEntry *ientry;
	slim_int c_count = 0;
	
	if(*cookie_amount == 0){
		EBLCookie_AppendSpecialCookiesToList(self, in_url);
	}

	iself = slim_handle_lock(self);
	
	pix = EBLList_first(&iself->fEBLCookieList);
	while (pix) {
		EBLList_getItem(&iself->fEBLCookieList,pix,&cookie_entry);

		//fill array
		if (inout_cookie_array != slim_nil){
			ientry = THTTPCookieEntry_Lock(cookie_entry);
			
			inout_cookie_array[c_count]->name = TString_Lock(ientry->fName);
			inout_cookie_array[c_count]->value = TString_Lock(ientry->fValue);

			TString_Unlock(ientry->fName);
			TString_Unlock(ientry->fValue);					
		}
		pix = EBLList_next(&iself->fEBLCookieList,pix);
		c_count++;
	}
	*cookie_amount = c_count;
	THTTPCookieEntry_Unlock(cookie_entry);
	slim_handle_unlock(self);
}

#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

#ifdef EBL_USE_CERTIFICATE_MANAGER
void EBL_enumAllCertificates(hEBL self, void* in_arg, slim_int in_certType,
								   EBL_onEnumCertificateType in_proc)
{
	EBLCertificateManager_GetAllCertificates(self, in_arg, in_certType, in_proc);
}
#endif

enum {
	PLUGIN_CLASS,
	PLUGIN_INSTANCE,
	PLUGIN_OBJECT,
	PLUGIN_MEMBER
};

void EBL_enumAllPlugins(hEBL self, void* in_arg, EBL_onEnumPluginType in_proc)
{
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	sEBL			*iself = slim_nil;
	slim_pix			pix = 0;
	sEBLPlugin			pluginContent;
	TNSPlugin_Class		*plugin_class;
	TNSPlugin			plugin;

	iself = slim_handle_lock(self);

	if (iself)
	{
		if (iself->browserLib->fBrowser)
		{
			plugin = iself->browserLib->fBrowser->fNSPlugin;
			pix = TNSPlugin_FirstCertainClass(&plugin);

			while(pix)
			{
				slim_memset((void *)&pluginContent, 0, sizeof(sEBLPlugin));
				
				plugin_class = TNSPlugin_LockItem(&plugin, pix);

				if (in_proc)
				{
					pluginContent.fName = TString_Lock(plugin_class->fName);
					pluginContent.fNameLen = TString_Length(plugin_class->fName);

					pluginContent.fMimetype = TString_Lock(plugin_class->fMIMEType);
					pluginContent.fMimetypeLen = TString_Length(plugin_class->fMIMEType);
					
					pluginContent.fDescription = TString_Lock(plugin_class->fDescription);
					pluginContent.fDescriptionLen = TString_Length(plugin_class->fDescription);

					pluginContent.fActive = !(plugin_class->fFlag & SLIM_NSPLUGIN_CLASSID_DISABLED);

					(*in_proc)(self, in_arg, pluginContent);

					TString_Unlock(plugin_class->fName);
					TString_Unlock(plugin_class->fMIMEType);
					TString_Unlock(plugin_class->fDescription);
				}

				TNSPlugin_UnlockItem(&plugin, pix);
				pix = TNSPlugin_NextItem(&plugin, pix);
			}
		}
	}
	slim_handle_unlock(self);
#endif
}

void EBL_enablePlugin(hEBL self, slim_char *in_name, slim_bool in_enable)
{
	sEBL			*iself;
	slim_pix			pix = 0;
	slim_pix			type_pix = 0;
	TNSPlugin			plugin;
	TNSPlugin_Class		*plugin_class;
/*
	slim_char			*mimetypeName = slim_nil;
	slim_int			mimetypeNameLen = 0;
	TNSPlugin_MIMEType	*type; */
	
	iself = slim_handle_lock(self);

	if (in_name)
	{
		iself = slim_handle_lock(self);

		if (iself->browserLib->fBrowser)
		{
			plugin = iself->browserLib->fBrowser->fNSPlugin;
			pix = TNSPlugin_SearchPluginByName(&plugin, in_name, slim_strlen(in_name));
			if (pix)
			{
				plugin_class = TNSPlugin_LockItem(&plugin, pix);

				type_pix = TNSPlugin_FirstChild((TNSPlugin *) self, plugin_class->fMIMETypeRootPix);

				while(type_pix) {
					TNSPlugin_EnableMIMEType(&plugin, type_pix, in_enable, slim_true);
					type_pix = TNSPlugin_NextItem((TNSPlugin *) &plugin, type_pix);
				}

				if (in_enable)
				{
					plugin_class->fFlag &= ~SLIM_NSPLUGIN_CLASSID_DISABLED;
				}
				else
				{
					plugin_class->fFlag |= SLIM_NSPLUGIN_CLASSID_DISABLED;
				}

				TNSPlugin_UnlockItem(&plugin, pix);
			}
		}

		slim_handle_unlock(self);
	}
}

void EBL_initializeBrowserPrefSet(TBrowserPrefSet* in_set, slim_bool in_default)
{
	TBrowserPrefSet_Initialize(in_set, in_default);
}

void EBL_finalizeBrowserPrefSet(TBrowserPrefSet* set)
{
	TBrowserPrefSet_Finalize(set);
}

void EBL_initializeEBLPrefSet(sEBLPrefSet* in_set, slim_bool in_default)
{
	slim_memset(&in_set->fPref, 0, sizeof(sEBLPref));
	slim_memset(&in_set->fFlag, in_default, sizeof(sEBLPrefFlag));
}

void EBL_finalizeEBLPrefSet(sEBLPrefSet* in_set)
{
	if (in_set->fPref.fBookmarkPath)
	{
		TString_Delete(in_set->fPref.fBookmarkPath);
	}
	if (in_set->fPref.fCookiePath)
	{
		TString_Delete(in_set->fPref.fCookiePath);
	}
	if (in_set->fPref.fWebDataPath)
	{
		TString_Delete(in_set->fPref.fWebDataPath);
	}
	if (in_set->fPref.fAuthDataPath)
	{
		TString_Delete(in_set->fPref.fAuthDataPath);
	}
	if (in_set->fPref.fVisitDataPath)
	{
		TString_Delete(in_set->fPref.fVisitDataPath);
	}
	if (in_set->fPref.fSourceViewerCmdLine)
	{
		TString_Delete(in_set->fPref.fSourceViewerCmdLine);
	}
	if (in_set->fPref.fCustomValueChar0)
	{
		TString_Delete(in_set->fPref.fCustomValueChar0);
	}
	if (in_set->fPref.fCustomValueChar1)
	{
		TString_Delete(in_set->fPref.fCustomValueChar1);
	}
	if (in_set->fPref.fCustomValueChar2)
	{
		TString_Delete(in_set->fPref.fCustomValueChar2);
	}
	if (in_set->fPref.fCustomValueChar3)
	{
		TString_Delete(in_set->fPref.fCustomValueChar3);
	}
	if (in_set->fPref.fCustomValueChar4)
	{
		TString_Delete(in_set->fPref.fCustomValueChar4);
	}
}

#ifdef SLIM_CONFIG_USE_HBBTV
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet, sEBLPrefSet* in_EBLSet, hEBLPanel in_panel)
#else
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet, sEBLPrefSet* in_EBLSet)
#endif
{
	sEBL		*iself;
	sEBLPanel		*ipanel;
	TBrowserWindow	*bw = slim_nil;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->currentpanel)
	{
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
		bw = ipanel->bw;
		slim_handle_unlock(iself->currentpanel);
	}

	if (in_browserSet != slim_nil)
	{
		TBrowserLib_SetPref(iself->browserLib, bw, in_browserSet, slim_true);
	}

#ifdef EBL_USE_SETTINGS_MANAGER
	if (in_EBLSet != slim_nil)
	{
#ifdef SLIM_CONFIG_USE_HBBTV
		EBLSettingsManager_SetPref(iself->fSettingsManager, self, in_EBLSet, in_panel);
#else
		EBLSettingsManager_SetPref(iself->fSettingsManager, self, in_EBLSet);
#endif
	}
#endif

	slim_handle_unlock(self);
}

TBrowser* EBL_getBrowser(hEBL self)
{
	TBrowser* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = iself->browserLib->fBrowser;
	slim_handle_unlock(self);
	return ret;
}

TBrowserMain* EBL_getBrowserMain(hEBL self)
{
	TBrowserMain *ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = &iself->browserLib->fBrowserMain;
	slim_handle_unlock(self);
	return ret;
}

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
TPluginManager* EBL_getPlugInMgr(hEBL self)
{
	TPluginManager * ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = (TPluginManager *)iself->fTpluginMgr;
	slim_handle_unlock(self);
	return ret;
}

slim_bool
EBL_initPlugInMgr(hEBL self){
	sEBL* iself;
	TBrowser* br = EBL_getBrowser(self);
	if(!br)
		return slim_false;

	iself = (sEBL *)slim_handle_lock(self);
	if (TPluginManager_Initialize((TPluginManager **)(&iself->fTpluginMgr),br)) {
		/*error */
		 slim_handle_unlock(self);
		 return slim_false;
	}

	slim_handle_unlock(self);
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_TPLUGINMANAGER */
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/
TWave* EBL_getWave(hEBL self)
{
	TWave* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = &iself->fWave;
	slim_handle_unlock(self);
	return ret;
}

TBrowserLib* EBL_getBrowserLib(hEBL self)
{
	TBrowserLib* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = iself->browserLib;
	slim_handle_unlock(self);
	return ret;
}

TPWSGlobalContext*	EBL_getGlobalPlateContext(hEBL self)
{
	sEBL			*iself;
	TPWSGlobalContext	*pws_gctx;

	iself = slim_handle_lock(self);
	pws_gctx = iself->browserLib->fBrowser->fPlateGlobalContext;
	slim_handle_unlock(self);

	return pws_gctx;
}

slim_bool EBL_registerPlugin(hEBL self, EBL_onRegisterPluginType registerproc)
{
	TBrowser* browser;
	slim_bool ret = slim_false;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	browser = iself->browserLib->fBrowser;
	if (registerproc)
	{
		ret = registerproc(&browser->fNSPlugin);
	}
	slim_handle_unlock(self);
	return ret;
}

void EBL_setProxy(hEBL self, slim_char* in_proxy_addr, slim_int in_proxy_port)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);

	if (in_proxy_addr)
	{
		TBrowserPrefSet_Set(&set, fUseProxy, slim_true);
		TBrowserPrefSet_Set(&set, fProxyHost, FixedString_NewCS(in_proxy_addr));
		TBrowserPrefSet_Set(&set, fProxyHTTPPort, in_proxy_port);
		TBrowserPrefSet_Set(&set, fProxyHTTPSPort, in_proxy_port);
	}
	else
	{
		TBrowserPrefSet_Set(&set, fUseProxy, slim_false);
	}
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setDNS(hEBL self, slim_char* in_primary, slim_char* in_secondary)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if (in_primary)
	{
		TBrowserPrefSet_Set(&set, fDNSPrimary, String_NewCS(in_primary));
	}
	else
	{
		TBrowserPrefSet_Set(&set, fDNSPrimary, String_NewCS(SLIM_T("")));
	}
	if (in_secondary)
	{
		TBrowserPrefSet_Set(&set, fDNSSecondary, String_NewCS(in_secondary));
	}
	else
	{
		TBrowserPrefSet_Set(&set, fDNSSecondary, String_NewCS(SLIM_T("")));
	}
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setAutoDetectLangset(hEBL self, slim_int in_langset)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	TBrowserPrefSet_Set(&set, fI18NAutoDetectLangSet, in_langset);
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);

	slim_handle_unlock(self);
}

#ifdef STB_PATCHES_123
void EBL_setDefaultStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString			css;
	sEBL		*iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fDefaultStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setUserStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString css;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fUserStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

slim_int EBL_loadUserStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setUserStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}

slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setDefaultStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}
#else /* !STB_PATCHES_123 */
void EBL_setDefaultStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString			css;
	sEBL		*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fDefaultStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_Settings_setUserStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString css;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fUserStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

slim_int EBL_Settings_loadUserStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_Settings_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_Settings_setUserStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}

slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet)
{
slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_Settings_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setDefaultStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}
#endif /* STB_PATCHES_123 */

void EBL_setAcceptCookies(hEBL self, slim_int in_mode)
{
	slim_int mode;

	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	switch(in_mode)
	{
		case EBL_E_ACCEPT_COOKIES_NEVER:
		{
			mode = SLIM_HTTP_COOKIE_NEVER_SET;
			break;
		}
		case EBL_E_ACCEPT_COOKIES_ALWAYS:
		{
			mode = SLIM_HTTP_COOKIE_ALWAYS_SET;
			break;
		}
		case EBL_E_ACCEPT_COOKIES_ASK:
		default:
		{
			mode = SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET;
		}
	}

	TBrowserPrefSet_Set(&set, fCookieMode, mode);

	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}


void EBL_sendPaintEvent(hEBL self)
{
	TWnd		desktop;
	TRect		r;
	sEBL	*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	TWnd_ContentRect(desktop, &r);

#ifdef EBL_USE_MULTIPLE_THREADS

	EBL_postEvent(self, SLIM_EVENT_PAINT,r.fX,r.fY,r.fWidth,r.fHeight,0,0);

#else

	EBL_sendEvent(self, SLIM_EVENT_PAINT,r.fX,r.fY,r.fWidth,r.fHeight,0,0);

#endif

	slim_handle_unlock(self);
}

void EBL_sendPaintRectEvent(hEBL self, TRect* in_rect)
{
#ifdef EBL_USE_MULTIPLE_THREADS
	EBL_postEvent(self, SLIM_EVENT_PAINT,in_rect->fX,in_rect->fY,
					   in_rect->fWidth,in_rect->fHeight,0,0);
#else
	EBL_sendEvent(self, SLIM_EVENT_PAINT,in_rect->fX,in_rect->fY,
					   in_rect->fWidth,in_rect->fHeight,0,0);
#endif
}

void EBL_setDefaultPanelSize(hEBL self, slim_int in_width, slim_int in_height)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fDefaultPanelWidth, in_width);
	EBL_setEBLPrefSet(&set, fDefaultPanelHeight, in_height);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

void EBL_getDefaultPanelSize(hEBL self, slim_int *out_width, slim_int *out_height)
{
	sEBL* iself;
	TWnd					desktop;
	TRect		r;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager		*isettings;
#endif

	iself = (sEBL *)slim_handle_lock(self);

	desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	TWnd_ContentRect(desktop, &r);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
	
#ifdef EBL_USE_SETTINGS_MANAGER
	isettings = slim_handle_lock(iself->fSettingsManager);
	*out_width = isettings->fEBLSettings.fDefaultPanelWidth;
	*out_height = isettings->fEBLSettings.fDefaultPanelHeight;
	slim_handle_unlock(iself->fSettingsManager);
#endif

	slim_handle_unlock(self);
}

void EBL_enablePopupBlocker(hEBL self, slim_int in_block)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fBlockPopup, in_block);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

slim_int EBL_getPopupBlockerStatus(hEBL self)
{
	slim_int		ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fBlockPopup;
#endif

	return ret;
}

#ifdef SLIM_CONFIG_USE_HBBTV

slim_bool EBL_mayOpenWindow(hEBL self, TBrowserCommand *in_cmd)
{
	sEBL					*iself = slim_nil;
	sEBLSettingsManager			*isettings = slim_nil;
	slim_bool	ret = slim_false;
	iself = slim_handle_lock(self);
	isettings = slim_handle_lock(iself->fSettingsManager);

	if (isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_NO_POPUP ||
		(isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_UNWANTED_POPUPS &&
		!TBrowser_DetermineUnwantedPopup(iself->browserLib->fBrowser, in_cmd)))
	{
		ret = slim_true;
	}

	slim_handle_unlock(iself->fSettingsManager);
	slim_handle_unlock(self);

	return ret;
}

#endif

void EBL_setActiveMemoryHandler(hEBL self, slim_int in_mem)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fActiveMemoryHandler, in_mem);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}


slim_int EBL_getActiveMemoryHandler(hEBL self)
{
	slim_int		ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fActiveMemoryHandler;
#endif

	return ret;
}

void EBL_setActiveMemoryHandlerInfo(hEBL self, slim_int in_info)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fMemoryHandlerInfo, in_info);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

slim_int EBL_getActiveMemoryHandlerInfo(hEBL self)
{
	slim_int	ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fMemoryHandlerInfo;
#endif

	return ret;
}


void EBL_setScrollBarSize(hEBL self, slim_int in_size)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet	set;

	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fScrollbarSize, in_size);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

void EBL_sendResizeEvent(hEBL self, slim_int in_width, slim_int in_height)
{
	sEBL*	iself;
	sEBLPanel	*ipanel;
	
	TRect		r;
	slim_int VirtualWidth;
	slim_int VirtualHeight;
	
	iself = (sEBL *)slim_handle_lock(self);	
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	ipanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

	if(ipanel->fFixedWindowMode)
	{
		VirtualHeight = ipanel->fVirtualHeight;
		VirtualWidth = ipanel->fVirtualWidth;
		TRect_SetXYWH(&r,0, 0, VirtualWidth, VirtualHeight);
	}
	else 
	{
		slim_int dx = 0;
 		slim_int dy = 0;
 		EBLPanel_getPanelOffset(iself->currentpanel, &dx, &dy);
 		TRect_SetXYWH(&r, 0+dx, 0+dy, in_width, in_height);
#if 0
		iTWnd* iwnd = slim_nil;
		iwnd =(iTWnd *)slim_handle_lock(ipanel->browserPanel);		
		TRect_SetXYWH(&r, iwnd->fBoundRect.fX, iwnd->fBoundRect.fY, iwnd->fBoundRect.fWidth, iwnd->fBoundRect.fHeight);
		slim_handle_unlock(ipanel->browserPanel);
#endif
		}
	
	TBrowserCompo_Reshape(ipanel->browserPanel, &r);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_setRapidRendering(hEBL self, slim_bool in_rapid)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif
	
#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fRapidRendering, in_rapid);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

void EBL_setUserAgent(hEBL self, slim_char* in_user_agent)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	TBrowserPrefSet		set;

	EBL_initializeBrowserPrefSet(&set, slim_false);
	EBL_setBrowserPrefSet(&set, fNavigatorUserAgent, String_NewCS(in_user_agent));
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, &set, slim_nil, slim_nil);
#else
	EBL_activatePrefSets(self, &set, slim_nil);
#endif
	EBL_finalizeBrowserPrefSet(&set);
#endif	
}

void EBL_sendMouseEvent(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_delta)
{
	sEBL		*iself;
	sEBLPanel	*ipanel;
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	TRect root_rect;
	TRect r;
	TRect frame_absolute_r;
	TPLPlate				right_scrollbar, bottom_scrollbar;
	TPLPlate				root_pane, focused_pane;
	TPL						*pwscontext;
	slim_int                right_scrollbar_width = 0;
	slim_int                bottom_scrollbar_width = 0;
	
#endif
#ifdef SLIM_CONFIG_USE_WIDGET
	slim_int	window_type;
#endif

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	ipanel = slim_handle_lock(iself->currentpanel);

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	pwscontext = (TPL *)TBrowserWindow_GetPWSContext(ipanel->bw)->fImplementation;
	root_pane = TPL_GetRootPane(pwscontext);
	focused_pane = TPL_GetFocusedPane(pwscontext);
	right_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
	bottom_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);
	right_scrollbar_width = TPLScrollBar_GetWidth(right_scrollbar);
	bottom_scrollbar_width = TPLScrollBar_GetWidth(bottom_scrollbar);

	EBLPanel_getPanelRect(iself->currentpanel,&root_rect);
	if (focused_pane && ipanel->bw->fFocusedPane)
	{
		r = ipanel->bw->fFocusedPane->fPageLayout.fDrawRect;
		TPLPane_ConvertRectToGlobal(focused_pane, &r, &frame_absolute_r);
	}
	else
	{
		frame_absolute_r.fX = root_rect.fX;
		frame_absolute_r.fY = root_rect.fY;
		frame_absolute_r.fWidth = root_rect.fWidth - right_scrollbar_width;
		frame_absolute_r.fHeight = root_rect.fHeight - bottom_scrollbar_width;
	}
	if (in_x >= frame_absolute_r.fX && in_y >= frame_absolute_r.fY 
				&& in_x <= frame_absolute_r.fWidth + frame_absolute_r.fX && in_y <= frame_absolute_r.fHeight + frame_absolute_r.fY )
	{
		switch (iself->fSwiftNaviType)
		{
		case EBL_E_SWIFTNAVI_TYPE_NORMAL:
			EBL_HandleSwiftNavi(self, in_event_type, in_x, in_y);
			break;
			
		case EBL_E_SWIFTNAVI_TYPE_SMOOTH_DRAG:
			EBL_HandleSmoothDrag(self, in_event_type, in_x, in_y);
			break;
			
		case EBL_E_SWIFTNAVI_TYPE_SMART_NAVI:
			EBL_HandleSmartNavi(self, in_event_type, in_x, in_y);
			break;
			
		default:
			break;
		}
	}

#endif
#ifdef SLIM_CONFIG_USE_WIDGET
	window_type = TBrowserWindow_WindowType(ipanel->bw);
#endif
#ifdef EBL_USE_EVENTLISTENER
	switch (in_event_type)
	{

		case SLIM_EVENT_MOUSEMOVE:
		{
/*#ifdef SLIM_CONFIG_USE_WIDGET
			if (window_type == SLIM_BRWIN_TYPE_WIDGET) {
				slim_int dx = 0;
				slim_int dy = 0;

				dx = in_x - point_x;
				dy = in_y - point_y;

				TRect_SetXYWH(&root_rect, dx + root_rect.fX, dy + root_rect.fY, root_rect.fWidth, root_rect.fHeight);
				TBrowserCompo_Reshape(ipanel->browserPanel, &root_rect);
			}
#endif*/
			TUIEventHandler_EmitMouseMoveEvent(iself->fUIEventHandler,
											   &ipanel->fAWSEventListenerMouse, in_x, in_y, in_modifiers);
			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
#ifdef SLIM_CONFIG_USE_WIDGET
			if (window_type == SLIM_BRWIN_TYPE_WIDGET) {
				point_x = in_x;
				point_y = in_y;
			}
#endif
			TUIEventHandler_EmitMouseDownEvent(iself->fUIEventHandler,
											   &ipanel->fAWSEventListenerMouse,
											   in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_modifiers, 1);
			break;
		}
		case SLIM_EVENT_DBLCLICK:
			{
#ifdef SLIM_CONFIG_USE_WIDGET
				if (window_type == SLIM_BRWIN_TYPE_WIDGET) {
					point_x = in_x;
					point_y = in_y;
				}
#endif
				TUIEventHandler_EmitDblClickEvent(iself->fUIEventHandler,
					&ipanel->fAWSEventListenerMouse,
					in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_modifiers);
				break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			TUIEventHandler_EmitMouseUpEvent(iself->fUIEventHandler,
											 &ipanel->fAWSEventListenerMouse,
											 in_x, in_y, SLIM_MOUSEBUTTON_LEFT, in_modifiers, 1);

			TUIEventHandler_EmitClickEvent(iself->fUIEventHandler,
										   &ipanel->fAWSEventListenerMouse, in_x, in_y,
										   SLIM_MOUSEBUTTON_LEFT, in_modifiers, 1);
			break;
		}
	}

#else
#ifdef EBL_USE_MULTIPLE_THREADS
	EBL_postEvent(self, in_event_type, in_x, in_y, in_delta, 0, in_modifiers, 0);
#else
	EBL_sendEvent(self, in_event_type, in_x, in_y, in_delta, 0, in_modifiers, 0);
#endif
#endif

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_sendKeyCharEvent(hEBL self, slim_word keycode, slim_word keychar, slim_int in_modifiers)
{
	sEBL			*iself = slim_nil;
	
#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener	*evl;
	sEBLPanel			*ipanel;
#endif
	
	iself = slim_handle_lock(self);

	if (iself->browserLib->fBrowser->fBrowserWindowClass.fBrowserWindow->fFocusedPane)
	{
		
#ifdef EBL_USE_PAN_ZOOM
		if (EBL_onKeyPressPanZoom(self, keycode) == slim_true)
		{
			return;
		}
#endif
#ifdef EBL_USE_EVENTLISTENER
		
		ipanel = slim_handle_lock(iself->currentpanel);
		evl = &ipanel->fAWSEventListenerKey;
		
		if (evl)
		{
			TUIEventHandler_EmitKeyCharEvent(iself->fUIEventHandler, evl, keychar, 0);
		}
		
		slim_handle_unlock(iself->currentpanel);

#else
#ifdef EBL_USE_MULTIPLE_THREADS
		EBL_postEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#else
		EBL_sendEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#endif
#endif

	} 
	
	slim_handle_unlock(self);
}

void EBL_sendKeyPressEvent(hEBL self, slim_word keycode, slim_word keychar, slim_int in_modifiers)
{
	sEBL			*iself = slim_nil;

#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener	*evl;
	sEBLPanel			*ipanel;
#endif
	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	if (iself->browserLib->fBrowser->fBrowserWindowClass.fBrowserWindow->fFocusedPane)
	{

#ifdef EBL_USE_PAN_ZOOM
		if (EBL_onKeyPressPanZoom(self, keycode) == slim_true)
		{
			return;
		}
#endif
#ifdef EBL_USE_EVENTLISTENER
		ipanel = slim_handle_lock(iself->currentpanel);
		evl = &ipanel->fAWSEventListenerKey;

		if (evl)
		{
#ifdef STB_PATCHES_219
			TUIEventHandler_EmitKeyPressEvent(iself->fUIEventHandler, evl, keycode, keychar, in_modifiers);
#else
			TUIEventHandler_EmitKeyPressEvent(iself->fUIEventHandler, evl, keycode, keychar, 0);
#endif
		}

		slim_handle_unlock(iself->currentpanel);
		
#else
#ifdef EBL_USE_MULTIPLE_THREADS
		EBL_postEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#else
		EBL_sendEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#endif
#endif

	}

	slim_handle_unlock(self);
}

void EBL_sendKeyReleaseEvent(hEBL self, slim_word keycode, slim_word keychar)
{

	sEBL			*iself;

#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener	*evl;
	sEBLPanel			*ipanel;
#endif

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}

	if (iself->browserLib->fBrowser->fBrowserWindowClass.fBrowserWindow->fFocusedPane)
	{

#ifdef EBL_USE_EVENTLISTENER

		ipanel = slim_handle_lock(iself->currentpanel);

		evl = &ipanel->fAWSEventListenerKey;

		if (evl)
		{
			TUIEventHandler_EmitKeyUpEvent(iself->fUIEventHandler, evl, keycode, 0);
		}

		slim_handle_unlock(iself->currentpanel);

#else
#ifdef EBL_USE_MULTIPLE_THREADS
		EBL_postEvent(self, SLIM_EVENT_KEYRELEASE, 0, 0, keycode, keychar, 0, 0);
#else
		EBL_sendEvent(self, SLIM_EVENT_KEYRELEASE, 0, 0, keycode, keychar, 0, 0);
#endif
#endif
	}

	slim_handle_unlock(self);
}

void EBL_setFocusInfoCB(hEBL self,
							EBL_onFocusInfoType in_proc, void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->focusinfoproc = in_proc;
	iself->focusinfoproc_arg = in_arg;

	slim_handle_unlock(self);
}

#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY

EBL_CB_drawafterfocusoutline gDrawAfterFocusOutlineproc = slim_nil;

void EBL_RegisterCB_drawafterfocusoutline(hEBL self, EBL_CB_drawafterfocusoutline in_proc)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->fDrawAfterFocusOutlineproc = in_proc;
        gDrawAfterFocusOutlineproc = in_proc;

	slim_handle_unlock(self);
}
#endif
#endif

void EBL_setScrollInfoCB(hEBL self, EBL_onScrollInfoType in_proc,
									void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->scrollinfoproc = in_proc;
	iself->scrollinfoproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setVPStateInfoCB(hEBL self,
						  EBL_onVirtualPointerStateInfoType in_proc,
						  void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->virtualpointerproc = in_proc;
	iself->virtualpointerproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setMouseCursorCB(hEBL self, EBL_onSetMouseCursorType in_proc,
						  void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->setmousecursorproc = in_proc;
	iself->setmousecursorproc_arg = in_arg;
	slim_handle_unlock(self);
}

TFocusHandler* EBL_setFocusHandler(hEBL self, TFocusHandler *in_handler)
{
	TFocusHandler *out_handler = slim_nil;

	sEBL	*iself = slim_handle_lock(self);

	out_handler = iself->browserLib->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP];

	in_handler->fBrowser = iself->browserLib->fBrowser;
	in_handler->fType = SLIM_NF_BRFOCUS_TYPE_CUSTOM;
	iself->browserLib->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP] = in_handler;
	slim_handle_unlock(self);

	return out_handler;
}

void EBL_completeTextInput(hEBL self)
{	
	EBL_resume(self);
}

void EBL_setSelectedUploadFile(hEBL self, void *in_control,
										 slim_char* in_buf)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TString text = String_NewCS(in_buf);
	TPWSFileSelectControl_SetFullPath((TAWSControl) in_control, text);
	TPWSFileSelectControl_SetDisplayName((TAWSControl)in_control, text);
	TString_Delete(text);
#endif
}

void EBL_completeFileSelection(hEBL self)
{	
	EBL_resume(self);
}

void EBL_setTextInputCB(hEBL self, EBL_onTextInputType in_proc, void* in_arg)
{
	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);
	iself->texteditorproc = in_proc;
	iself->texteditorproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setFileUploadCB(hEBL self,
						 EBL_onFileControlBrowseType in_filecontrolproc,
									void* in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->filecontrolbrowseproc = in_filecontrolproc;
	iself->filecontrolbrowseproc_arg = in_arg;

	iself->browserLib->fBrowser->fPageDepotClass.fPrepareSpecialFileQueryDataSetCallBack
									= EBL_FileUploadEncodeFileCallback;
	slim_handle_unlock(self);
}

void EBL_setUIUpdateCB(hEBL self, EBL_onUIUpdateType in_proc, void* in_arg)
{
	sEBL* iEBL;

	iEBL = slim_handle_lock(self);
	iEBL->uiproc = in_proc;
	iEBL->uiproc_arg = in_arg;
	slim_handle_unlock(self);
}

#ifdef EBL_USE_DOWNLOADER
void EBL_setDownloaderCB(hEBL self, EBL_onDownloadType in_proc, void* in_arg)
{
	sEBL* iEBL;
	sEBLDownloader* downloader;

	iEBL = slim_handle_lock(self);
	if (iEBL->fDownloader)
	{
		downloader = slim_handle_lock(iEBL->fDownloader);
		downloader->downloadproc = in_proc;
		downloader->downloadproc_arg = in_arg;
		slim_handle_unlock(iEBL->fDownloader);
	}
	slim_handle_unlock(self);
}
#endif

void EBL_completeFileBrowserControl(hEBL self)
{
	sEBL*	iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowserLib_Resume(iself->browserLib);
	slim_handle_unlock(self);
}

void EBL_setWMLButtonsUpdateCB(hEBL self, EBL_onWMLButtonsType in_proc, void* in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->wmlbuttonsproc = in_proc;
	iself->wmlbuttonsproc_arg = in_arg;

	slim_handle_unlock(self);
}

void EBL_getTextInput(hEBL self, void* in_arg, slim_char* inout_buf, slim_int* inout_buflen)
{
	TString		str = 0;
	slim_char	*c;

#ifdef STB_PATCHES_ONCHANGE
	sEBL *iself=slim_handle_lock(self);
#endif /* STB_PATCHES_ONCHANGE */
	if (inout_buflen)
	{

#ifdef SLIM_CONFIG_USE_PLATE
		str = TPWSTextControl_GetText((TAWSControl)in_arg);
#else
		str = TTextBoxCompo_TString((TWnd)in_arg);
#endif

		if (str)
		{
			if (inout_buflen)
			{
				*inout_buflen = TString_Length(str);
			}
#ifdef STB_PATCHES_ONCHANGE
			c = TString_Lock(str);
			if(slim_strcmp(SLIM_T(""),c)!=0)
			{
				
				if(!iself->fTempInputString){
						iself->fTempInputString=slim_memory_alloc(sizeof(slim_char)*(slim_strlen(c)+1));
						slim_strcpy(iself->fTempInputString, c);
				}
			}
			TString_Unlock(str);
			
#endif  /*STB_PATCHES_ONCHANGE*/
			
			if (inout_buf)
			{
				c = TString_Lock(str);
				if (c)
				{
					slim_strcpy(inout_buf, c);
				}
				TString_Unlock(str);
			}
		}
#ifdef STB_PATCHES_ONCHANGE
		else
			iself->fTempInputString = slim_nil;
#endif /* STB_PATCHES_ONCHANGE */
	}
#ifdef  STB_PATCHES_ONCHANGE
	slim_handle_unlock(self);
#endif /* STB_PATCHES_ONCHANGE */
}

void EBL_setTextInput(hEBL self, void* in_arg, slim_char* in_buf, slim_int in_buflen)
{
#ifdef STB_PATCHES_ONCHANGE
    sEBL *iself=slim_handle_lock(self);
	TPageDepot *page=&(iself->browserLib->fBrowser->fBrowserPane->fPageDepot);
#endif /* STB_PATCHES_ONCHANGE*/
#ifdef SLIM_CONFIG_USE_PLATE
	EBL_PLTextResultProc(self, EBL_E_TEXTBOX_RESULT_OK, in_buf, in_buflen, in_arg);
#else
	TTextBoxCompo_SetSS((TWnd)in_arg, in_buf, in_buflen);
	TTextBoxCompo_SetSelectedRange((TWnd)in_arg, 0, 0, 0);
#endif
#ifdef STB_PATCHES_ONCHANGE
	if(iself->fTempInputString==slim_nil){
		if(in_buf!=slim_nil){
			TPageDepot_FireOnChange(page, TPageDepot_LocateItem(page, page->fPane->fFocusedEventTarget),slim_true);
		}else{

		}
	}else{
		if(in_buf!=slim_nil){
			if(slim_strcmp(iself->fTempInputString,in_buf)!=0)
				TPageDepot_FireOnChange(page, TPageDepot_LocateItem(page, page->fPane->fFocusedEventTarget),slim_true);
		}else{
			TPageDepot_FireOnChange(page, TPageDepot_LocateItem(page, page->fPane->fFocusedEventTarget),slim_true);
		}
		slim_memory_free(iself->fTempInputString);
		iself->fTempInputString=slim_nil;
	}
		
	

	slim_handle_unlock(self);
#endif /* STB_PATCHES_ONCHANGE*/
}

void EBL_setBookmarkCategoryPath(hEBL self, slim_char* in_filename)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
	
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fBookmarkPath, String_NewCS(in_filename));
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

slim_bool EBL_loadSettingsFromFile(hEBL self, slim_char* in_filename,
									sEBLPrefSet* inout_EBLPref,
									TBrowserPrefSet* inout_browserPref)
{
	return EBLSettingsManager_loadFromFile(self, in_filename,
										   inout_EBLPref, inout_browserPref);
}

slim_bool EBL_saveSettingsToFile(hEBL self, slim_char* in_filename,
									   sEBLPref* in_EBLPref,
									   TBrowserPref* in_browserPref)
{
	return EBLSettingsManager_saveToFile(self, in_filename, in_EBLPref,
										 in_browserPref);
}

slim_bool EBL_loadSettingsFromBuffer(hEBL self, slim_byte* in_buffer,
									  slim_int in_bufferLen,
									  sEBLPrefSet* inout_EBLPref,
									  TBrowserPrefSet* inout_browserPref)
{
	return EBLSettingsManager_loadFromBuffer(self, in_buffer,
											 in_bufferLen, inout_EBLPref,
											 inout_browserPref);
}

slim_bool EBL_saveSettingsToBuffer(hEBL self, slim_byte* inout_buffer,
									slim_int* inout_bufferLen,
									sEBLPref* in_EBLPref,
									TBrowserPref* in_browserPref)
{
	return EBLSettingsManager_saveToBuffer(self, inout_buffer,
										inout_bufferLen, in_EBLPref,
										in_browserPref);
}

slim_bool EBL_loadEnvSettings(hEBL self, sEBLEnvironmentPrefs *in_envPrefs)
{
	slim_bool			ret = slim_false;
	slim_int			retIni = SLIM_E_GENERIC;

	retIni = EBL_readEnvFromIniFile(self, in_envPrefs);

	if (SLIM_E_OK == retIni)
	{
		ret = slim_true;
	}

	return ret;
}

slim_bool EBL_setMaxBookmarkCount(hEBL self, slim_int in_maxNumber)
{
	slim_bool			ret = slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*			iself;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkManager_setMaxBookmarks(iself->fBookmarkManager, in_maxNumber);	
	}
	slim_handle_unlock(self);

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fMaxNumberBookmarks, in_maxNumber);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

#ifdef STB_PATCHES_138

/* Supporting functions for historymanager */
slim_bool EBL_editHistoryItem(hEBL self, slim_int in_id,
slim_char* in_customValue)
{
	slim_bool ret = slim_false;
#ifdef EZB_USE_HISTORY_MANAGER
	sEBL	*iself;

	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLHistoryManager_updateHistoryItem(iself->fHistoryManager,
		  in_id, in_customValue);

	slim_handle_unlock(self);
#endif
	return ret;
}

#endif /*STB_PATCHES_138*/

slim_int EBL_addBookmark(hEBL self, slim_char* in_url,
								slim_char* in_title,
								slim_char* in_description,
								slim_int in_category,
								slim_char* in_customValueOne,
								slim_char* in_customValueTwo,
								slim_char* in_customValueThree)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBLPanel *ipanel;	
	sEBL *iself;
	TString tmpTitleT = 0;
	TString tmpURLT = 0;
	slim_int	urlLength = 0;
	TBrowser* iBrowser;
	slim_int err, mode;

	iself = (sEBL *)slim_handle_lock(self);	

	if (iself->currentpanel)
	{
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);

		/* Add current internet page as bookmark */
		if (in_url == slim_nil)
		{
			iBrowser = EBL_getBrowser(self);
			mode = iBrowser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
			err = TBrowser_PaneMakeURLReadableString(iBrowser, TBrowserWindow_RootPane(ipanel->bw),
					LangSetInfo_GetArchCharSet(iBrowser->fPref.fI18NArchLangSet), mode, &tmpURLT);
			
			/*tmpURLT = TBrowser_WindowMakeRootPaneURL(iself->browserLib->fBrowser, ipanel->bw);*/
			if ( (tmpURLT) && (SLIM_E_OK == err) )
			{
				urlLength = TString_Length(tmpURLT);
				in_url = TString_Lock(tmpURLT);
				TString_Unlock(tmpURLT);		

				if (in_url && in_title == slim_nil)
				{
					tmpTitleT = TBrowser_WindowMakeRootPaneTitle(iself->browserLib->fBrowser, ipanel->bw);
					if (tmpTitleT)
					{
						in_title = TString_Lock(tmpTitleT);
						TString_Unlock(tmpTitleT);
					}
				}
			}
		}
		else
		{
			urlLength = slim_strlen(in_url);
		}

		
		if ((urlLength > 0) && 
			/*bug fix for bug-503*/(0 != slim_strcmp(in_url, SLIM_T("about:blank"))))
		{
			/*bug fix for bug-499*/
			if(slim_nil == in_customValueThree || !slim_strlen(in_customValueThree))
			{
				in_customValueThree = in_url;
			}	
			ret = EBLBookmarkCategoryManager_addBookmark(iself->fBookmarkManager, in_url,
				  in_title, in_description, in_category, in_customValueOne,
				  in_customValueTwo, in_customValueThree, slim_true);

#ifdef EBL_USE_SECUREFILE_MANAGER
			if (ret > 0)
			{
				/* Save new bookmark list */
				if (EBLBookmarkCategoryManager_SaveFiles(iself->fBookmarkManager, in_category)
					!= EBL_BF_SECURE_FILE_OK)
				{
					ret = 0;
				}
			}
#endif
		}

		slim_handle_unlock(iself->currentpanel);

		if(tmpURLT)
			TString_Delete(tmpURLT);
		if(tmpTitleT)
			TString_Delete(tmpTitleT);
	}
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_bool EBL_deleteBookmark(hEBL self, slim_int in_id, slim_int in_category)
{
	slim_bool	retBool;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*	iself;
	slim_int	retInt; 
	iself = (sEBL *)slim_handle_lock(self);	
	retBool = EBLBookmarkCategoryManager_deleteBookmark(iself->fBookmarkManager,
														in_id, in_category);
	retInt = EBLBookmarkCategoryManager_SaveFiles(iself->fBookmarkManager,
												  in_category);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retBool;
}

void EBL_deleteAllBookmarks(hEBL self)
{
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL*				iself;
	sEBLBookmarkManager*		ibookmarks;
	slim_int	i;

	iself = (sEBL *)slim_handle_lock(self);	
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

	for (i = 0; i < ibookmarks->fCurrentNumberCategories; i++)
 	{
		EBLBookmarkCategoryManager_deleteAllBookmarksOfCategory
								   (iself->fBookmarkManager, i);
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
}

slim_bool EBL_editBookmark(hEBL self, slim_int* in_out_id, slim_char* in_url,
		  slim_char* in_title, slim_char* in_description, slim_int in_category,
		  slim_int in_categoryOld, slim_char* in_customValueOne, slim_char* in_customValueTwo,
		  slim_char* in_customValueThree)
{
	slim_bool ret=slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLBookmarkCategoryManager_updateBookmark(iself->fBookmarkManager, in_out_id, in_url,
													in_title, in_description, in_category,
													in_categoryOld, in_customValueOne,
													in_customValueTwo, in_customValueThree);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getFirstBookmark(hEBL self, slim_char* out_url, slim_int* in_out_urlLen,
									slim_char* out_title, slim_int* in_out_titleLen,
									slim_char* out_description, slim_int* in_out_descriptionLen,
									slim_int in_category, slim_char* out_customValueOne,
									slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
									slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
									slim_int* in_out_customValueThreeLen)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	/* Check if bookmarkmanager is registered */
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getFirstBookmark(iself->fBookmarkManager,
			  out_url, in_out_urlLen, out_title, in_out_titleLen,
			  out_description, in_out_descriptionLen, in_category, out_customValueOne,
			  in_out_customValueOneLen, out_customValueTwo,
			  in_out_customValueTwoLen, out_customValueThree,
			  in_out_customValueThreeLen);
	}

	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getNextBookmark(hEBL self, slim_char* out_url,
								   slim_int* in_out_urlLen, slim_char* out_title,
								   slim_int* in_out_titleLen, slim_char* out_description,
								   slim_int* in_out_descriptionLen, slim_int in_category,
								   slim_char* out_customValueOne, slim_int* in_out_customValueOneLen,
								   slim_char* out_customValueTwo, slim_int* in_out_customValueTwoLen,
								   slim_char* out_customValueThree, slim_int* in_out_customValueThreeLen)
{
	slim_int ret=-1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	ret = EBLBookmarkCategoryManager_getNextBookmark(iself->fBookmarkManager, out_url,
		  in_out_urlLen, out_title, in_out_titleLen, out_description,
		  in_out_descriptionLen, in_category, out_customValueOne, in_out_customValueOneLen,
		  out_customValueTwo, in_out_customValueTwoLen, out_customValueThree, in_out_customValueThreeLen);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;

}

slim_int EBL_getNthBookmark(hEBL self, slim_int in_id, slim_char *out_url,
								  slim_int *inout_urlLen, slim_char *out_title,
								  slim_int* inout_titleLen, slim_char* out_description,
								  slim_int* inout_descriptionLen, slim_int in_category,
								  slim_char* out_customValueOne, slim_int* inout_customValueOneLen,
								  slim_char* out_customValueTwo, slim_int* inout_customValueTwoLen,
								  slim_char* out_customValueThree, slim_int* inout_customValueThreeLen)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getNthBookmark(iself->fBookmarkManager,
			  in_id, out_url, inout_urlLen, out_title, inout_titleLen,
			  out_description, inout_descriptionLen, in_category,
			  out_customValueOne, inout_customValueOneLen, out_customValueTwo,
			  inout_customValueTwoLen, out_customValueThree,
			  inout_customValueThreeLen);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkIndex(hEBL self, slim_int in_pix, slim_int in_category)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getBookmarkIndex(iself->fBookmarkManager,
				in_pix, in_category);
	}
	
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkPixByIndex(hEBL self, slim_int in_index, slim_int in_category)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getBookmarkPixByIndex(iself->fBookmarkManager,
				in_index, in_category);
	}
	
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkByURL(hEBL self, slim_char* in_url, slim_int* out_category)
{
	slim_int	retval = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL*	iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		retval = EBLBookmarkCategoryManager_getBookmarkIfExists
		 		 (iself->fBookmarkManager, in_url, out_category);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_int EBL_getBookmarkCountInCategory(hEBL self, slim_int in_category)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	ret = EBLBookmarkCategoryManager_getCountBookmarksInCategory(iself->fBookmarkManager, in_category);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret ;
}

slim_int EBL_getAllBookmarkCount(hEBL self)
{
	slim_int				ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL*				iself;

	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLBookmarkCategoryManager_countAllBookmarks(iself->fBookmarkManager);
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getFirstBookmarkCategory(hEBL self, slim_char* in_out_categoryName,
 								    slim_int* in_out_categoryNameLength,
 								    slim_int* out_customValueOne, slim_int* out_customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_getFirstCategory(iself->fBookmarkManager,
						in_out_categoryName, in_out_categoryNameLength,
						out_customValueOne,	out_customValueTwo);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getNextBookmarkCategory(hEBL self, slim_char* in_out_categoryName,
								   slim_int* in_out_categoryNameLength,
								   slim_int* out_customValueOne,
								   slim_int* out_customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_getNextCategory(iself->fBookmarkManager,
					self, in_out_categoryName, in_out_categoryNameLength,
					out_customValueOne,	out_customValueTwo);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_addBookmarkCategory(hEBL self, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;
	slim_int retval;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_addCategory
			  (self, in_categoryName,
			   in_customValueOne, customValueTwo);
	}
	if (ret >= 0)
	{
		/* Save new category list */
		retval = EBLBookmarkCategoryManager_SaveCategories(iself->fBookmarkManager);
	}


	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_bool EBL_editBookmarkCategory(hEBL self, slim_int in_id,
								  slim_char* in_categoryName,
								  slim_int in_customValueOne,
								  slim_int in_customValueTwo)
{
	slim_bool retval = slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		retval = EBLBookmarkCategoryManager_updateCategory(iself->fBookmarkManager,
							  		 	in_id, in_categoryName, in_customValueOne,
										in_customValueTwo);
	}
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_bool EBL_deleteBookmarkCategory(hEBL self, slim_int in_categoryID, slim_int move)
{
	slim_bool	retval;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL	*iself;

	iself = (sEBL *)slim_handle_lock(self);
	retval = EBLBookmarkCategoryManager_deleteCategory(iself->fBookmarkManager,
									   				   in_categoryID, move);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_int EBL_getBookmarkCategoryCount(hEBL self)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getNumCategories(iself->fBookmarkManager);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom, TRect* in_rect)
{
#ifdef EBL_USE_PAN_ZOOM
	sEBL* iBrowser;

	iBrowser = (sEBL*)slim_handle_lock(self);
	iBrowser->fPanZoomMode = in_panzoom;
	iBrowser->fHollowRect = *in_rect;
	slim_handle_unlock(self);
#endif
}

slim_bool EBL_getPanZoomInfo(hEBL self, TRect* out_rect)
{
	slim_bool ret = slim_false;
#ifdef EBL_USE_PAN_ZOOM
	sEBL* iBrowser;

	iBrowser = (sEBL*)slim_handle_lock(self);
	ret = iBrowser->fPanZoomMode;
	*out_rect = iBrowser->fHollowRect; 
	slim_handle_unlock(self);
#endif
	return ret;
}



slim_bool EBL_onKeyPressPanZoom(hEBL self, slim_word keycode)
{
#ifdef EBL_USE_PAN_ZOOM
	sEBL* iself;
	TBrowserPane* pane;
	sEBLPanel* ipanel;
	slim_bool panzoom;
	slim_int dx,dy;
	slim_bool repaint = slim_false;
#endif
	slim_bool ret = slim_false;
#ifdef EBL_USE_PAN_ZOOM
	iself = (sEBL *)slim_handle_lock(self);
	panzoom = (iself->fPanZoomMode && iself->currentpanel);
	if (panzoom)
	{
		slim_int oldtop, oldleft;
		TRect contentrect;
		slim_bool upborder, downborder, leftborder, rightborder;
		slim_int cw,ch,dw,dh;
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
		pane = TBrowserWindow_RootPane(ipanel->bw);
		oldtop = pane->fPageLayout.fDisplayTop;
		oldleft = pane->fPageLayout.fDisplayLeft;
		dw = pane->fPageLayout.fDocumentWidth;
		dh = pane->fPageLayout.fDocumentHeight;
		cw = TPageLayout_ContentWidth(&pane->fPageLayout);
		ch = TPageLayout_ContentHeight(&pane->fPageLayout);
		TRect_SetXYWH(&contentrect,0,0,cw,ch);
		
		switch(keycode)
		{
		case SLIM_VK_LEFT:
			dx = -ipanel->fPanZoomStepSize;
			dy = 0;
			break;
		case SLIM_VK_RIGHT:
			dx = ipanel->fPanZoomStepSize;
			dy = 0;
			break;
		case SLIM_VK_DOWN:
			dx = 0;
			dy = ipanel->fPanZoomStepSize;
			break;
		case SLIM_VK_UP:
			dx = 0;
			dy = -ipanel->fPanZoomStepSize;
			break;
		case SLIM_VK_ENTER:
			panzoom = slim_false;
			if (ipanel->fZoomed == slim_true)
			{
				EBLPanel_setMag(iself->currentpanel,1,1);
				ipanel->fZoomed = slim_false;
				ipanel->fScrollRequested = slim_true;
				ipanel->fScrollRequestedWithRect = slim_false;
				ipanel->fScrollX = (oldleft+ipanel->fPanZoomRect.fX)*ipanel->fDenominatorZoomed/ipanel->fNumeratorZoomed;
				ipanel->fScrollY = (oldtop+ipanel->fPanZoomRect.fY)*ipanel->fDenominatorZoomed/ipanel->fNumeratorZoomed;
				EBLPanel_setPanZoom(iself->currentpanel, slim_false, 30, 1);
			}
			else
			{
				ipanel->fZoomed = slim_true;
				EBLPanel_setMag(iself->currentpanel,
					ipanel->fNumeratorZoomed,ipanel->fDenominatorZoomed);
				ipanel->fScrollRequested = slim_true;
				ipanel->fScrollRequestedWithRect = slim_true;
				{
					slim_int x,y,w,h;
					w = (cw*ipanel->fNumeratorZoomed)/ipanel->fDenominatorZoomed;
					h = (ch*ipanel->fNumeratorZoomed)/ipanel->fDenominatorZoomed;
					x = oldleft*ipanel->fNumeratorZoomed/ipanel->fDenominatorZoomed;
					y = oldtop*ipanel->fNumeratorZoomed/ipanel->fDenominatorZoomed;

					/*fScroll will not be used!!*/
					ipanel->fScrollX = 0;
					ipanel->fScrollY = 0;
					TRect_SetXYWH(&ipanel->fRequestRect,x,y,w,h);
				}
				/*EBLPanel_setPanZoom(iself->currentpanel, slim_false, 30);*/
			}
			break;
		default:
			panzoom = slim_false;
			break;
		}
		if (panzoom)
		{

			upborder = downborder = leftborder = rightborder = slim_false;
			if (oldtop == 0)
			{
				upborder = slim_true;
			}
			if (oldtop >= dh-ch)
			{
				downborder = slim_true;
			}
			if (oldleft == 0)
			{
				leftborder = slim_true;
			}
			if (oldleft >= dw-cw)
			{
				rightborder = slim_true;
			}
/*			if (!(upborder || downborder || leftborder || rightborder))*/
			{
				TBrowserPane_ScrollBy(pane,dx,dy);
			}
			{
				TRect cont;
/*
				TPageLayout_CalcScrolledPosition(pane, dx, dy, &left, &top);
				new_dx = left - pane->fPageLayout.fDisplayLeft;
				new_dy = top - pane->fPageLayout.fDisplayTop;
*/
				cont = iself->fHollowRect;
/*
				cont.fY = (ch-cont.fHeight)/2;
				cont.fX = (cw-cont.fWidth)/2;
*/
				if ((pane->fPageLayout.fDisplayTop == 0) && (oldtop == pane->fPageLayout.fDisplayTop))
				{
/* we are on the top and no y-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_UP:
						cont.fY -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_DOWN:
						cont.fY += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition(&cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else if ((pane->fPageLayout.fDisplayTop == (dh-ch)) && (oldtop == pane->fPageLayout.fDisplayTop))
				{
/* we are on the bottom and no y-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_UP:
						cont.fY -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_DOWN:
						cont.fY += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else
				{
					switch(keycode)
					{
						case SLIM_VK_DOWN:
						{
							cont.fY += ipanel->fPanZoomStepSize;
							break;
						}
					}
/*
					cont.fY = (ch-cont.fHeight)/2;
					cont.fY += ipanel->fPanZoomStepSize;
					cont.fY = (ch - ipanel->fPanZoomStepSize)/2;
*/
				}
				if ((pane->fPageLayout.fDisplayLeft == 0) && (oldleft == pane->fPageLayout.fDisplayLeft))
				{
/* we are on the left and no x-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_LEFT:
						cont.fX -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_RIGHT:
						cont.fX += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize );
				}
				else if ((pane->fPageLayout.fDisplayLeft == (dw-cw)) && (oldleft == pane->fPageLayout.fDisplayLeft))
				{
/* we are on the right and no x-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_LEFT:
						cont.fX -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_RIGHT:
						cont.fX += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else
				{
					switch(keycode)
					{
						case SLIM_VK_RIGHT:
						{
							cont.fX += ipanel->fPanZoomStepSize;
							break;
						}
					}
/*
					//cont.fX = (cw-cont.fWidth)/2;
					//cont.fX += ipanel->fPanZoomStepSize;
					//cont.fX = (cw-ipanel->fPanZoomStepSize)/2;
*/
				}
				ipanel->fPanZoomRect = cont;
				iself->fHollowRect = cont;
				repaint = slim_true;
			}
		}
		slim_handle_unlock(iself->currentpanel);
	}
	slim_handle_unlock(self);
	if (repaint)
	{
		EBL_sendPaintEvent(self);
	}
	if (panzoom)
	{
		ret = slim_true;
	}
#endif
	return ret;
}

void EBL_getSettingsSnapshot(hEBL self, TBrowserPref* out_browserPrefs,
								   sEBLPref* out_EBLPrefs)
{
	sEBL* iself;
	sEBLSettingsManager* iSettings;

	iself = (sEBL *)slim_handle_lock(self);

	if (out_browserPrefs)
	{
		*out_browserPrefs = iself->browserLib->fBrowser->fPref;
	}
	if (out_EBLPrefs)
	{
#ifdef EBL_USE_SETTINGS_MANAGER
		iSettings = slim_handle_lock(iself->fSettingsManager);
		*out_EBLPrefs = iSettings->fEBLSettings;
#endif
		slim_handle_unlock(iself->fSettingsManager);
	}

	slim_handle_unlock(self);
}

void EBL_sendWMLEnterButtonEvent(hEBL self, slim_int in_arg, slim_int in_index) 
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;
	TBrowserWindow *bw;
	TBrowser *browser;
	TAWSPane pane;
	slim_int type;
	slim_bool optional;
	slim_pix target, pix;
	TAWSEvent event;
	hEBLPanel panel;
	sEBL* iself;
	slim_int buttoncount;

	iself = (sEBL *)slim_handle_lock(self);
	panel = iself->currentpanel;
	browser = iself->browserLib->fBrowser;
	buttoncount = iself->fWMLButtonsCount;
	slim_handle_unlock(self);
	if ((!buttoncount) || (in_index < 0) || (in_index >= buttoncount))
	{
		return;
	}
	bw = EBLPanel_getBrowserWindow(panel);
	support = TPaneCompo_WMLSupport((TAWSPane)in_arg);
	pix = TWMLSupport_Nth( support, in_index );
	TWMLSupport_GetItem( support, pix, &pane, &type, &optional, &target );
	event.fType = SLIM_EVENT_WML_ACTION;
	event.fTargetPane = TBrowserWindow_FocusedPane( bw );
	event.fPageInputPix = target;
	TBrowserPane_NotifyUIEvent(TBrowserWindow_FocusedPane(bw), &event);
#endif
}

slim_int EBL_getFirstHistoryItem(hEBL self, slim_char* out_url,
								 slim_int* inout_urlLen,
								 slim_char* out_title,			
								 slim_int* inout_titleLen,
								 slim_char* out_customValue,
								 slim_int* inout_customValueLen)
{
	/*the following 2 param are not used in 3.5*/
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return 0;
	}

	pix = TSpecList_First(&visit->fList);
	
	out_customValue = slim_nil;
	inout_customValueLen = slim_nil;

	if (out_title)
	{
		*out_title = 0;
	}

	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);
		if (entry.fTitle != 0 )
		{
			if (inout_titleLen )
			{
				
				*inout_titleLen = TString_Length(entry.fTitle);
			}
			if (out_title)
			{
				slim_strncpy(out_title, TString_Lock(entry.fTitle), *inout_titleLen);
				slim_memcpy(&out_title[*inout_titleLen], "\0", 1);
				TString_Unlock(entry.fTitle);
			}
		}
		EBL_getFirstVisitString(self,out_url, inout_urlLen);
	}
	slim_handle_unlock(self);

	return (int)pix;
}
slim_int EBL_getNextHistoryItem(hEBL self, slim_pix in_curpix,slim_char* out_url,
								 slim_int* inout_urlLen,
								 slim_char* out_title,			
								 slim_int* inout_titleLen,
								 slim_char* out_customValue,
								 slim_int* inout_customValueLen)
{
	/*the following 2 param are not used in 3.5*/
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return 0;
	}

	pix = TSpecList_Next(&visit->fList, in_curpix);
	
	out_customValue = slim_nil;
	inout_customValueLen = slim_nil;
	
	if (out_title)
	{
		*out_title = 0;
	}
	
	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);
			
		if (entry.fTitle != 0 )
		{
			if (inout_titleLen )
			{
				
				*inout_titleLen = TString_Length(entry.fTitle);
			}
			if (out_title)
			{
				slim_strncpy(out_title, TString_Lock(entry.fTitle), *inout_titleLen);
				slim_memcpy(&out_title[*inout_titleLen], "\0", 1);
				TString_Unlock(entry.fTitle);
			}
		}
		
			EBL_getNextVisitString(self,pix, out_url, inout_urlLen);
	}
	slim_handle_unlock(self);
	
	return (int)pix;
}

slim_bool EBL_setMaxHistoryItems(hEBL self, slim_int in_maxNumber)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	if (visit)
	{
		visit->fClass->fMaxEntries = in_maxNumber;
		iebl->browserLib->fBrowser->fPref.fMaxVisits = in_maxNumber;
	}	
	slim_handle_unlock(self);

	return visit != slim_nil;
}

slim_int EBL_getHistoryItemsCount(hEBL self)
{
	slim_int count = 0;
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	if (visit)
		count = visit->fList.fBase.fLength;
	slim_handle_unlock(self);
	return count;
}

slim_bool EBL_deleteHistoryItem(hEBL self, slim_int in_id)
{
	/*in_id is actually slim_pix*/
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	slim_pix             item = slim_nil;
	TBrowserVisitEntry	entry;
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_false;
	}
	
	item = EBLList_findItem(&list, (slim_pix)in_id, &entry);
	slim_handle_unlock(self);
	if (item)
		EBLList_removeHistoryItem(visit, item);

	return item != slim_nil;
}

void EBL_deleteAllHistoryItems(hEBL self)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);

	EBLList_removeAll(visit);
	slim_handle_unlock(self);
}

slim_pix EBL_getFirstVisitString(hEBL self, slim_char *out_buf,
												  slim_int *out_buflen)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_nil;
	}

	pix = TSpecList_First(&visit->fList);

	if (out_buflen)
	{
		*out_buflen = 0;
	}

	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);

		if (out_buflen)
		{
			*out_buflen = TURLString_Length(entry.fURL);
		}
		if (out_buf)
		{
			slim_strncpy(out_buf, TURLString_Lock(entry.fURL), *out_buflen);
			slim_memcpy(&out_buf[*out_buflen], "\0", 1);
			TURLString_Unlock(entry.fURL);
		}

		pix = TSpecList_Next(&list, pix);
	}	
	slim_handle_unlock(self);
	return pix;
}

slim_pix EBL_getNextVisitString(hEBL self, slim_pix in_pix, slim_char *out_buf,
												  slim_int *out_buflen)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;
	slim_pix			pix = 0;

	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_nil;
	}

	if (out_buflen)
	{
		*out_buflen = 0;
	}

	if (in_pix && (slim_int)in_pix != (slim_int)-1)
	{
		slim_memset(&entry, 0, sizeof(TBrowserVisitEntry));
		TSpecList_GetItem(&list, in_pix, &entry);
				
		if (out_buflen)
		{
			*out_buflen = TURLString_Length(entry.fURL);
		}
		if (out_buf)
		{
			slim_strncpy(out_buf, TURLString_Lock(entry.fURL), *out_buflen);
			slim_memcpy(&out_buf[*out_buflen], "\0", 1);
			TURLString_Unlock(entry.fURL);
		}
	
		pix = TSpecList_Next(&list, in_pix);
	}
	return pix;
}

slim_int calculateAlignedBufferLen(slim_int in_len)
{
	slim_int	len = 0;

	len = (in_len + 3) / 4;
	len *= 4;
	return len;
}

void EBL_setCurrentVitualCanvas(hEBL self, slim_bool in_fixedwindow, slim_int in_width, slim_int in_height)
{
	sEBL* iself;
	sEBLPanel *iPanel;
	
	if(self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iPanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

		if(iPanel)
		{
			iPanel->fVirtualWidth = in_width;
			iPanel->fVirtualHeight = in_height;
			iPanel->fFixedWindowMode = in_fixedwindow;
		}
		
		slim_handle_unlock(iself->currentpanel);
		slim_handle_unlock(self);
	}
}


slim_bool	EBL_getCurrentVitualCanvas(hEBL self, slim_int *out_width, slim_int *out_height)
{
	slim_bool ret = slim_false;
	
	sEBL* iself;
	sEBLPanel *iPanel;
	
	*out_width = -1;
	*out_height = -1;
	
	if(self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iPanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

		if(iPanel)
		{
			*out_width = iPanel->fVirtualWidth;
			*out_height = iPanel->fVirtualHeight;
			ret = iPanel->fFixedWindowMode;
		}
		
		slim_handle_unlock(iself->currentpanel);
		slim_handle_unlock(self);
	}
	return ret;
}

#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
void EBL_disableAppConsuming(hEBL self, slim_bool in_disable)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowser* br = iself->browserLib->fBrowser;
	br->fDisableAppConsuming = in_disable;
	slim_handle_unlock(self);
}
#endif /* STB_PATCHES_DISABLE_APP_CONSUMING_KEY*/


#ifdef EBL_USE_DRAWATONCE
void EBL_enableDrawAtOnce(hEBL self, slim_bool in_enable)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowser* br = iself->browserLib->fBrowser;
	br->fEnableDrawAtOnce = in_enable;
	slim_handle_unlock(self);
}

void EBL_SyncCommand(TBrowser* self, TBrowserCommand* in_command)
{
#if 0 /* beirong_nds */
	hEBL ebl;

	ebl = (hEBL)self->fApp;
#endif

	if (in_command->fCommandID == SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE)
	{
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
#if 0 /* beirong_nds */
		if (in_command->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE)
		{
			if (self->fEnableDrawAtOnce)
				ForceToReFlush(ebl);
		}
#endif		
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
	}
}

#ifdef STB_PATCHES_CUSTOM_DAO_SYNC
void EBL_SetSyncCommandCB(hEBL self, SyncCommandHandler in_sync_CB)
{
	sEBL	*iself;
	if (slim_nil != self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iself->browserLib->fBrowser->fSyncCommandhandler = in_sync_CB;
		return;
	}
}
#endif /* STB_PATCHES_CUSTOM_DAO_SYNC */

#endif /* EBL_USE_DRAWATONCE */

#ifdef STB_PATCHES_101
#ifdef EZB_USE_SDK_END_SCRIPT_CB
void EBL_SetFinishEventHandlingCallback(hEBL self, void (*pFinishEventHandlingCallback)(slim_opaque in_opaque))
{
	sEBL* iself;
	iself = (sEBL*)slim_handle_lock(self);
	/* end of JS event listener script callback registration */
	iself->browserLib->fBrowser->fPageDepotClass.fFinishEventHandlingCallback = pFinishEventHandlingCallback;

	slim_handle_unlock(self);
}
#endif /*EZB_USE_SDK_END_SCRIPT_CB*/
#endif /* end of patch 101 */

/* Add function definitions */
#ifdef STB_PATCHES_103
#ifdef EZB_USE_HEAP_INFO
#ifdef SLIM_CONFIG_MOD_MEMORY
slim_int EBL_heap_used(void)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank;

	slim_int sum = EBL_heap_main();

	tank = main_tank->fNext;
	while(tank != main_tank)
	{
		sum += EBL_heap_detail((TAttachTank)tank);
		tank = tank->fNext;
	}

	return sum;
}

slim_int EBL_heap_main(void)
{
	TTank *main_tank = Tank_MainTank();

	return (main_tank->fHeapBreak - main_tank->fHeapBase - (main_tank->fRemainingBlocks << SLIM_MEMORY_BLOG)) / 1024;
}

slim_int EBL_heap_detail(TAttachTank in_tank)
{
	TTank *tank = (TTank *)in_tank;

	if(tank == slim_nil)
		return EBL_heap_main();

	return (tank->fHeapBreak - tank->fHeapBase - (tank->fRemainingBlocks << SLIM_MEMORY_BLOG)) / 1024;
}
#endif /* SLIM_CONFIG_MOD_MEMORY */
#endif /* EZB_USE_HEAP_INFO */
#endif /* end of patch 103*/

#ifdef EBL_USE_JAVASCRIPT_EXT
slim_int EBL_StartJSExt(TBrowserPane *self);
void EBL_StartJSExtCommand(TBrowserPane* self)
{
	EBL_StartJSExt(self);
}
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
TWebDataManager* EBL_getWebDataManager(hEBL self)
{
	TWebDataManager *ret;
	sEBL		*iself = slim_handle_lock(self);
	
	ret = &iself->fWebDataManager;
	slim_handle_unlock(self);
	
	return ret;
}

TWebDataIterator* EBL_getRelatedWebData(hEBL self, TAWSControl in_textbox)
{
/*
	slim_bool	ret = slim_false;
	hEBL	self = (hEBL)in_arg;
	TAWSControlInfo info;
	TString tmp;
	slim_char *str;
	CString cstr;
	TString tstr;
	slim_pix info_pix;

	slim_int len=0;
	TWebDataIterator *itr;
	TWebDataManager* webdata;
	char *name;
	sEBL*	iself;
	sEBLPanel*	ipanel;
	int urllen = 0;
	int titlelen = 0;
	unsigned char* url = 0;
	unsigned char* title = 0;
	slim_pix sp;
	iself = (sEBL *)slim_handle_lock(self);
	ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
	webdata = (TWebDataManager *)slim_handle_lock(iself->fWebDataManager);
	if (EBLPanel_canBackForwWithStrings(iself->currentpanel,0,0,&urllen,0,&titlelen))
	{
		url = (unsigned char*)malloc(urllen);
	    title = (unsigned char*)malloc(titlelen);
		EBLPanel_canBackForwWithStrings(iself->currentpanel,0,url,&urllen,title,&titlelen);
	}
	
	
	sp = TPWSControl_GetPix(in_textbox);
	sp = webdata->fLRUFirstPix;
	itr = TWebDataManager_Iterator(&iself->fWebDataManager, sp , SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
	
	
	itr = TWebDataManager_IteratorFromInput(&iself->fWebDataManager, TPWSControl_GetPix(in_textbox),&ipanel->fAWSEventListener, (slim_char*)url, urllen);
	TString_Unlock(info.fName);

	TWebDataManager_IteratorFromPane(webdata, pEvl->uPageInput.fPane, info.fFormPix, info.fPageInputPix, str, len);
	tstr = TWebDataIterator_Name(itr);
	
	tstr = TWebDataManager_PasswordFromSelectedItem(&GetGlue()->fWebDataManager, pEvl->uPageInput.fPane,
		wnd->fFormPix, wnd->fInputPix, str, len, &info_pix);
	if(tstr){
		if(!TWebDataManager_SetPasswordToSelectedForm(&GetGlue()->fWebDataManager, pEvl->uPageInput.fPane, wnd->fFormPix, info_pix)){
			SLIM_DP(("SetError"));
		}
	}
	do {
		tstr = TWebDataIterator_Value(itr);
		if (tstr) {
			tmp = TString_Lock(ts);
			AddString((LPCTSTR)tmp_str);
			TString_Unlock(ts);
			i++;
		}
	}while(TWebDataIterator_Next(itr));
	TWebDataIterator_Finalize(itr);
	
	tmp = TPWSTextControl_GetText(in_textbox);
	if (tmp)
	{
		tmp2 = EBL_ConvertCRLF(TString_Lock(tmp), TString_Length(tmp), SLIM_T("\x0d\x0a"), 2);
		TString_Unlock(tmp);
		if (tmp2)
		{
			ret = EBL_PLTextIMEStart(self, in_textbox, TString_Lock(tmp2), TString_Length(tmp2));
			TString_Unlock(tmp2);
			TString_Delete(tmp2);
		}
	}
	

	if (url)
	{
		free(url);
	}
	slim_handle_unlock(self);
	slim_handle_unlock(iself->currentpanel);
	return itr;
*/

	return 0;
}

/*#endif*/
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
void EBL_webdataRemoveMasterKey(hEBL self)
{
	EBL_RemoveMasterKey(self);
}
#endif

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
void EBL_SetSwiftNaviType(hEBL self, EBLSwiftNaviType in_type)
{
	sEBL		*iself;
	
	iself = slim_handle_lock(self);
	iself->fSwiftNaviType = in_type;	
	slim_handle_unlock(self);
}
#endif

slim_int EBL_getScrollbarSize(hEBL self)
{
	sEBL		*iself;
	sEBLPanel	*ipanel;
	TPLPlate	scrollbar, root_pane;
	TPL			*pwscontext;
	slim_int	scrollbarsize = 0;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	pwscontext = (TPL *)TBrowserWindow_GetPWSContext(ipanel->bw)->fImplementation;
	root_pane = TPL_GetRootPane(pwscontext);
	scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
	scrollbarsize = TPLScrollBar_GetWidth(scrollbar);

	return scrollbarsize;
}

#ifdef STB_PATCHES_113
/*!
 *	\brief <h2>Returns the version number of the current Netfront release.</h2>
 *	\return a constant string containing the Netfront version release number and its type (debug/release)
 */
slim_char* EBL_Netfront_Ver()
{
	static slim_bool initialized = slim_false;										 /*RELEASE*/
	static slim_char version_str[] = "Access Netfront EBL STB Release Version xx.xx.xx DEBUG   compile xx.xx.xxxx";

	if (slim_false == initialized)
	{
		slim_strncpy(version_str+40, NETFRONT_EBL_RELEASE_VERSION, 8);
		slim_strncpy(version_str+65, NETFRONT_EBL_RELEASE_DATE, 10);

#ifdef SLIM_CONFIG_DEBUG
		slim_strncpy(version_str+49, SLIM_T("DEBUG  "), 7);
#else /* release version */
		slim_strncpy(version_str+49, SLIM_T("RELEASE"), 7);
#endif
		initialized = slim_true;
	}

	return version_str;
}
#endif /* STB_PATCHES_113 */


#ifdef STB_PATCHES_127
void EBL_SetDrawFocusOutlineColor(hEBL self, TColor in_color)
{
	sEBL   *iself = slim_handle_lock(self);
	TWavePWSContext_SetDrawFocusOutlineColor(iself->fWavePWSContext, in_color);
	slim_handle_unlock(self);
}
#endif /* STB_PATCHES_127 */

#ifdef STB_PATCHES_152
slim_int EBL_registerPluginMIMEInfo(hEBL self, slim_char *in_mimetype, slim_char *in_suffixes,
				slim_int in_id)
{
	TBrowser* browser;
	slim_int ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	browser = iself->browserLib->fBrowser;

	ret = MIMEInfo_Register(&browser->fMIMEInfoClass, in_mimetype, in_suffixes, in_id);

	slim_handle_unlock(self);
	return ret;
}
#endif /*STB_PATCHES_152*/


#ifdef SLIM_CONFIG_USE_HBBTV
extern void HbbTV_ApplicationManager_OnLowMemoryCB(TBrowserPane* in_pane);
extern void HbbTV_ApplicationManager_OnApplicationLoadedCB(TBrowserPane* in_pane);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
extern void HbbTV_ApplicationManager_OnApplicationLoadErrorCB(TBrowserPane* in_pane);
extern void HbbTV_SearchManager_OnMetadataUpdateCB(TBrowserPane* in_pane);
extern void HbbTV_SearchManager_OnMetadataSearchCB(TBrowserPane* in_pane);
#endif
extern void HbbTV_ApplicationManager_OnApplicationUnloadedCB(TBrowserPane* in_pane);
void EBL_ApplicationManager_OnLowMemoryCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_ApplicationManager_OnLowMemoryCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_ApplicationManager_OnApplicationLoadedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_ApplicationManager_OnApplicationLoadedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void EBL_ApplicationManager_OnApplicationLoadErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_ApplicationManager_OnApplicationLoadErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_SearchManager_OnMetadataUpdateCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_SearchManager_OnMetadataUpdateCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_SearchManager_OnMetadataSearchCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_SearchManager_OnMetadataSearchCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
#endif
void EBL_ApplicationManager_OnApplicationUnloadedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_ApplicationManager_OnApplicationUnloadedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

extern void Hbbtv_onfocusCB(TBrowserPane* in_pane);
extern void Hbbtv_onblurCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnFullScreenChangeCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnChannelChangeErrorCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnChannelChangeSucceededCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnPlayStateChangeCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnPlayStateChangeErrorCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnPlaySpeedChangedCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnPlayPositionChangedCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnRecordingEventCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnStreamEventCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnProgrammesChangedCB(TBrowserPane* in_pane);
extern void Hbbtv_onDRMMessageResultCB(TBrowserPane* in_pane);
extern void Hbbtv_onDRMRightsErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onContentPurchaseCB(TBrowserPane* in_pane);
extern void Hbbtv_onContentPurchaseMessageReceivedCB(TBrowserPane* in_pane);

void EBL_OnDRMMessageResultCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onDRMMessageResultCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnDRMRightsErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onDRMRightsErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnContentPurchaseCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onContentPurchaseCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnContentPurchaseMessageReceivedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onContentPurchaseMessageReceivedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnFullScreenChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnFullScreenChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnChannelChangeErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnChannelChangeErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_VideoBroadcast_OnChannelChangeSucceededCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnChannelChangeSucceededCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_VideoBroadcast_OnPlayStateChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnPlayStateChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnPlayStateChangeErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnPlayStateChangeErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnPlaySpeedChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnPlaySpeedChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnPlayPositionChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnPlayPositionChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnRecordingEventCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnRecordingEventCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnStreamEventCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnStreamEventCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}


void EBL_VideoBroadcast_OnProgrammesChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnProgrammesChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
extern void HbbTV_DownloadManager_OnDownloadStateChangeCB(TBrowserPane* in_pane);

void EBL_DownloadManager_OnDownloadStateChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_DownloadManager_OnDownloadStateChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

extern void HbbTV_VideoBroadcast_OnParentalRatingChangeCB(TBrowserPane* in_pane);
extern void HbbTV_VideoBroadcast_OnParentalRatingErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onParentalRatingError2CB(TBrowserPane* in_pane);
extern void Hbbtv_onParentalRatingError3CB(TBrowserPane* in_pane);

void EBL_VideoBroadcast_OnParentalRatingChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_VideoBroadcast_OnParentalRatingChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_VideoBroadcast_OnParentalRatingErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	HbbTV_VideoBroadcast_OnParentalRatingErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

extern void HbbTV_AVControl_OnFullScreenChangeCB(TBrowserPane* in_pane);
extern void HbbTV_AVControl_OnPlayStateChangeCB(TBrowserPane* in_pane);
extern void HbbTV_AVControl_OnPlaySpeedChangedCB(TBrowserPane* in_pane);
extern void HbbTV_AVControl_OnPlayPositionChangedCB(TBrowserPane* in_pane);

void EBL_AVControl_OnFullScreenChangeAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_AVControl_OnFullScreenChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_AVControl_OnPlayStateChangeAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_AVControl_OnPlayStateChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_AVControl_OnPlaySpeedChangedAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_AVControl_OnPlaySpeedChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_AVControl_OnPlayPositionChangedAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	HbbTV_AVControl_OnPlayPositionChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

/*APP_EVENT_EXT_OPENURI */
void EBL_OnEvent_OpenURI(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;
#if 0
	if (app_browser == slim_nil) { /* If the browser is not available */
		/* start the browser (UserAgent is changed while starting) */
		StandardBrowser_CEAChangeURI(iself->browserLib,ipanel->bw); /* Change URI */
	}
	else
#endif
	{
		StandardBrowser_CEAHandleOpenURI(iself->browserLib,ipanel->bw); /* Change User-Agent and Open URI */
	}

exit_r:
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
	return;
}

void EBL_OnEvent_3PN_MultiCast(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;

	StandardBrowser_3PN_Multi_Process((slim_opaque)self);

exit_r:
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return;
}
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
/*APP_EVENT_EXT_TPM_TCPWRAPPER*/
void EBL_OnEvent_TPM_TcpWrapper(hEBL self, TEvent* e)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	/*TPluginManager *pluginmgr = slim_nil;*/
	if(!e)
		return;

	iself = slim_handle_lock(self);
	if (!iself->currentpanel)
	{
		slim_handle_unlock(self);

		return;
	}
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;

	if (iself->fTpluginMgr) {
		/*pluginmgr = slim_handle_lock(iself->fTpluginMgr);*/

		TPluginManager_HandleEvent((TPluginManager *)iself->fTpluginMgr, e);

		/*slim_handle_unlock(iself->fTpluginMgr);*/
	}

exit_r:
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return;
}

/*APP_EVENT_EXT_TPM_AVCONTROL*/
void EBL_OnEvent_TPM_AVControl(hEBL self,TEvent* e)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
/*	TPluginManager *pluginmgr = slim_nil;*/

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;

	if (iself->fTpluginMgr) {
		/*pluginmgr = slim_handle_lock(iself->fTpluginMgr);*/

		TPluginManager_HandleEvent((TPluginManager *)iself->fTpluginMgr, e);

		/*slim_handle_unlock(iself->fTpluginMgr);*/
	}

exit_r:
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return;
}

#endif /*SLIM_CONFIG_USE_TPLUGINMANAGER*/

#ifdef SLIM_CONFIG_USE_HBBTV

slim_handle EBL_getUserData(hEBL self)
{
	sEBL		*iself;
	slim_handle ret;

	iself = slim_handle_lock(self);
	ret = (slim_handle)iself->fUserData;
	slim_handle_unlock(self);

	return ret;
}

void EBL_setUserData(hEBL self, slim_handle in_userdata)
{
	sEBL		*iself;

	iself = slim_handle_lock(self);
	iself->fUserData = (slim_opaque)in_userdata;
	slim_handle_unlock(self);
#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
	EBL_setAppMgr(self, in_userdata);
#endif
}

slim_handle EBL_getAppMgr(hEBL self)
{
	sEBL		*iself;
	slim_handle ret;

	iself = slim_handle_lock(self);
	ret = iself->fAppMgr;
	slim_handle_unlock(self);

	return ret;
}

void EBL_setAppMgr(hEBL self, slim_handle in_appmgr)
{
	sEBL		*iself;

	iself = slim_handle_lock(self);
	iself->fAppMgr = in_appmgr;
	slim_handle_unlock(self);
}
#endif

slim_handle TDOMObj_getApplicationManagerAndBrowserPane(TDOMObj in_obj, TScriptEngine in_engine,
														TScriptEngineClass *in_engine_class,
														  TBrowserPane** out_bp)
{
	sEBL		*iself;
#ifndef STB_PATCHES_ST20
	slim_opaque ret;
#else
	slim_handle ret;
#endif
	TBrowserPane *doc_pane;
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBind* bind;

	ret = slim_nil;
	iobj = TDOMObj_Locate(in_engine_class, in_obj);
	window_pix = iobj->hbbtvwindowpix;
	TDOMObj_Unlocate(in_engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
	bind = TScriptEngine_GetBind(in_engine);
	doc_pane = bind->fSelfPane;

	iself = slim_handle_lock(doc_pane->fBrowserWindow->fUserData);
#ifdef SLIM_CONFIG_USE_HBBTV
	ret = iself->fAppMgr;
#endif
	slim_handle_unlock(doc_pane->fBrowserWindow->fUserData);
/*	SLIM_DP(("TDOMObj_getApplicationManagerAndBrowserPane: %x, BP: %x, BW: %x\n", ret, doc_pane, doc_pane->fBrowserWindow));*/

	if (out_bp)
		*out_bp = doc_pane;
		
	return ret;
}

void EBL_CallAppHandlers(slim_opaque hEBL, slim_pix in_apppix, slim_char* in_handlerName)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	sEBL		*iself;
	hEBLPanel			*panel = 0;
	TListVisit visit;
	TSpecList *panels;

	iself = slim_handle_lock(hEBL);
	panels = &iself->fEBLPanelList;
	if (!TSpecList_BeginVisit(panels, slim_pix_nil, &visit))
		goto failure;

	panel = TSpecList_VisitFirst(panels, &visit);
	while (panel != slim_nil) {
		TBrowserWindow_CallAppHandlers(EBLPanel_getBrowserWindow(*panel),in_apppix, in_handlerName);
		panel = TSpecList_VisitNext(panels, &visit);
	}

	TSpecList_EndVisit(panels, &visit);
failure:
	slim_handle_unlock(hEBL);
#endif
}

#ifdef EBL_USE_GEOLOCATION_MANAGER

void EBL_setGeolocationManagerCB(hEBL self, void* in_arg,
								 EBL_onGeolocationCreatePrompt in_createprompt)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	sEBLGeolocationManager* imanager = (sEBLGeolocationManager *)slim_handle_lock(iself->fGeolocationManager);
	
	imanager->securitycallback = in_createprompt;
	imanager->securitycallback_arg = in_arg;
	
	slim_handle_unlock(iself->fGeolocationManager);
	slim_handle_unlock(self);
}

void EBL_GeolocationManagePendingTask(hEBL self, int in_allow)
{
	slim_int current_tick;
	hEBLGeolocationTaskInfo		hTask;
	sEBLGeolocationTaskInfo*	itask;
	
	sEBLGeolocationManager* iself;
	slim_pix pix;
	slim_pix next_pix;
	sEBL* iebl;
	
	current_tick = slimGetTickCountPeer();
	iebl = (sEBL*)slim_handle_lock(self);
	iself = (sEBLGeolocationManager*)slim_handle_lock(iebl->fGeolocationManager);
	
	pix = EBLList_first(&iself->fGetPositionPendingList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionPendingList, pix, &hTask);		

		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		if(TBrowserPane_BrowserWindow(itask->fPane) == EBLPanel_getBrowserWindow(iebl->currentpanel))
		{
			if(in_allow)
			{
				EBLList_append(&iself->fGetPositionTaskList, &hTask);
				slim_handle_unlock(hTask);
			}
			else
			{
				TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
					itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_PERMISSION_DENIED);
				slim_handle_unlock(hTask);
				slim_handle_free(hTask);
			}
			next_pix = EBLList_next(&iself->fGetPositionPendingList,pix);
			EBLList_remove(&iself->fGetPositionPendingList, pix);
			pix = next_pix;
		}
		else {			
			pix = EBLList_next(&iself->fGetPositionPendingList, pix);
		}
	}

	pix = EBLList_first(&iself->fWatchPositionPendingList);
	while (pix)
	{
		EBLList_getItem(&iself->fWatchPositionPendingList, pix, &hTask);	

		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		if(TBrowserPane_BrowserWindow(itask->fPane) == EBLPanel_getBrowserWindow(iebl->currentpanel))
		{
			if(in_allow)
			{
				slim_handle_unlock(hTask);
				EBLList_append(&iself->fWatchPositionTaskList, &hTask);
			}
			else
			{
				TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
					itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_PERMISSION_DENIED);
				slim_handle_unlock(hTask);
				slim_handle_free(hTask);
			}
			next_pix = EBLList_next(&iself->fWatchPositionPendingList,pix);
			EBLList_remove(&iself->fWatchPositionPendingList, pix);
			pix = next_pix;
		}	
		else {			
			pix = EBLList_next(&iself->fWatchPositionPendingList, pix);
		}
	}
}

#endif /* EBL_USE_GEOLOCATION_MANAGER */

#ifdef EBL_USE_JS_DEBUGGER

void EBL_setJSDebuggerCB(hEBL self,void* in_arg, 
					  EBL_onJSSourceFileAddType in_addfileproc,
					  EBL_onJSSourceFileAppendType in_appendsourceproc,
					  EBL_onJSSourceCreateTabType  in_createtabproc,
					  EBL_onJSSourceRemoveTabType in_removefileproc,
					  EBL_onJSDebuggerErrorType    in_errorproc
					  )

{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	sEBLJSDebugger* idebugger = (sEBLJSDebugger *)slim_handle_lock(iself->fJSDebugger);
	
	idebugger->jsdebuggeraddfileproc = in_addfileproc;
	idebugger->jsdebuggeraddfileproc_arg = in_arg;

	idebugger->jsdebuggerappendsourceproc = in_appendsourceproc;
	idebugger->jsdebuggerappendsourceproc_arg = in_arg;

	idebugger->jsdebuggerremovetabproc = in_removefileproc;
	idebugger->jsdebuggerremovetabproc_arg = in_arg;
	
	idebugger->jsdebuggererrorproc = in_errorproc;
	idebugger->jsdebuggererrorproc_arg = in_arg;

	idebugger->jsdebuggercreatetabproc = in_createtabproc;
	idebugger->jsdebuggercreatetabproc_arg = in_arg;

	slim_handle_unlock(iself->fJSDebugger);
	slim_handle_unlock(self);
}

hEBLJSDebugger EBL_getJSDebugger(hEBL self)
{
	sEBL* iself;
	hEBLJSDebugger ret;
	
	iself = slim_handle_lock(self);
	ret = iself->fJSDebugger;
	
	slim_handle_unlock(self);
	
	return ret;
	
}

TURLString EBLJSDebugger_FileEntry_getFileURL(hEBLJSDebuggerFileEntry in_fileentry)
{
	sEBLJSDebuggerFileEntry* ifileentry;
	TURLString ret;
	
	ifileentry = (sEBLJSDebuggerFileEntry*)slim_handle_lock(in_fileentry);
	ret = ifileentry->fSourceURL;
	slim_handle_unlock(in_fileentry);

	return ret;
}

TString EBLJSDebugger_FileEntry_getFileSource(hEBLJSDebuggerFileEntry in_fileentry)
{
	sEBLJSDebuggerFileEntry* ifileentry;
	TString ret;

	ifileentry = (sEBLJSDebuggerFileEntry*)slim_handle_lock(in_fileentry);
	if(ifileentry->fScriptType==SLIM_PAGESCRIPT_FLAG_EMBEDDED)
	{
		if(ifileentry->fSource==slim_nil)
		{
			TString str;
			slim_int len;

			len = TBrowser_WindowGetPaneSource(ifileentry->fPageDepot->fPane->fBrowserWindow->fApp,
				ifileentry->fPageDepot->fPane->fBrowserWindow,
				ifileentry->fPageDepot->fPane,slim_nil);

			if(len>0)
			{
				slim_char* s;
				str = String_NewSS(SLIM_T(""),len);
				s = TString_Lock(str);
				len = TBrowser_WindowGetPaneSource(ifileentry->fPageDepot->fPane->fBrowserWindow->fApp,
					ifileentry->fPageDepot->fPane->fBrowserWindow,
					ifileentry->fPageDepot->fPane,s);

				ifileentry->fSource = str;

				TString_Unlock(str);
			}

			
		}

	}
	ret = ifileentry->fSource;
	slim_handle_unlock(in_fileentry);

	return ret;
}

slim_int EBLJSDebugger_PanelEntry_getEntriesCount(hEBLJSDebuggerPanelEntry in_panelentry)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	slim_int ret;
	
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);
	
	ret = EBLList_length(&ipanelentry->fScriptList);

	slim_handle_unlock(in_panelentry);
	
	return ret;
}

slim_int EBLJSDebugger_PanelEntry_getErrorCount(hEBLJSDebuggerPanelEntry in_panelentry)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	slim_int ret;
	
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);
	
	ret = EBLList_length(&ipanelentry->fErrorList);
	
	slim_handle_unlock(in_panelentry);
	
	return ret;
}

hEBLJSDebuggerErrorEntry EBLJSDebugger_PanelEntry_getErrorEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_int in_entryIdx)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	hEBLJSDebuggerErrorEntry ret;
	slim_int count;
	slim_int i=0;
	slim_pix pix = 0;
	
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);
	
	count = EBLList_length(&ipanelentry->fErrorList);
	pix = EBLList_first(&ipanelentry->fErrorList);
	
	for(i;i<count;i++)
	{
		EBLList_getItem(&ipanelentry->fErrorList,pix,&ret);
		
		if(i==in_entryIdx)
			break;
		pix = EBLList_next(&ipanelentry->fErrorList,pix);
	}
	
	slim_handle_unlock(in_panelentry);
	
	return ret;
}

hEBLJSDebuggerFileEntry EBLJSDebugger_PanelEntry_getFileEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_int in_entryIdx)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	hEBLJSDebuggerFileEntry ret;
	slim_int count;
	slim_int i=0;
	slim_pix pix = 0;

	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);

	count = EBLList_length(&ipanelentry->fScriptList);
	pix = EBLList_first(&ipanelentry->fScriptList);

	for(i;i<count;i++)
	{
		EBLList_getItem(&ipanelentry->fScriptList,pix,&ret);

		if(i==in_entryIdx)
			break;
		pix = EBLList_next(&ipanelentry->fScriptList,pix);
	}
	
	slim_handle_unlock(in_panelentry);
	
	return ret;	
}

TBrowserWindow* EBLJSDebugger_PanelEntry_GetBrowserWindow(hEBLJSDebuggerPanelEntry in_panelentry)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	TBrowserWindow* ret;

	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);

	ret = ipanelentry->fWindow;

	slim_handle_unlock(in_panelentry);

	return ret;
}


TURLString EBLJSDebugger_PanelEntry_GetURL( hEBLJSDebuggerPanelEntry in_panelentry )
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	TURLString ret;
	
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);
	
	ret = ipanelentry->fURL;
	
	slim_handle_unlock(in_panelentry);
	
	return ret;
}


TJSDebugInfo* EBLJSDebugger_ErrorEntry_GetDebugInfo( hEBLJSDebuggerErrorEntry in_errorEntry )
{
	sEBLJSDebuggerErrorEntry* ierrorentry;
	TJSDebugInfo* ret;
	
	ierrorentry = (sEBLJSDebuggerErrorEntry*)slim_handle_lock(in_errorEntry);
	
	ret = &ierrorentry->fDebugInfo;
	
	slim_handle_unlock(in_errorEntry);
	
	return ret;
}

slim_wchar* EBLJSDebugger_ErrorEntry_GeErrorMessege( hEBLJSDebuggerErrorEntry in_errorEntry,slim_int* out_messagelength )
{
	sEBLJSDebuggerErrorEntry* ierrorentry;
	slim_wchar* ret;
	
	ierrorentry = (sEBLJSDebuggerErrorEntry*)slim_handle_lock(in_errorEntry);

	if(out_messagelength)
		*out_messagelength = ierrorentry->fMessageLen;
	
	ret = (slim_wchar*)ierrorentry->fMessageString;
	
	slim_handle_unlock(in_errorEntry);
	
	return ret;
}

slim_bool EBLJSDebugger_PanelEntry_isScriptEmbedded(hEBLJSDebuggerPanelEntry in_panelentry,slim_pix in_scriptpix)
{
	sEBLJSDebuggerPanelEntry* ipanelentry;
	slim_bool ret;
	slim_int count;
	slim_int i=0;
	slim_pix pix = 0;
	slim_pix scriptPix;
	
	ipanelentry = (sEBLJSDebuggerPanelEntry*)slim_handle_lock(in_panelentry);
	
	ret = slim_false;
	
	count = EBLList_length(&ipanelentry->fEmbeddedList);
	pix = EBLList_first(&ipanelentry->fEmbeddedList);
	
	for(i;i<count;i++)
	{
		EBLList_getItem(&ipanelentry->fEmbeddedList,pix,&scriptPix);
		
		if(scriptPix==in_scriptpix){
			ret = slim_true;
			break;
		}
		
		pix = EBLList_next(&ipanelentry->fEmbeddedList,pix);
	}
	
	slim_handle_unlock(in_panelentry);
	
	return ret;
}
#endif /* EBL_USE_JS_DEBUGGER */

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
/*
void EBLConsumptionMemory_getAllocatedMemory(slim_int *out_allocatedMemory)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_allocatedMemory = consumptionMemory.allocatedMemory;
}

void EBLConsumptionMemory_getAllocatedCounter(slim_int *out_allocatedCounter)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_allocatedCounter = consumptionMemory.allocatedCounter;
}

void EBLConsumptionMemory_getAllAllocCounter(slim_int *out_allAllocCounter)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_allAllocCounter = consumptionMemory.allAllocCounter;
}

void EBLConsumptionMemory_getAllFreeCounter(slim_int *out_allFreeCounter)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_allFreeCounter = consumptionMemory.allFreeCounter;
}

void EBLConsumptionMemory_getAllReallocCounter(slim_int *out_allReallocCounter)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_allReallocCounter = consumptionMemory.allReallocCounter;
}

void EBLConsumptionMemory_getErrorCounter(slim_int *out_errorCounter)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_errorCounter = consumptionMemory.errorCounter;
}
*/

void EBLConsumptionMemory_getConsumptionMemory(slim_int *out_declaredMemory, slim_int *out_allocatedMemory, slim_int *out_allocatedCounter,
											   slim_int *out_allAllocCounter, slim_int *out_allFreeCounter, slim_int *out_allReallocCounter,
											   slim_int *out_errorCounter, slim_int *out_totalFree,
											   slim_int *out_tankTotalFreeWithoutHeaders, slim_int *out_tankLongestBlocks)
{
	TConsumptionMemory consumptionMemory;
	slim_get_consumption_memory(&consumptionMemory);
	*out_declaredMemory = consumptionMemory.declaredMemory;
	*out_allocatedMemory = consumptionMemory.allocatedMemory;
	*out_allocatedCounter = consumptionMemory.allocatedCounter;
	*out_allAllocCounter = consumptionMemory.allAllocCounter;
	*out_allFreeCounter = consumptionMemory.allFreeCounter;
	*out_allReallocCounter = consumptionMemory.allReallocCounter;
	*out_errorCounter = consumptionMemory.errorCounter;
	*out_totalFree = consumptionMemory.totalFree;
	*out_tankTotalFreeWithoutHeaders = consumptionMemory.tankTotalFreeWithoutHeaders;
	*out_tankLongestBlocks = consumptionMemory.tankLongestBlocks;
}

void EBLConsumptionMemory_getConsumptionMemoryTypes(hEBL self, slim_int *out_pixmaps_no, slim_int *out_pixmap, slim_int *out_content, slim_int *out_jsEngine, slim_int *out_layoutEngine, slim_int *out_defined)
{
	TConsumptionMemoryTypes consumptionMemoryTypes;
	TBrowser *browser = slim_nil;
	TPageDepotClass *depot_class = slim_nil;
	/* PIXMAP + CONTENT */
	TPageDepot *depot = slim_nil;
	TBrowserWindow *window = slim_nil;
	TBrowserPane *pane = slim_nil;
	TPageInclusion_Image *image_incl;
	slim_pix image_incl_pix;
	slim_pix next_image_incl_pix;
	/*
	slim_int mem_total = 0;
	slim_int content_total = 0;
	slim_int pixmaps_no = 0;
	*/
	/* JS ENGINE */
	TPageDepotScriptEngineClass *depot_se_class = slim_nil;
	TJSClass *core_class = slim_nil;
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
    jsFGlobalState *gs;
	/* LAYOUT ENGINE */
	TConsumptionMemoryTypes forLayoutEngine;
	/* ~!~ */
	

	/* PIXMAP + CONTENT */
	*out_pixmaps_no = -1;
	consumptionMemoryTypes.pixmap = -1;
	consumptionMemoryTypes.content = -1;
	/* JS ENGINE */
	consumptionMemoryTypes.jsEngine = -1;
	/* LAYOUT ENGINE */
	consumptionMemoryTypes.layoutEngine = -1;
	/* ~!~ */
	*out_defined = -1;

	if (self == slim_nil) {
		return;
	}

	browser = EBL_getBrowser(self);
	depot_class = &browser->fPageDepotClass;
	/* PIXMAP + CONTENT */
	window = browser->fBrowserWindowClass.fBrowserWindow;
	if (window != slim_nil) {
		pane = TBrowserWindow_RootPane(window);
		depot = &(pane->fPageDepot);
		if (depot->fPageInclusionList != slim_pix_nil) {
			image_incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
			while (image_incl_pix) {
				next_image_incl_pix = TPageDepot_NextItem(depot, image_incl_pix);
				image_incl = TPageDepot_LockItem(depot, image_incl_pix);
				
				
				if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) 
				{
					if (image_incl->fImage) 
					{
						iTWWWImage *wimage = TWWWImage_Lock(image_incl->fImage);
						consumptionMemoryTypes.pixmap += wimage->fWidth * wimage->fHeight * wimage->fFrames * 4;
						TWWWImage_Unlock(image_incl->fImage);
						(*out_pixmaps_no)++;
					} 
					
					if (image_incl->fBase.fContent)
					{
						iTContent *iself;
						TContentSpec spec;
						iTContentSpec *ispec;
						iTContentCoreSpec *core_spec;
						
						iself = TContent_Lock(image_incl->fBase.fContent);
						spec = iself->fContentSpec;
						if (!spec) goto err_no_content;
						ispec = TContentSpec_Lock(spec);
						if (!ispec) goto err_no_spec;
						
						core_spec = TContentCoreSpec_Lock(ispec->fCoreSpec);
						if (!core_spec) goto err_no_core_spec;
						
						consumptionMemoryTypes.content += core_spec->fCurrentLength; 
						
err_no_core_spec:
						TContentCoreSpec_Unlock(ispec->fCoreSpec);
err_no_spec:
						TContentSpec_Unlock(spec);
err_no_content:
						TContent_Unlock(image_incl->fBase.fContent);				
					}
				}
				TPageDepot_UnlockItem(depot, image_incl_pix);
				image_incl_pix = next_image_incl_pix;
			}
			/*
			consumptionMemoryTypes.pixmap = mem_total;
			consumptionMemoryTypes.content = content_total;	
			pixmaps_no = pixmaps_no;
			*/
		}
	}
	/* JS ENGINE */
	depot_se_class = depot_class->fScriptEngineTable[0];
	core_class = (&(depot_se_class)->fBrowser->fJavaScriptCoreClass);
	
	bind_context = sii_reint_cast(jsbFBindContext *, core_class->fBindContext);
	if (bind_context != sii_nil) {
		bind_state = bind_context->fDefaultState;
		gs = jsFState_GlobalState(bind_state);
		consumptionMemoryTypes.jsEngine = gs->fNAllocatedBytes;
	}
	/* LAYOUT ENGINE */
	slim_memset(&forLayoutEngine, 0, sizeof(TConsumptionMemoryTypes));
	slim_get_consumption_memory_types(&forLayoutEngine);
	consumptionMemoryTypes.layoutEngine = forLayoutEngine.layoutEngine;
	/* ~!~ */
	

	/* RETURN */
	*out_pixmap = consumptionMemoryTypes.pixmap;
	*out_content = consumptionMemoryTypes.content;
	*out_jsEngine = consumptionMemoryTypes.jsEngine;
	*out_layoutEngine = consumptionMemoryTypes.layoutEngine;
	*out_defined = 0;

	if (*out_pixmap > 0) {
		*out_defined += *out_pixmap;
	}
	if (*out_content > 0) {
		*out_defined += *out_content;
	}
	if (*out_jsEngine > 0) {
		*out_defined += *out_jsEngine;
	}
	if (*out_layoutEngine > 0) {
		*out_defined += *out_layoutEngine;
	}

}

void EBLConsumptionMemory_debugDisplay(hEBL in_self)
{
	/* types */
	slim_int pixmaps_no;
	slim_int pixmap_mem;
	slim_int content_mem;
	slim_int jsEngine_mem;
	slim_int layoutEngine_mem;
	slim_int defined_mem;

	EBLConsumptionMemory_getConsumptionMemoryTypes(in_self, &pixmaps_no, &pixmap_mem, &content_mem, &jsEngine_mem, &layoutEngine_mem, &defined_mem);

	slim_display_consumption_memory();
	SLIM_MEM_DP(("   --- === #### DISPLAY MEMORY CONSUMPTION TYPES ### === ---"));
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= ========="));
	SLIM_MEM_DP(("pixmaps_no = %d", pixmaps_no));
	SLIM_MEM_DP(("pixmap_mem = %d", pixmap_mem));
	SLIM_MEM_DP(("content_mem = %d", content_mem));
	SLIM_MEM_DP(("jsEngine_mem = %d", jsEngine_mem));
	SLIM_MEM_DP(("jsEngine_mem = %d", jsEngine_mem));
	SLIM_MEM_DP(("layoutEngine_mem = %d", layoutEngine_mem));
	SLIM_MEM_DP(("defined_mem = %d",  defined_mem));
	SLIM_MEM_DP(("========= ========= ========= ========= ========= ========= ========= =========\n"));
}

void EBLConsumptionMemory_exampleOfUse(hEBL in_self)
{
	/* mem */
	slim_int declaredMemory;
	slim_int allocatedMemory;
	slim_int allocatedCounter;
	slim_int allAllocCounter;
	slim_int allFreeCounter;
	slim_int allReallocCounter;
	slim_int errorCounter;
	slim_int totalFree;
	slim_int tankTotalFreeWithoutHeaders;
	slim_int tankLongestBlocks;
	/* types */
	slim_int pixmaps_no;
	slim_int pixmap_mem;
	slim_int content_mem;
	slim_int jsEngine_mem;
	slim_int layoutEngine_mem;
	slim_int defined_mem;
	/* ~!~ */
	slim_int headersSize;
	slim_int undefined_mem;
	
	EBLConsumptionMemory_debugDisplay(in_self);
	EBLConsumptionMemory_getConsumptionMemory(&declaredMemory, &allocatedMemory, &allocatedCounter,
		&allAllocCounter, &allFreeCounter, &allReallocCounter,
		&errorCounter, &totalFree,
		&tankTotalFreeWithoutHeaders, &tankLongestBlocks);
	headersSize = totalFree - tankTotalFreeWithoutHeaders;
	EBLConsumptionMemory_getConsumptionMemoryTypes(in_self, &pixmaps_no, &pixmap_mem, &content_mem, &jsEngine_mem, &layoutEngine_mem, &defined_mem);
	undefined_mem = allocatedMemory - defined_mem;
}

#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */


