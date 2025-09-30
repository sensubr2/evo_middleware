/*
	eblpanel.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <ebl/config/eblconfig.h>


#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"
#include "eblsettingsmanager.h"
#include <slim/config/config.h>

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
#include "eblmediaplayermanager.h"
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
#include "eblwebglmanager.h"
#endif

#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
#include <slim/nf/browser/brwptr.h>
#include <slim/nf/browser/brwplvp.h>
#endif

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
#include <slim/package/wave/wavepws.h>
#include <slim/nf/browser/brwfocus.h>
#include <slim/package/wave/wave_compo_window.h>
#include "eblfocushandler.h"
#endif

slim_int TBrowserLib_RemoveBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw);
slim_int TBrowserLib_SetBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw);
TWindowCompo TBrowserLib_NewWindowCompo(TBrowserLib *self, TBrowserCompo in_frame, slim_int *out_pos);
slim_int TBrowserLib_DeleteWindowCompo(TBrowserLib *self, TBrowserCompo in_frame, TWindowCompo in_window);

static void EBLPanel_sendURLTitleUpdate(hEBLPanel self)
{
	TString				urlstring = 0;
	TURLString				blankurlstring = 0;
	TString					titlestring = 0;
	TString					blanktitlestring = 0;
	sEBLUIEvent				uievent;
	EBL_onUIUpdateType		uiproc = slim_nil;
	hEBL					ebl = 0;
	sEBL					*iebl = slim_nil;
	sEBLPanel				*iself;
	TBrowser* 				iBrowser;
	slim_int 				err, mode;

	iself = slim_handle_lock(self);
	ebl = iself->ebl;
	iebl = slim_handle_lock(ebl);

	uiproc = EBL_getUIControlProc(ebl);
	if (uiproc)
	{
		/* update title and URL */
		iBrowser = EBL_getBrowser(ebl);
		mode = iBrowser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
		err = TBrowser_PaneMakeURLReadableString(iBrowser, TBrowserWindow_RootPane(iself->bw),
				LangSetInfo_GetArchCharSet(iBrowser->fPref.fI18NArchLangSet), mode, &urlstring);

		/*urlstring = TBrowser_WindowMakeRootPaneURL(iebl->browserLib->fBrowser,
												   iself->bw);*/

		titlestring = TBrowser_WindowMakeRootPaneTitle(iebl->browserLib->fBrowser,
													   iself->bw);

		slim_memset(&uievent, 0, sizeof(sEBLUIEvent));

		uievent.fID = EBL_E_UI_PANEL_TITLE_URL;
		uievent.fPanelIndex = EBLPanel_getPanelIndex(self);
		uievent.fPanel = self;

		if (urlstring)
		{
			uievent.u.fURLTitle.url = TString_Lock(urlstring);
		}
		else
		{
			blankurlstring = URLString_NewSS((slim_char *)"about:blank", 11);
			uievent.u.fURLTitle.url = TURLString_Lock(blankurlstring);
		}

		if (titlestring)
		{
			uievent.u.fURLTitle.title = TString_Lock(titlestring);
		}
		else
		{
			blanktitlestring = String_NewSS((slim_char *)"No Title", 11);
			uievent.u.fURLTitle.title = TString_Lock(blanktitlestring);
		}

		(*uiproc)(ebl, EBL_getUIControlProcArg(ebl), &uievent);

		if (blankurlstring)
		{
			TURLString_Unlock(blankurlstring);
			TURLString_Delete(blankurlstring);
		}
		else
		{
			TString_Unlock(urlstring);
		}
		if (blanktitlestring)
		{
			TString_Unlock(blanktitlestring);
			TString_Delete(blanktitlestring);
		}
		else
		{
			TString_Unlock(titlestring);
		}
		if (urlstring)
		{
			TString_Unlock(urlstring);
			TString_Delete(urlstring);
		}
		if (titlestring)
		{
			TString_Unlock(titlestring);
			TString_Delete(titlestring);
		}
	}

	slim_handle_unlock(ebl);
	slim_handle_unlock(self);
}

static void EBLPanel_setBrowserWindowWrapMode(hEBLPanel self, slim_int in_wrap)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	TBrowserWindow *window;

	iself = (sEBLPanel*)slim_handle_lock((slim_handle)self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	window = iself->bw;

	switch (in_wrap)
	{
	case EBL_E_WRAP_AS_IS:
		{
			TBrowserWindow_SetFitIntoPane(window, slim_false);
			TBrowserWindow_SetTableLayout(window, SLIM_PREF_TABLELAYOUT_ORDINARY);
			TBrowserWindow_SetRevisePosition(window, slim_false);
			TBrowserWindow_SetReviseVisibility(window, slim_false);

			TBrowserWindow_SetClipCanvasWidth(window, slim_false);
			TBrowserWindow_SetLineHeightPolicy(window, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetBlockWidthPolicy(window, SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetRestrictHSpace(window, slim_false);
			TBrowserWindow_SetRestrictVSpace(window, slim_false);

			TBrowserWindow_SetEnablePseudoFrame(window, slim_false);
			TBrowserWindow_SetFrameWidthPolicy(window, SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetFrameHeightPolicy(window, SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetIFrameWidthPolicy(window, SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetIFrameHeightPolicy(window, SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetCollapseZeroSizeIFrame(window, slim_false);

			TBrowserWindow_SetRestrictTextIndent(window, slim_false);
			TBrowserWindow_SetIgnoreDisplayNone(window, slim_false);
			TBrowserWindow_SetBlockHeightPolicy(window, SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL);
		}
		break;
	case EBL_E_WRAP_JUSTFIT:
		{
			TBrowserWindow_SetFitIntoPane(window, slim_true);
			TBrowserWindow_SetTableLayout(window, SLIM_PREF_TABLELAYOUT_ORDINARY);
			TBrowserWindow_SetRevisePosition(window, slim_false);
			TBrowserWindow_SetReviseVisibility(window, slim_false);

			TBrowserWindow_SetClipCanvasWidth(window, slim_true);
			TBrowserWindow_SetLineHeightPolicy(window, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetBlockWidthPolicy(window, SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetRestrictHSpace(window, slim_false);
			TBrowserWindow_SetRestrictVSpace(window, slim_false);

			TBrowserWindow_SetEnablePseudoFrame(window, slim_false);
			TBrowserWindow_SetFrameWidthPolicy(window, SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetFrameHeightPolicy(window, SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetIFrameWidthPolicy(window, SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetIFrameHeightPolicy(window, SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetCollapseZeroSizeIFrame(window, slim_false);

			TBrowserWindow_SetRestrictTextIndent(window, slim_true);
			TBrowserWindow_SetIgnoreDisplayNone(window, slim_false);
			TBrowserWindow_SetBlockHeightPolicy(window, SLIM_PREF_BLOCKHEIGHTPOLICY_STRETCH);
		}
		break;
	case EBL_E_WRAP_SMARTFIT:
		{
			TBrowserWindow_SetFitIntoPane(window, slim_true);
			TBrowserWindow_SetTableLayout(window, SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
			TBrowserWindow_SetRevisePosition(window, slim_true);
			TBrowserWindow_SetReviseVisibility(window, slim_true);

			TBrowserWindow_SetClipCanvasWidth(window, slim_true);
			TBrowserWindow_SetLineHeightPolicy(window, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
			TBrowserWindow_SetBlockWidthPolicy(window, SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL);
			TBrowserWindow_SetRestrictHSpace(window, slim_true);
			TBrowserWindow_SetRestrictVSpace(window, slim_true);

			TBrowserWindow_SetEnablePseudoFrame(window, slim_true);
			TBrowserWindow_SetFrameWidthPolicy(window, SLIM_PREF_FRAMEWIDTHPOLICY_FILL);
			TBrowserWindow_SetFrameHeightPolicy(window, SLIM_PREF_FRAMEHEIGHTPOLICY_FIT);
			TBrowserWindow_SetIFrameWidthPolicy(window, SLIM_PREF_IFRAMEWIDTHPOLICY_FILL);
			TBrowserWindow_SetIFrameHeightPolicy(window, SLIM_PREF_IFRAMEHEIGHTPOLICY_FIT);
			TBrowserWindow_SetCollapseZeroSizeIFrame(window, slim_true);

			TBrowserWindow_SetRestrictTextIndent(window, slim_true);
			TBrowserWindow_SetIgnoreDisplayNone(window, slim_false);
			TBrowserWindow_SetBlockHeightPolicy(window, SLIM_PREF_BLOCKHEIGHTPOLICY_HYBRID);
		}
		break;
	default:
		break;
	}

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock((slim_handle)self);
}

static slim_bool EBLPanel_IsOrdinaryURL(slim_char *in_url)
{
	slim_int i;
	slim_char c;
	slim_bool ret = slim_true;
	slim_char *tmp = in_url;
	slim_char keyUrlChar[] = {
		'#','.','/','?'
	};
	if(in_url)
	{
		if(slim_strncmp((slim_char *)"javascript:", in_url, 11) == 0 ||
			slim_strncmp((slim_char *)"about:", in_url, 6) == 0 ||
			slim_strncmp((slim_char *)"data:", in_url, 5) == 0)
		{
			ret = slim_false;
		}
		else
		{
			while(*tmp)
			{
				c = *tmp++;
				for(i = 0; i < 4; ++i)
				{
					if(c == keyUrlChar[i])
					{
						return slim_true;
					}
					if(c == ':')
					{
						return slim_false;
					}

				}
			}
		}
	}
	else
	{
		ret = slim_false;
	}
	return ret;
}

slim_bool dumpit(slim_int in_context, slim_opaque in_self, slim_opaque in_parent, slim_int in_size, slim_byte *in_data)
{
	iTWnd* iwnd = (iTWnd*)in_data;
	if (in_data)
	{
		SLIM_DP(("self: %08X parent: %08X %d,%d,%d,%d", in_self, in_parent, iwnd->fContentRect.fX, iwnd->fContentRect.fY, iwnd->fContentRect.fWidth, iwnd->fContentRect.fHeight));

	}
	return slim_true;
}

void EBLPanel_Move(hEBLPanel self, slim_int in_x, slim_int in_y)
{
	sEBLPanel* ipanel = (sEBLPanel *)slim_handle_lock(self);
	TRect r;

	if (ipanel->fIsFullscreen)
	{
		slim_handle_unlock(self);
		return;
	}
	EBLPanel_getPanelRect(self, &r);
	r.fX = in_x;
	r.fY = in_y;
	/* We apply the resizing on the browser compo of the panel and not on the window compo */
	TBrowserCompo_Reshape(ipanel->browserPanel, &r);
}

void EBLPanel_Reshape(hEBLPanel self, slim_int in_x, slim_int in_y,
						slim_int in_width, slim_int in_height)
{
	sEBLPanel* ipanel = (sEBLPanel *)slim_handle_lock(self);
#ifdef STB_PATCHES_WIDGET
	hEBL ebl = ipanel->ebl;
#endif /* STB_PATCHES_WIDGET */
	TRect r;
	TRect_SetXYWH(&r, in_x, in_y,in_width, in_height);
	/* We apply the resizing on the browser compo of the panel and not on the window compo */
	TBrowserCompo_Reshape(ipanel->browserPanel, &r);
#ifdef STB_PATCHES_WIDGET
	/* When a panel (widget or browser) is resized, a paint has to be sent in order to redraw the other panels also */
	EBL_sendPaintEvent(ebl);
#endif /* STB_PATCHES_WIDGET */
}

/*
  This function will put a border arround the panel moved
  if inside == slim_true --> the panel will be reduce  from BORDER_WIDTH in width and height
  else			 --> the panel stays in place.
*/
#ifdef STB_PATCHES_WIDGET
void EBLPanel_Move_with_border_inoutside(hEBLPanel self, slim_int in_x, slim_int in_y,
						slim_int in_width, slim_int in_height, slim_bool inside)
{
	sEBLPanel* ipanel = (sEBLPanel *)slim_handle_lock(self);
	hEBL ebl = ipanel->ebl;
	TRect r;

	if(inside){
	/* We set a border arround the panel to draw an outline to know wich panel is focused */
		TRect_SetXYWH(&r, in_x, in_y,in_width, in_height);
		TRect_Inset(&r, BORDER_WIDTH, BORDER_WIDTH);
	}
	else
	/* The panel keeps its place */
		TRect_SetXYWH(&r, in_x, in_y,in_width, in_height);

	/* We apply the resizing on the browser compo of the panel and not on the window compo */
	TBrowserCompo_Reshape(ipanel->browserPanel, &r);
	EBL_sendPaintEvent(ebl);
}
#endif /* STB_PATCHES_WIDGET */

hEBL EBLPanel_getEBLInstance(hEBLPanel self)
{
	hEBL	ebl;
	sEBLPanel	*iself;

	iself = slim_handle_lock(self);
	ebl = iself->ebl;
	slim_handle_unlock(self);

	return ebl;
}

slim_int EBLPanel_setLocation(hEBLPanel self, slim_char* in_url)
{
	sEBLPanel	*iself;
	sEBL	*iBrowser;
	slim_int	ret;
	slim_char	*url = slim_nil;
	slim_bool	urlAlloc = slim_false;

	SLIM_RP(("EBLPanel_setLocation url: %s",in_url));

	if (in_url == NULL)
		return SLIM_E_INVAL;
	iself = (sEBLPanel *)slim_handle_lock(self);
	iBrowser = (sEBL *)slim_handle_lock((slim_handle)iself->ebl);

	if (slim_strncmp(in_url, (slim_char *)"about:blank", 11) == 0)
	{
		ret = TBrowserLib_WindowSetLocation(iBrowser->browserLib, in_url,
											iself->bw, SLIM_CONTENT_METHOD_GET,
											SLIM_CONTENT_BY_USER, 0,0,0,0);

		if (!TBrowserPane_OpenBlankPage(iself->bw->fRootPane, slim_nil,SLIM_CONTENT_BY_SCRIPT|SLIM_CONTENT_BY_DOCWRITE)) {
			ret = SLIM_E_NOMEM;
		}
			EBLPanel_sendURLTitleUpdate(self);
	}
	else
	{
		url = in_url;

		/* Complete URL */
		if (!EBL_strstr(url, (slim_char *)"://"))
		{
			if(EBLPanel_IsOrdinaryURL(url))
			{
				if (slim_strncmp((slim_char *)"http://", in_url, 7))
				{
					if (slim_strncmp((slim_char *)"ww.", in_url, 3) == 0)
					{
						url = slim_memory_alloc(slim_strlen(in_url) +1 + 8);
						slim_strcpy(url, (slim_char *)"http://w");
						urlAlloc = slim_true;
					}
					else if (slim_strncmp((slim_char *)"w.", in_url, 2) == 0)
					{
						url = slim_memory_alloc(slim_strlen(in_url) +1 + 9);
						slim_strcpy(url, (slim_char *)"http://ww");
						urlAlloc = slim_true;
					}
					else
					{
						url = slim_memory_alloc(slim_strlen(in_url) +1 + 7);
						slim_strcpy(url, (slim_char *)"http://");
						urlAlloc = slim_true;
					}

					slim_strcat(url, in_url);
				}
			}

		}

/*
		ret = TBrowserLib_WindowSetLocation(iBrowser->browserLib, url,
											iself->bw, SLIM_CONTENT_METHOD_GET,
											SLIM_CONTENT_BY_USER, 0,0,0,0);
*/

		ret = TBrowserLib_WindowSetLocation(iBrowser->browserLib, url, iself->bw,
											 SLIM_CONTENT_METHOD_GET, 0,
											 SLIM_CONTENT_POST_PLAINTEXT, slim_nil, 0, SLIM_MIME_UNCERTAIN);

		if (ret == SLIM_E_OK)
		{
			/* Set last URL */
			if (iself->lastURLByUser)
			{
				TString_Delete(iself->lastURLByUser);
			}

			iself->lastURLByUser = String_NewCS(url);
		}

		if (urlAlloc)
		{
			slim_memory_free(url);
		}
	}

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
	return ret;
}

slim_int EBLPanel_getLastURLByUser(hEBLPanel self, slim_char *out_url)
{
	slim_int	len = 0;
	sEBLPanel	*iself = slim_nil;

	iself = slim_handle_lock(self);

	if (iself->lastURLByUser)
	{
		len = TString_Length(iself->lastURLByUser);

		if (out_url)
		{
			slim_memcpy(out_url, TString_Lock(iself->lastURLByUser), len);
			slim_memcpy(&out_url[len], "\0", 1);
			TString_Unlock(iself->lastURLByUser);
		}
	}

	slim_handle_unlock(self);

	return len;
}

slim_int EBLPanel_openStartPage(hEBLPanel self)
{
	slim_int	ret = SLIM_E_OK;
	sEBLPanel	*iself = slim_handle_lock(self);
	sEBL	*ibrowser = slim_handle_lock(iself->ebl);

	if (ibrowser->browserLib->fBrowser->fPref.fStartPage)
	{
		ret = EBLPanel_setLocation( self, TURLString_Lock(ibrowser->browserLib->fBrowser->fPref.fStartPage));
		TURLString_Unlock(ibrowser->browserLib->fBrowser->fPref.fStartPage);
	}
	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_setFocusHandlerType(hEBLPanel self, slim_int in_type)
{
	sEBLPanel* iself;
	sEBL* ibrowser;

	iself = (sEBLPanel *)slim_handle_lock(self);
	ibrowser = (sEBL *)slim_handle_lock(iself->ebl);

	TFocusHandler_SetHandlerType(&ibrowser->browserLib->fDefaultFocusHandler, in_type);

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_getFocusedURL(hEBLPanel self, slim_char *inout_buffer, slim_int *inout_bufferLen)
{
	TPageDepot			*depot;
    slim_pix			child_focused;
    TPageEventListener	*listener_focused;
    TURLString			url_string = slim_nil;
	TFocusMoveInfo		focusInfo;
	TBrowserPane		*focused_pane;
	sEBLPanel			*iself = slim_nil;
	sEBL			*iebl = slim_nil;
	slim_bool			found = slim_false;

	iself = slim_handle_lock(self);
	iebl = slim_handle_lock(iself->ebl);

	slim_memset((void *)&focusInfo, 0, sizeof(TFocusMoveInfo));

	TBrowser_FocusMoveInfo(iebl->browserLib->fBrowser, iself->bw,
						   &focusInfo, 0, 0);

	focused_pane = TFocusMoveInfo_FocusedPane(&focusInfo);
	depot = TBrowserPane_PageDepot(focused_pane);

	*inout_bufferLen = 0;
    if(focusInfo.fFocusedEventTarget)
    {
		child_focused = TPageDepot_FirstChild(depot, focusInfo.fFocusedEventTarget);

        while(child_focused && !found)
        {
			listener_focused = (TPageEventListener*)TPageDepot_LockItem(depot, child_focused);
            if(listener_focused->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR)
            {
				if(listener_focused->uSrcAnchor.fURL)
				{
					url_string = URLString_NewUS(listener_focused->uSrcAnchor.fURL);
					if (url_string)
					{
						*inout_bufferLen = TURLString_Length(url_string);
						if (inout_buffer)
						{
							slim_char *str = TURLString_Lock(url_string);
							slim_memcpy(inout_buffer, str, TURLString_Length(url_string));
							TURLString_Unlock(url_string);
							found = slim_true;
						}
						TURLString_Delete(url_string);
					}
				}
            }

			TPageDepot_UnlockItem(depot, child_focused);
			child_focused = TPageDepot_NextItem(depot, child_focused);
		}
	 }

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_setMHT(hEBLPanel self, slim_char* in_buf, slim_int in_len)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	TBrowserPageSaveInfo	info;
	slim_int				ret = 0,off,remain;
	slim_bool				loop = slim_true;

	iself = (sEBLPanel *)slim_handle_lock(self);
	iBrowser = (sEBL *)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_InitializePageSaveInfo(iBrowser->browserLib->fBrowser, &info);
	remain = in_len;
	off = 0;
	while (loop)
	{
		ret = TBrowserPageSaveInfo_Deserialize(&info, SLIM_PAGESAVE_TYPE_MHT,
											   in_buf + off, remain);
		if (ret < 0 || ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_OK)
		{
			loop = slim_false;
		}
		else
		{
			off += ret;
			remain -= ret;
		}
	}
	if (ret == SLIM_E_OK)
	{
		TBrowser_WindowReadPageSaveInfo(iBrowser->browserLib->fBrowser,
										iself->bw, &info);
	}
	TBrowser_FinalizePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

slim_int EBLPanel_setMHTAndRead(hEBLPanel self, void* in_arg,
								EBLPanel_onReadWriteType in_rw_proc,
								slim_int in_block_len)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	TBrowserPageSaveInfo info;
	slim_int ret,off,remain, len;
	slim_byte* pbuf;
	slim_handle handle;
	slim_bool bret, loop = slim_true;
	slim_int eblret = SLIM_E_OK;

	iself = (sEBLPanel *)slim_handle_lock(self);
	iBrowser = (sEBL *)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_InitializePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	handle = slim_handle_alloc(in_block_len);
	if (handle)
	{
		if ((*in_rw_proc)(in_arg, EBL_E_RW_OPEN_READ, slim_nil, slim_nil)
			== slim_true)
		{
			pbuf = slim_handle_lock(handle);
			ret = SLIM_E_WOULDBLOCK;
			len = in_block_len;
			bret = (*in_rw_proc)(in_arg, EBL_E_RW_READ, pbuf, &len);
			if (bret == slim_false)
			{
				eblret = SLIM_E_GENERIC;
				goto setmhtandread_closeit;
			}
			remain = len;
			off = 0;
			while (loop) {
				ret = TBrowserPageSaveInfo_Deserialize
					  (&info, SLIM_PAGESAVE_TYPE_MHT, pbuf + off, remain);
				if (ret < 0 || ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_OK)
				{
					loop = slim_false;
				}
				else
				{
					off += ret;
					remain -= ret;
					if (remain == 0)
					{
						len = in_block_len;
						bret = (*in_rw_proc)(in_arg, EBL_E_RW_READ, pbuf, &len);
						remain = len;
						off = 0;
						if (bret == slim_false)
						{
							eblret = SLIM_E_GENERIC;
							loop = slim_false;
						}
					}
				}
			}
			if (ret == SLIM_E_OK)
			{
				TBrowser_WindowReadPageSaveInfo(iBrowser->browserLib->fBrowser,
												iself->bw,&info);
			}
			else
			{
				eblret = ret;
			}
setmhtandread_closeit:
			(*in_rw_proc)(in_arg, EBL_E_RW_CLOSE, slim_nil, slim_nil);
			slim_handle_unlock(handle);
		}

		slim_handle_free(handle);
	}
	else
	{
		eblret = SLIM_E_NOMEM;
	}
	TBrowser_FinalizePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);

	return eblret;
}

slim_int EBLPanel_savePageToMHTAndWrite(hEBLPanel self, void* in_arg,
										EBLPanel_onReadWriteType in_rw_proc,
										slim_int in_block_len)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	TBrowserPageSaveInfo info;
	slim_int ret = SLIM_E_GENERIC;
	slim_int	off, remain;
	slim_byte* pbuf;
	slim_handle handle;
	slim_int writeret = SLIM_E_OK;
	slim_bool bret, loop = slim_true;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_InitializePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	handle = slim_handle_alloc(in_block_len);

	if (handle)
	{
		if ((*in_rw_proc)(in_arg, EBL_E_RW_OPEN_WRITE, slim_nil, slim_nil)
			== slim_true)
		{
			pbuf = slim_handle_lock(handle);
			ret = TBrowser_WindowMakePageSaveInfo(iBrowser->browserLib->fBrowser,
												  iself->bw,&info,
												  SLIM_PAGESAVE_SAVE_FULL_HEADER);

			if (ret == SLIM_E_OK)
			{
				while (loop)
				{
					remain = in_block_len;
					off = 0;

					remain = TBrowserPageSaveInfo_Serialize
							 (&info, SLIM_PAGESAVE_TYPE_MHT, pbuf + off, remain);

					if (remain > 0)
					{
						writeret = remain;
						off = 0;
						bret = slim_false;

						while (remain > 0)
						{
							slim_bool writeRet;
							writeRet = (*in_rw_proc)(in_arg, EBL_E_RW_WRITE, pbuf+off,
											    &writeret);

							if (writeRet)
							{
								remain -= writeret;
								off += writeret;
								writeret = remain;
								ret = SLIM_E_OK;
							}
							else
							{
								ret = SLIM_E_GENERIC;
								loop = slim_false;
								break;
							}
						}
					}
					else
					{
						loop = slim_false;
					}
				}
			}

			(*in_rw_proc)(in_arg, EBL_E_RW_CLOSE, slim_nil, slim_nil);
			slim_handle_unlock(handle);
		}

		slim_handle_free(handle);
	}
	else
	{
		ret = SLIM_E_NOMEM;
	}

	TBrowser_FinalizePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_openPageFromFile(hEBLPanel self, slim_char* in_filename)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	TBrowserPageSaveInfo	info;
	slim_int				ret,off,remain, len;
	slim_byte*				pbuf;
	slim_handle				handle;
	slim_int				bufSize = 1024;
	slim_int				filehandle;
	slim_bool				loop = slim_false;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_InitializePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	handle = slim_handle_alloc(bufSize);
	if (handle)
	{
		filehandle = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);

		if (filehandle != -1)
		{
			pbuf = slim_handle_lock(handle);
			ret = SLIM_E_WOULDBLOCK;
			loop = slim_true;
			len = slimFileReadPeer(filehandle, pbuf, bufSize);
			remain = len;
			off = 0;
			while (loop)
			{
				ret = TBrowserPageSaveInfo_Deserialize
					  (&info, SLIM_PAGESAVE_TYPE_MHT, pbuf + off, remain);
				if (ret < 0 || ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_OK)
				{
					loop = slim_false;
				}
				else
				{
					off += ret;
					remain -= ret;
					if (remain == 0)
					{
						len = slimFileReadPeer(filehandle, pbuf, bufSize);
						remain = len;
						off = 0;
					}

				}
			}
			if (ret == SLIM_E_OK)
			{
				TBrowser_WindowReadPageSaveInfo
				(iBrowser->browserLib->fBrowser,iself->bw,&info);
			}

			slimFileClosePeer(filehandle);
		}
		slim_handle_unlock(handle);
		slim_handle_free(handle);
	}
	TBrowser_FinalizePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

slim_int EBLPanel_savePageToFile(hEBLPanel self, slim_char* in_filename)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	TBrowserPageSaveInfo	info;
	slim_int 				ret;
	slim_int				filehandle = -1;
	slim_byte*				pbuf;
	slim_handle				handle;
	slim_int				bufSize = 10000;
	slim_bool				endWriting = slim_false;
	slim_int				retval = -1;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_InitializePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	handle = slim_handle_alloc(bufSize);
	if (handle)
	{
		filehandle = slimFileOpenPeer(in_filename, SLIM_STREAM_WRITE |
												   SLIM_STREAM_CREATE |
												   SLIM_STREAM_TRUNCATE);
		if (filehandle != -1)
		{
			pbuf = slim_handle_lock(handle);
			ret = SLIM_E_WOULDBLOCK;
			if (TBrowser_WindowMakePageSaveInfo
				(iBrowser->browserLib->fBrowser,iself->bw, &info,
				 SLIM_PAGESAVE_SAVE_FULL_HEADER) == SLIM_E_OK)
			{
				while (endWriting == slim_false)
				{
					ret = TBrowserPageSaveInfo_Serialize
						  (&info, SLIM_PAGESAVE_TYPE_MHT, pbuf, bufSize);
					if (ret <= 0)
					{
						endWriting = slim_true;
					}
					else
					{
						ret = slimFileWritePeer(filehandle, pbuf, ret);
					}
				}
			}
			slimFileClosePeer(filehandle);
			slim_handle_unlock(handle);
			slim_handle_free(handle);
		}
#ifdef CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15730
		else
		{
			slim_handle_free(handle);
		}
#endif
	}
	TBrowser_FinalizePageSaveInfo(iBrowser->browserLib->fBrowser,&info);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);

	return retval;
}

void EBLPanel_abort(hEBLPanel self)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	if (self)
	{
	iself = (sEBLPanel*)slim_handle_lock(self);
	if(iself){
		iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
			if(iBrowser){ 
				if(iBrowser->browserLib&&iBrowser->browserLib->fBrowser){
					TBrowser_WindowAbort(iBrowser->browserLib->fBrowser, iself->bw);
					TBrowser_WindowAbortScript(iBrowser->browserLib->fBrowser, iself->bw);
				}
				slim_handle_unlock((slim_handle)iself->ebl);
			}
		}
		slim_handle_unlock(self);
	}
}

void EBLPanel_delete(hEBLPanel self)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	EBL_onUIUpdateType		uiproc = slim_nil;
	sEBLUIEvent				uievent;
	hEBL				ebl;
	slim_pix				pix;
	hEBLPanel				panel = slim_nil;
	TBrowserWindow			*bw = slim_nil;

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	sEBLMediaPlayerManager* impmgr;
	hEBLMediaPlayerManager mpmgr;
	EBL_MPMRemoveInstanceByPanelCBType removeinstancebypanelproc;
#endif

	if(!self)
		return;

	iself = (sEBLPanel*)slim_handle_lock(self);
	ebl = iself->ebl;
	iBrowser = (sEBL*)slim_handle_lock(ebl);

#ifdef SLIM_CONFIG_USE_WEBGL
	if( iBrowser != slim_nil)
		EBLWebGLManager_deleteInstances(iBrowser->fWebGLManager,self);
	
	EBLList_finalize(&iself->fWebGLInstanceList);

#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	EBLPanel_hide(self);
#endif


#ifdef EBL_USE_MEDIAPLAYER_MANAGER

    /*avcontrol cleanup jscleanup*/
    mpmgr = iBrowser->fMediaPlayerManager;
	if(mpmgr){
    impmgr = slim_handle_lock(mpmgr);
		if(impmgr){
			if(impmgr->fRemoveInstanceByPanelProc)
    removeinstancebypanelproc = impmgr->fRemoveInstanceByPanelProc;
			else 
				removeinstancebypanelproc = slim_nil;

    if(removeinstancebypanelproc)
    {
        (*removeinstancebypanelproc)(impmgr->arg,self);
				if(iself->fListExists){
        TPtrList_Finalize(&iself->fMPInstanceList);
					iself->fListExists=slim_false;
				}
    }
    slim_handle_unlock(mpmgr);
		}
	}
#endif

	slim_handle_unlock(self);

#ifdef SLIM_CONFIG_USE_HBBTV
	if (EBLList_length(&iBrowser->fEBLPanelList) > 0 ||
#else
	if (EBLList_length(&iBrowser->fEBLPanelList) > 1 ||
#endif
		iBrowser->fEBLState == EBL_E_STATE_STOPPING)
	{
		iself = (sEBLPanel*)slim_handle_lock(self);
		uiproc = EBL_getUIControlProc(ebl);
		if (uiproc)
		{
			uievent.fID = EBL_E_UI_PANEL_DELETE;
			uievent.fPanel = self;
			uievent.fPanelIndex = EBLPanel_getPanelIndex(self);
			(*uiproc)(ebl, EBL_getUIControlProcArg(ebl), &uievent);
		}

		pix = EBLList_prev(&iBrowser->fEBLPanelList, iself->pix);
		EBLList_remove(&iBrowser->fEBLPanelList, iself->pix);


		TWnd_SetFocus(iself->browserPanel);
		TBrowserLib_Abort(iBrowser->browserLib, iself->bw);
		bw = TWindowCompo_BrowserWindow(iself->m_window);

#ifdef EBL_USE_EVENTLISTENER
		TAWSEventListener_Finalize(&iself->fAWSEventListenerKey);
		TAWSEventListener_Finalize(&iself->fAWSEventListenerMouse);
#endif

		TBrowserLib_RemoveBrowserWindow(iBrowser->browserLib, bw);

		TBrowserCompo_WindowDelete(iself->browserPanel, iself->m_window);
		if(iself->browserPanel)
		{
			TWnd_Delete(iself->browserPanel);
		}

		if (pix)
		{
			EBLList_getItem(&iBrowser->fEBLPanelList, pix, &panel);
		}
		else
		{
			pix = EBLList_first(&iBrowser->fEBLPanelList);

			if (slim_nil != pix)
			{
				EBLList_getItem(&iBrowser->fEBLPanelList, pix, &panel);
			}
		}

		if (panel)
		{
			EBLPanel_activate(panel);
		}
		else
		{
			iBrowser->currentpanel = 0;
		}
		if (iself->lastURLByUser)
		{
			TString_Delete(iself->lastURLByUser);
		}
		slim_handle_unlock(self);
		slim_handle_free(self);
	}

	slim_handle_unlock(ebl);
}

#ifdef SLIM_CONFIG_USE_HBBTV
void EBLPanel_deleteNoActivate(hEBLPanel self)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	EBL_onUIUpdateType		uiproc = slim_nil;
	sEBLUIEvent				uievent;
	hEBL				ebl;
/*	slim_pix				pix;*/
	TBrowserWindow			*bw = slim_nil;

	iself = (sEBLPanel*)slim_handle_lock(self);
	ebl = iself->ebl;
	slim_handle_unlock(self);
	iBrowser = (sEBL*)slim_handle_lock(ebl);

	if (EBLList_length(&iBrowser->fEBLPanelList) > 0 ||
		iBrowser->fEBLState == EBL_E_STATE_STOPPING)
	{
		iself = (sEBLPanel*)slim_handle_lock(self);
		uiproc = EBL_getUIControlProc(ebl);
		if (uiproc)
		{
			uievent.fID = EBL_E_UI_PANEL_DELETE;
			uievent.fPanel = self;
			uievent.fPanelIndex = EBLPanel_getPanelIndex(self);
			(*uiproc)(ebl, EBL_getUIControlProcArg(ebl), &uievent);
		}

/*		pix = EBLList_prev(&iBrowser->fEBLPanelList, iself->pix);*/
		EBLList_remove(&iBrowser->fEBLPanelList, iself->pix);

/*		TWnd_SetFocus(iBrowser->browserFrame);*/
		TBrowserLib_Abort(iBrowser->browserLib, iself->bw);
		bw = TWindowCompo_BrowserWindow(iself->m_window);

#ifdef EBL_USE_EVENTLISTENER
		TAWSEventListener_Finalize(&iself->fAWSEventListenerKey);
		TAWSEventListener_Finalize(&iself->fAWSEventListenerMouse);
#endif

		TBrowserLib_RemoveBrowserWindow(iBrowser->browserLib, bw);
/*		TBrowserCompo_WindowDelete(iBrowser->browserFrame, iself->m_window);*/

		iBrowser->currentpanel = 0;
		if (iself->lastURLByUser)
		{
			TString_Delete(iself->lastURLByUser);
		}
		slim_handle_unlock(self);
		slim_handle_free(self);
	}

	slim_handle_unlock(ebl);
}
#endif

void EBLPanel_activate(hEBLPanel self)
{
	sEBLPanel*				iself;
	EBL_onUIUpdateType		uiproc = slim_nil;
	sEBLUIEvent				uievent;
	hEBL				ebl;
	sEBL*					front;
	slim_int				index = 0;
#ifdef SLIM_CONFIG_USE_HBBTV
	sEBLSettingsManager		*isettings;
	TRect		r;
	slim_int VirtualWidth;
	slim_int VirtualHeight;
	TWnd					desktop;
#endif
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	sEBLMediaPlayerManager* impmgr;
	hEBLMediaPlayerManager	mpmgr;
	EBL_MPMHideInstanceByPanelCBType  fHideInstanceProc;
	EBL_MPMHideInstanceByPanelCBType  fShowInstanceProc;
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	sEBLWebGLManager* iwglmgr;
	hEBLWebGLManager	wglmgr;
	EBL_WebGLMShowInstanceByPanelCBType  fWebGLShowInstanceProc;
#endif

	if (self)
	{
		EBLPanel_updatePanZoom(self);
		iself = (sEBLPanel*)slim_handle_lock(self);

		ebl = iself->ebl;
		front = (sEBL *)slim_handle_lock(ebl);
#ifdef SLIM_CONFIG_USE_WEBGL

	wglmgr = front->fWebGLManager;
	iwglmgr = slim_handle_lock(wglmgr);
	fWebGLShowInstanceProc = iwglmgr->fShowInstanceProc;
	if (fWebGLShowInstanceProc)
		(*fWebGLShowInstanceProc)(iwglmgr->arg,front->currentpanel,slim_false);
	slim_handle_unlock(wglmgr);

#endif

#ifdef EBL_USE_MEDIAPLAYER_MANAGER

	mpmgr = front->fMediaPlayerManager;
	impmgr = slim_handle_lock(mpmgr);
	fHideInstanceProc = impmgr->fHideInstanceProc;
	if (fHideInstanceProc)
		(*fHideInstanceProc)(impmgr->arg,front->currentpanel);
	slim_handle_unlock(mpmgr);

#endif

		front->currentpanel = self;
#ifdef SLIM_CONFIG_USE_WEBGL

	wglmgr = front->fWebGLManager;
	iwglmgr = slim_handle_lock(wglmgr);
	fWebGLShowInstanceProc = iwglmgr->fShowInstanceProc;
	if (fWebGLShowInstanceProc)
		(*fWebGLShowInstanceProc)(iwglmgr->arg, self,slim_true);
	slim_handle_unlock(wglmgr);

#endif


#ifdef EBL_USE_MEDIAPLAYER_MANAGER

	mpmgr = front->fMediaPlayerManager;
	impmgr = slim_handle_lock(mpmgr);
	fShowInstanceProc = impmgr->fShowInstanceProc;
	if (fShowInstanceProc)
		(*fShowInstanceProc)(impmgr->arg, self);
	slim_handle_unlock(mpmgr);

#endif


#ifdef SLIM_CONFIG_USE_HBBTV
		/* changed iBrowser->browserFrame (which is removed
		// in the 4.1 sEBL_ struct) to iself->browserPanel   */
		if (!TWnd_IsShowing(iself->browserPanel))
			TWnd_Show(iself->browserPanel);
		TWnd_Show(iself->m_window);
		index = TBrowserCompo_WindowPos(iself->browserPanel, iself->m_window);
		TBrowserCompo_ActivateNth(iself->browserPanel, index);
		TWnd_Show(iself->browserPanel);

		if(iself->fFixedWindowMode)
		{
			VirtualHeight = iself->fVirtualHeight;
			VirtualWidth = iself->fVirtualWidth;
			TRect_SetXYWH(&r, 0, 0, VirtualWidth, VirtualHeight);
		}
		else
		{
			desktop = TWave_ActiveDesktopWnd(&front->fWave);
			TWnd_ContentRect(desktop, &r);
#ifdef EBL_USE_SETTINGS_MANAGER
			isettings = slim_handle_lock(front->fSettingsManager);
			r.fWidth = isettings->fEBLSettings.fDefaultPanelWidth;
			r.fHeight = isettings->fEBLSettings.fDefaultPanelHeight;
			slim_handle_unlock(front->fSettingsManager);
#endif
		}

		/* changed iBrowser->browserFrame (which is removed
		// in the 4.1 sEBL_ struct) to iself->browserPanel   */
		TWnd_Resize(iself->browserPanel, r.fWidth,r.fHeight);
#else /* SLIM_CONFIG_USE_HBBTV */


		index = TBrowserCompo_WindowPos(iself->browserPanel, iself->m_window);
		TBrowserCompo_ActivateNth(iself->browserPanel, index);
		/* After the panel is activated, we show the browser compo. */
		TWnd_Show(iself->browserPanel);
#endif /* SLIM_CONFIG_USE_HBBTV */


		EBL_sendPaintEvent(ebl);

		uiproc = EBL_getUIControlProc(ebl);
		if (uiproc)
		{
			slim_memset(&uievent, 0, sizeof(sEBLUIEvent));

			/* activate panel */
			uievent.fID = EBL_E_UI_PANEL_ACTIVATE;
			uievent.fPanel = self;
			uievent.fPanelIndex = EBLPanel_getPanelIndex(self);
			(*uiproc)(ebl, EBL_getUIControlProcArg(ebl), &uievent);

			EBLPanel_sendURLTitleUpdate(self);
		}
		EBLPanel_updateButtons(self);

		slim_handle_unlock(ebl);
		slim_handle_unlock(self);
	}
}

void EBLPanel_hide(hEBLPanel self)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	hEBL				ebl;
	slim_int		panelcount;
	slim_int		panelindex;

	iself = (sEBLPanel*)slim_handle_lock(self);
	ebl = iself->ebl;
	slim_handle_unlock(self);

	panelindex = EBLPanel_getPanelIndex(self);
	iBrowser = (sEBL*)slim_handle_lock(ebl);
	panelcount = EBLList_length(&iBrowser->fEBLPanelList);
	slim_handle_unlock(ebl);

	if (panelcount > 1)
	{
		slim_int i;
		for(i=0;i<panelcount;i++)
		{
			if (i != panelindex)
			{
				EBL_activateByIndex(ebl, i);
				return;
			}
		}
	}
	else
	{
		TWnd	desktop;
		TScreen *screen;
		iBrowser = (sEBL*)slim_handle_lock(ebl);

		desktop = TWave_ActiveDesktopWnd(&iBrowser->fWave);
#ifdef STB_PATCHES_173
		/* Calling the graphical peer to clear the canvas
		trigering somehow the TPageDepot_DrawCanvas would be a better idea*/
		waveClearBuffer(slim_nil, slim_nil, SLIM_COLOR_TRANSPARENT);
#endif /*STB_PATCHES_173*/
		/*Calling TWnd_Hide is necessary*/
		TWnd_Hide(iself->browserPanel);
		TWnd_InvalContentRect(desktop);
		TWnd_Update(desktop);

		screen = TWave_Screen_GetPrimaryScreen(&iBrowser->fWave);
		TScreen_Refresh(screen);
	}
	slim_handle_unlock(ebl);
}

void EBLPanel_updateButtons(hEBLPanel self)
{
	hEBL ebl;
	sEBLPanel* iself;
	EBL_onUIUpdateType	uiproc = slim_nil;
	sEBLUIEvent uievent;
	slim_bool prev, next, abort, reload;
	slim_int buttons;

	iself = (sEBLPanel*)slim_handle_lock(self);
	ebl = iself->ebl;
	abort = (iself->currentProgress != 100) ? slim_true : slim_false;
	reload = iself->fAlreadySthOpened;
	slim_handle_unlock(self);

	prev = EBLPanel_canBackForw(self, -1);
	next = EBLPanel_canBackForw(self, 1);
	buttons = 0;
	if (next)
	{
		buttons |= EBL_E_BUTTON_NEXT_ENABLED;
	}
	if (prev)
	{
		buttons |= EBL_E_BUTTON_PREV_ENABLED;
	}
	if (reload)
	{
		buttons |= EBL_E_BUTTON_RELOAD_ENABLED;
	}
	if (abort)
	{
		buttons |= EBL_E_BUTTON_STOP_ENABLED;
	}

	uiproc = EBL_getUIControlProc(ebl);
	if (uiproc)
	{
		uievent.fID = EBL_E_UI_PANEL_BUTTONS;
		uievent.fPanel = self;
		uievent.fPanelIndex = EBLPanel_getPanelIndex(self);
		uievent.u.fButtons = buttons;
		(*uiproc)(ebl, EBL_getUIControlProcArg(ebl), &uievent);
	}
}

void EBLPanel_gotoBackForw(hEBLPanel self, slim_int in_pos)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	sEBLMediaPlayerManager* impmgr;
	hEBLMediaPlayerManager mpmgr;
	EBL_MPMHideInstanceByPanelCBType hideinstancebypanelproc;
#endif

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	/*check if current page has wmp */
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	mpmgr = iBrowser->fMediaPlayerManager;
	impmgr = slim_handle_lock(mpmgr);
	hideinstancebypanelproc = impmgr->fHideInstanceProc;
	if (hideinstancebypanelproc)
		(*hideinstancebypanelproc)(impmgr->arg,self);
	slim_handle_unlock(mpmgr);
#endif

#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
    if(iBrowser->fErrorPage){
        TBrowserHistory_DoNotKeepCurrentEntry(&iself->bw->fHistory);
        iBrowser->fErrorPage=slim_false;
    }
#endif /* STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/
	TBrowserLib_WindowHistoryBackForw(iBrowser->browserLib, iself->bw, in_pos);
    
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_gotoHomepage(hEBLPanel self)
{
	sEBLPanel	*iself;
	sEBL	*iBrowser;

	if (self)
	{
		iself = (sEBLPanel*)slim_handle_lock(self);
		iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

		if (iBrowser->browserLib->fBrowser->fPref.fStartPage)
		{
			EBLPanel_setLocation
			(self, TURLString_Lock(iBrowser->browserLib->fBrowser->fPref.fStartPage));
			TURLString_Unlock(iBrowser->browserLib->fBrowser->fPref.fStartPage);
		}

		slim_handle_unlock((slim_handle)iself->ebl);
		slim_handle_unlock(self);
	}
}

slim_bool EBLPanel_canBackForw(hEBLPanel self, slim_int in_pos)
{
	slim_bool ret;
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

	ret = TBrowserLib_WindowHistoryCanBackForw(iBrowser->browserLib,
											   iself->bw, in_pos, slim_nil,
											   slim_nil, slim_nil);

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
	return ret;
}

slim_bool EBLPanel_canBackForwWithStrings(hEBLPanel self, slim_int in_pos,
										  slim_char* out_url,
										  slim_int* inout_urllen,
										  slim_char* out_title,
										  slim_int* inout_titlelen)
{
	slim_bool ret;
	sEBLPanel* iself;
	sEBL* iBrowser;
	TURLString url = slim_nil;
	TString title = slim_nil;
	slim_int urllen, titlelen;
	slim_char* purl;
	slim_char* ptitle;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);


	ret = TBrowserLib_WindowHistoryCanBackForw(iBrowser->browserLib,
											   iself->bw, in_pos, &url, &title,
											   slim_nil);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
	if (url)
	{
		urllen = TURLString_Length(url) + 1;
		purl = TURLString_Lock(url);
		if ((out_url) && (urllen <= *inout_urllen))
		{
			slim_strcpy(out_url, purl);
		}
		TURLString_Unlock(url);
		TURLString_Delete(url);
		*inout_urllen = urllen;
	}
	else
	{
		if (inout_urllen)
		{
			*inout_urllen = 0;
		}
	}
	if (title)
	{
		titlelen = TString_Length(title) + 1;
		ptitle = TString_Lock(title);
		if (out_title && inout_titlelen)
		{
			if (titlelen <= *inout_titlelen)
		        {
			       slim_strcpy(out_title, ptitle);
		        }
		}
		TString_Unlock(title);
		TString_Delete(title);

		if (inout_titlelen)
		{
		        *inout_titlelen = titlelen;
	        }
	}
	else
	{
		if (inout_titlelen)
		{
			*inout_titlelen = 0;
		}
	}
	return ret;
}

void EBLPanel_clearPanelHistory(hEBLPanel self, slim_bool in_back, slim_bool in_forward)
{
	sEBLPanel	*ipanel = slim_nil;
	sEBL	*ibrowser = slim_nil;

	ipanel = slim_handle_lock(self);
	ibrowser = slim_handle_lock(ipanel->ebl);

	TBrowserLib_WindowClearHistory(ibrowser->browserLib, ipanel->bw, in_back,
								   in_forward);

	slim_handle_unlock(ipanel->ebl);
	slim_handle_unlock(self);

	EBLPanel_updateButtons(self);
}

slim_int EBLPanel_reload(hEBLPanel self, slim_int in_mode)
{
	slim_int	ret;
	sEBLPanel*	iself;
	sEBL*	iBrowser;
	slim_int	reloadMode = BROWSERLIB_RELOAD_MODE_NORMAL_ALL;

	switch (in_mode)
	{
		case EBL_E_RELOAD_FORCE:
		{
			reloadMode = BROWSERLIB_RELOAD_MODE_FORCE_ALL;
			break;
		}
		case EBL_E_RELOAD_WEAK:
		{
			reloadMode = BROWSERLIB_RELOAD_MODE_WEAK_ALL;
			break;
		}
	}

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

	ret = TBrowserLib_WindowReload(iBrowser->browserLib, iself->bw, reloadMode);

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);

	return ret;
}

hEBLPanel EBL_findPanelBW(hEBL self, TBrowserWindow* in_bw)
{
	hEBLPanel pnel = slim_nil;
	hEBLPanel ret = slim_nil;
	slim_pix pix;
	sEBLPanel* panel;
	sEBL* front;
	front = (sEBL *)slim_handle_lock(self);
	pix = EBLList_first(&front->fEBLPanelList);
	while (pix)
	{
		EBLList_getItem(&front->fEBLPanelList, pix, &pnel);
		panel = (sEBLPanel *)slim_handle_lock(pnel);

		if (panel->bw == in_bw)
			ret = pnel;
		slim_handle_unlock(pnel);
		if (ret)
			break;
		pix = EBLList_next(&front->fEBLPanelList, pix);
	}
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_setWrapMode(hEBLPanel self, EBLWrapMode in_wrap)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBLPanel*)slim_handle_lock((slim_handle)self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

	EBLPanel_setBrowserWindowWrapMode(self, in_wrap);

	switch(in_wrap)
	{
		case EBL_E_WRAP_AS_IS:
		{
			TWindowCompo_SetDesktopViewMode(iself->m_window, slim_false, 0);
			TWindowCompo_SetDesktopViewMode(iself->m_window, slim_true, 0);
			iself->fCurrentWrapMode = EBL_E_WRAP_AS_IS;
			break;
		}
		case EBL_E_WRAP_JUSTFIT:
		{
			TWindowCompo_SetDesktopViewMode(iself->m_window, slim_true, 0);
			TBrowser_WindowSetFitIntoPane(iBrowser->browserLib->fBrowser,
										  iself->bw, slim_true);
#ifdef EBL_USE_PAN_ZOOM
			iself->fScrollRequested = slim_false;
#endif
			TBrowser_WindowRenovate(iBrowser->browserLib->fBrowser, iself->bw,
									SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
									SLIM_FLAG_NONE);
			iself->fCurrentWrapMode = EBL_E_WRAP_JUSTFIT;
			break;
		}
		case EBL_E_WRAP_SMARTFIT:
		{
			TWindowCompo_SetDesktopViewMode(iself->m_window, slim_false, 0);
			iself->fCurrentWrapMode = EBL_E_WRAP_SMARTFIT;
			break;
		}
	}

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fWrapMode, in_wrap);
#ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(iself->ebl, slim_nil, &set, self);
#else
	EBL_activatePrefSets(iself->ebl, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock((slim_handle)self);
}

EBLWrapMode EBLPanel_getWrapMode(hEBLPanel self)
{
	sEBLPanel*			iself;
	EBLWrapMode			ret;
#if 0
	sEBL*			iebl;
	sEBLSettingsManager	*isettings;
#endif /* #if 0 */

	iself = (sEBLPanel *)slim_handle_lock(self);
#if 0
	iebl = (sEBL *)slim_handle_lock(iself->ebl);
	isettings = (sEBLSettingsManager *)slim_handle_lock(iebl->fSettingsManager);

	ret = (EBLWrapMode)isettings->fEBLSettings.fWrapMode;

	slim_handle_unlock(iebl->fSettingsManager);
	slim_handle_unlock(iself->ebl);
#else
	ret = iself->fCurrentWrapMode;
#endif /* #if 0 */
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_setBrowsingMode(hEBLPanel self, EBLBrowsingMode in_mode)
{
	sEBLPanel*				iself;
	sEBL*				iBrowser;
	slim_int				mode;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	switch(in_mode)
	{
		case EBL_E_BROWSING_TEXT:
		{
			mode = SLIM_BROWSER_TEXT_BROWSING_MODE;
			break;
		}
		case EBL_E_BROWSING_RAPID:
		{
			mode = SLIM_BROWSER_RAPID_BROWSING_MODE;
			break;
		}
		case EBL_E_BROWSING_SIMPLE:
		{
			mode = SLIM_BROWSER_SIMPLE_BROWSING_MODE;
			break;
		}
		default:
		{
			mode = SLIM_BROWSER_FULL_BROWSING_MODE;
			break;
		}
	}

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

#ifdef SLIM_CONFIG_USE_TINYHTML

	TBrowser_SetBrowsingMode(iBrowser->browserLib->fBrowser, mode);
	if (iself->bw && TBrowserWindow_BrowsingMode(iself->bw) != mode)
	{
		TBrowser_WindowSetBrowsingMode(iBrowser->browserLib->fBrowser, iself->bw, mode);

#ifdef EBL_USE_PAN_ZOOM
		iself->fScrollRequested = slim_false;
#endif

        TBrowser_WindowRenovate(iBrowser->browserLib->fBrowser, iself->bw,
								SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE, SLIM_FLAG_NONE);
	}
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fDefaultBrowsingMode, in_mode);
#ifdef SLIM_CONFIG_USE_HBBTV
	EBL_activatePrefSets(iself->ebl, slim_nil, &set, self);
#else
	EBL_activatePrefSets(iself->ebl, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif

	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

EBLBrowsingMode EBLPanel_getBrowsingMode(hEBLPanel self)
{
	slim_int	retval;
	sEBLPanel*	iself;
	EBLBrowsingMode ret;

	iself = (sEBLPanel *)slim_handle_lock(self);
	retval = iself->bw->fBrowsingMode;
	slim_handle_unlock(self);
	switch(retval)
	{
		case SLIM_BROWSER_TEXT_BROWSING_MODE:
		{
			ret = EBL_E_BROWSING_TEXT;
			break;
		}
		case SLIM_BROWSER_RAPID_BROWSING_MODE:
		{
			ret = EBL_E_BROWSING_RAPID;
			break;
		}
		case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		{
			ret = EBL_E_BROWSING_SIMPLE;
			break;
		}
		default:
		{
			ret = EBL_E_BROWSING_FULL;
			break;
		}
	}

	return ret;
}

void EBLPanel_setDoctypeMode(hEBLPanel self, EBLDoctypeMode in_doctypemode)
{
	sEBLPanel		*iself = slim_nil;
	sEBL		*iBrowser = slim_nil;
	TBrowser		*browser;
	TBrowserWindow	*window;

	if (self)
	{
		iself = slim_handle_lock(self);
		iBrowser = slim_handle_lock(iself->ebl);

		browser = iBrowser->browserLib->fBrowser;
		window = iself->bw;

		if (browser && window)
		{
			switch(in_doctypemode)
			{
				case EBL_E_DOCTYPEMODE_QUIRKS:
				{
					TBrowser_WindowSetDocTypeMode(browser, window,
												  SLIM_PREF_DOCTYPEMODE_QUIRKS);
					break;
				}
				case EBL_E_DOCTYPEMODE_ALMOST_STANDARDS:
				{
					TBrowser_WindowSetDocTypeMode(browser, window,
												  SLIM_PREF_DOCTYPEMODE_ALMOST_STANDARDS);
					break;
				}
				case EBL_E_DOCTYPEMODE_FULL_STANDARDS:
				{
					TBrowser_WindowSetDocTypeMode(browser, window,
												  SLIM_PREF_DOCTYPEMODE_FULL_STANDARDS);
					break;
				}
				default:
				{
					TBrowser_WindowSetDocTypeMode(browser, window,
												  SLIM_PREF_DOCTYPEMODE_AUTO);
					break;
				}
			}

			TBrowser_WindowRenovate(browser, window,
									SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, SLIM_FLAG_NONE);
		}

		slim_handle_unlock(iself->ebl);
		slim_handle_unlock(self);
	}
}

EBLDoctypeMode EBLPanel_getDoctypeMode(hEBLPanel self)
{
	EBLDoctypeMode	ret;
	sEBLPanel		*iself;
	/*TBrowserPane	*pane;*/
	slim_int		doctypemode;

	iself = slim_handle_lock(self);
	/*pane = TBrowserWindow_RootPane(iself->bw);
	doctypemode = TBrowserPane_CurrentDocTypeMode(pane);*/

	doctypemode = TBrowserWindow_DocTypeMode(iself->bw);

	switch(doctypemode)
	{
		case SLIM_PREF_DOCTYPEMODE_QUIRKS:
		{
			ret = EBL_E_DOCTYPEMODE_QUIRKS;
			break;
		}
		case SLIM_PREF_DOCTYPEMODE_ALMOST_STANDARDS:
		{
			ret = EBL_E_DOCTYPEMODE_ALMOST_STANDARDS;
			break;
		}
		case SLIM_PREF_DOCTYPEMODE_FULL_STANDARDS:
		{
			ret = EBL_E_DOCTYPEMODE_FULL_STANDARDS;
			break;
		}
		case SLIM_PREF_DOCTYPEMODE_AUTO:
		default:
		{
			ret = EBL_E_DOCTYPEMODE_AUTO;
			break;
		}
	}

	slim_handle_unlock(self);
	return ret;
}

void EBLPanel_setAutoDetectLangset(hEBLPanel self, slim_int in_autodetect)
{
	sEBLPanel *iself;

	iself = (sEBLPanel *)slim_handle_lock(self);
	iself->fCurrentAutoDetect = in_autodetect;
	slim_handle_unlock(self);
}

slim_int EBLPanel_getAutoDetectLangset(hEBLPanel self)
{
	sEBLPanel *iself;
	slim_int langset;

	iself = slim_handle_lock(self);
	langset = iself->fCurrentAutoDetect;
	slim_handle_unlock(self);

	return langset;
}

slim_int EBLPanel_getPanelIndex(hEBLPanel self)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	slim_int ret;
	slim_pix pix;
	iself = (sEBLPanel*)slim_handle_lock((slim_handle)self);
	pix = iself->pix;
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	ret = EBLList_order(&iBrowser->fEBLPanelList,pix);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock((slim_handle)self);
	return ret;
}

slim_bool EBLPanel_getHistoryItem(hEBLPanel self, slim_int in_n,
								  TURLString *out_url, TString *out_title,
								  slim_int *out_charset)
{
	slim_bool ret;
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	ret = TBrowserLib_WindowHistoryCanBackForw(iBrowser->browserLib, iself->bw,
											   in_n, out_url, out_title,
											   out_charset);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
	return ret;
}

void EBLPanel_setHistoryBookmarkID(hEBLPanel self, slim_int in_id,
								   slim_bool in_present)
{
	sEBLPanel* iself;
	iself = (sEBLPanel*)slim_handle_lock(self);
	iself->currentbookmarkhistoryid = in_id;
	iself->presentinbookmarkhistory = in_present;
	slim_handle_unlock(self);
}

slim_int EBLPanel_getHistoryBookmarkID(hEBLPanel self, slim_bool* out_present)
{
	slim_int ret;
	sEBLPanel* iself;
	iself = (sEBLPanel*)slim_handle_lock(self);
	ret = iself->currentbookmarkhistoryid;
	if (out_present)
	{
		*out_present = iself->presentinbookmarkhistory;
	}
	slim_handle_unlock(self);
	return ret;
}

void EBLPanel_setMag(hEBLPanel self, slim_int in_numer, slim_int in_denom)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

#ifdef EBL_USE_PAN_ZOOM
	iself->fScrollRequested = slim_false;
#endif

#ifdef EBL_USE_PLATE_ZOOM
	TBrowser_WindowSetDrawMag(iBrowser->browserLib->fBrowser, iself->bw, in_numer, in_denom);
#else
	TBrowser_WindowSetMag(iBrowser->browserLib->fBrowser, iself->bw, in_numer,
						  in_denom);
	TBrowser_WindowRenovate(iBrowser->browserLib->fBrowser, iself->bw,
						SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
						SLIM_FLAG_NONE);
#endif

	slim_handle_unlock((slim_handle)iself->ebl);
#ifdef EBL_USE_PAN_ZOOM
	iself->fScrollRequested = slim_false;
	iself->fNumerator = in_numer;
	iself->fDenominator = in_denom;
#endif
	iself->fCurrentZoom = in_numer;
	iself->fCurrentZoomDenom = in_denom;

	slim_handle_unlock(self);
}

void EBLPanel_getMag(hEBLPanel self, slim_int *inout_numer,
					 slim_int *inout_denom)
{
	sEBLPanel	*iself;

	iself = slim_handle_lock(self);
	if (inout_numer)
	{
		*inout_numer = iself->fCurrentZoom;
	}
	if (inout_denom)
	{
		*inout_denom = iself->fCurrentZoomDenom;
	}
	slim_handle_unlock(self);
}

void EBLPanel_setFontSizeId(hEBLPanel self, slim_int in_id)
{
	sEBLPanel *iself;

	iself = (sEBLPanel *)slim_handle_lock(self);
	iself->fCurrentFontSizeId = in_id;
	slim_handle_unlock(self);
}

EBLFontSizeId EBLPanel_getFontSizeId(hEBLPanel self)
{
	sEBLPanel *iself;
	EBLFontSizeId ret;

	iself = (sEBLPanel *)slim_handle_lock(self);
	ret = iself->fCurrentFontSizeId;
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_setTextMag(hEBLPanel self, slim_int in_numer, slim_int in_denom)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TBrowser_WindowSetTextMag(iBrowser->browserLib->fBrowser, iself->bw,
							  in_numer, in_denom);
	if (TBrowserWindow_SelectedPane(iself->bw) == slim_nil)
	{
		TBrowser_WindowRePageMake(iBrowser->browserLib->fBrowser, iself->bw);
	}
	else
	{
		TBrowser_WindowRenovate(iBrowser->browserLib->fBrowser, iself->bw,
			SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
			SLIM_FLAG_NONE);
	}
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_getPageSource(hEBLPanel self, slim_char *inout_pagesource, slim_int *inout_len)
{
	sEBLPanel		*iself;
	sEBL		*iebl;
	TBrowserWindow	*window;
	TBrowserPane	*pane;

	if (inout_len)
	{
		iself = slim_handle_lock(self);
		iebl = slim_handle_lock(iself->ebl);

		window = iself->bw;
		pane = TBrowserWindow_RootPane(window);

		*inout_len = TBrowser_WindowGetPaneSource(iebl->browserLib->fBrowser, window,
										   pane, inout_pagesource);
		slim_handle_unlock(self);
		slim_handle_unlock(iself->ebl);
	}
}

void EBLPanel_setImageSelectMode(hEBLPanel self, slim_bool in_image_sel)
{
	TBrowserPane* pane;
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel *)slim_handle_lock(self);

	pane = TBrowserWindow_RootPane(iself->bw);
	iBrowser = (sEBL *)slim_handle_lock(iself->ebl);

	TBrowser_PaneSetImageSelectMode(iBrowser->browserLib->fBrowser, pane,
									in_image_sel);

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}

TContent EBLPanel_selectedImageData(hEBLPanel self)
{
	sEBL* iBrowser;
	TBrowserPane* pane;
	sEBLPanel* iself;
	TContent content = slim_nil;

	iself = (sEBLPanel *)slim_handle_lock(self);

	pane = TBrowserWindow_RootPane(iself->bw);
	iBrowser = (sEBL *)slim_handle_lock(iself->ebl);

	content = TBrowser_PaneSelectedImageData(iBrowser->browserLib->fBrowser,
											 pane);

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);

	return content;
}

slim_int EBLPanel_saveSelectedImage(hEBLPanel self, slim_char *in_file_name)
{
	TContent content = slim_nil;
	slim_int cType;
	slim_int	cLength;
	slim_int	ret = SLIM_E_OK;
	slim_vhandle cImage;
	slim_byte *	ptr;
	slim_int desc;
	slim_char file_extension[5];
	slim_handle hfname;
	slim_char* pfname;
	slim_int iToWrite = 0;
	slim_int iPartWritten = 0;

	content = EBLPanel_selectedImageData(self);

	if (content)
	{
		cLength =	TContent_CurrentLength(content);
		cType	=	TContent_ContentType(content);
		cImage	=	TContent_Content(content);

		switch (cType)
		{
			case SLIM_MIME_IMAGE_GIF:
				slim_strcpy(file_extension,(slim_char*)".gif");
				break;
			case SLIM_MIME_IMAGE_JPEG:
			case SLIM_MIME_IMAGE_PJPEG:
				slim_strcpy(file_extension,(slim_char*)".jpg");
				break;
			case SLIM_MIME_IMAGE_PNG:
				slim_strcpy(file_extension,(slim_char*)".png");
				break;
			case SLIM_MIME_IMAGE_BMP:
				slim_strcpy(file_extension,(slim_char*)".bmp");
				break;
			default:
				slim_strcpy(file_extension,(slim_char*)".gif");

		}

		hfname = slim_handle_alloc(slim_strlen(in_file_name) + slim_strlen(file_extension));
		if (hfname == slim_nil)
		{
			return SLIM_E_NOMEM;
		}

		pfname = slim_handle_lock(hfname);
		slim_strcpy(pfname,(slim_char*)in_file_name);
		slim_strcat(pfname, file_extension);

		desc = slimFileOpenPeer(pfname, SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE | SLIM_STREAM_WRITE);

		if (desc != -1)
		{
			ptr = (slim_byte*) slim_vhandle_lock(cImage);

			if (ptr)
			{
				while (iToWrite < cLength)
				{
					iPartWritten = slimFileWritePeer(desc, &ptr[iToWrite],
													 cLength-iToWrite);

					/* An error occured... may be disc is full */
					if (iPartWritten < 0)
					{
						ret = SLIM_E_GENERIC;
						break;
					}
					iToWrite += iPartWritten;
				}


			}

			slim_vhandle_unlock(cImage);
			slimFileClosePeer(desc);
		}
		else
		{
			ret = SLIM_E_GENERIC;
		}

		slim_handle_unlock(hfname);
		slim_handle_free(hfname);
	}

	return ret;
}

void EBLPanel_updatePanZoom(hEBLPanel self)
{
#ifdef EBL_USE_PAN_ZOOM
	sEBLPanel*			iself;
	sEBL*			iBrowser;
	sEBLSettingsManager*		iSettings;
	TRect rect;
	slim_int x,y,w,h;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	iSettings = (sEBLSettingsManager*)slim_handle_lock
									(iBrowser->fSettingsManager);

	w = ((iSettings->fEBLSettings.fDefaultPanelWidth -
		  iSettings->fEBLSettings.fScrollbarSize) *
		  iself->fNumerator) / iself->fDenominator;
	h = ((iSettings->fEBLSettings.fDefaultPanelHeight -
		  iSettings->fEBLSettings.fScrollbarSize) *
		  iself->fNumerator) / iself->fDenominator;
	x = (iSettings->fEBLSettings.fDefaultPanelWidth -
		  iSettings->fEBLSettings.fScrollbarSize-w) / 2;
	y = (iSettings->fEBLSettings.fDefaultPanelHeight -
		  iSettings->fEBLSettings.fScrollbarSize-h) / 2;

	TRect_SetXYWH(&rect,x,y,w,h);
	iself->fPanZoomRect = rect;
	if (iBrowser->currentpanel == self)
	{
		EBL_setPanZoomInfo(iself->ebl,iself->fPanZoomMode,&rect);
	}

	slim_handle_unlock(iBrowser->fSettingsManager);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
#endif
}

void EBLPanel_updatePanZoomWithRect(hEBLPanel self)
{
#ifdef EBL_USE_PAN_ZOOM
	sEBLPanel* iself;
	sEBL* iBrowser;
	TRect rect;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TRect_SetRect(&rect,&iself->fRequestRect);
	iself->fPanZoomRect = rect;
	if (iBrowser->currentpanel == self)
		EBL_setPanZoomInfo(iself->ebl,iself->fPanZoomMode,&rect);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
#endif
}

void EBLPanel_setPanZoom(hEBLPanel self, slim_bool in_panzoom,
						 slim_int in_minpercentage, slim_int in_stepsize)
{
	sEBLPanel* iself;
	hEBL ebl;
#ifdef EBL_USE_PAN_ZOOM
	sEBL* iBrowser;
#endif

	iself = (sEBLPanel*)slim_handle_lock(self);
	ebl = iself->ebl;
#ifdef EBL_USE_PAN_ZOOM
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	iself->fPanZoomMode = in_panzoom;
	iself->fPanZoomMinPercentage = in_minpercentage;
	iself->fNumerator = in_minpercentage;
	iself->fDenominator = 100;
	if (in_panzoom == slim_false)
	{
		iself->fOriginal = slim_true;
#ifdef EBL_USE_PLATE_ZOOM
		TBrowser_WindowSetDrawMag(iBrowser->browserLib->fBrowser, iself->bw, 1, 1);
#else
		TBrowser_WindowSetMag(iBrowser->browserLib->fBrowser, iself->bw, 1, 1);
#endif
	}
	else
	{
		iself->fOriginal = slim_false;
		iself->fZoomed = slim_true;
		iself->fNumeratorZoomed = iself->fPanZoomMinPercentage;
		iself->fDenominatorZoomed = 100;
		iself->fPanZoomStepSize = in_stepsize;
#ifdef EBL_USE_PLATE_ZOOM
		TBrowser_WindowSetDrawMag(iBrowser->browserLib->fBrowser, iself->bw, iself->fPanZoomMinPercentage, 100);
#else
		TBrowser_WindowSetMag(iBrowser->browserLib->fBrowser, iself->bw,
							  iself->fPanZoomMinPercentage, 100);
#endif
	}
	iself->fScrollRequested = slim_false;
#ifndef EBL_USE_PLATE_ZOOM
	TBrowser_WindowRenovate(iBrowser->browserLib->fBrowser, iself->bw,
							SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED,
							SLIM_FLAG_NONE);
#endif

	slim_handle_unlock((slim_handle)iself->ebl);
#endif
	slim_handle_unlock(self);
	EBL_sendPaintEvent(ebl);
}

slim_bool EBLPanel_getPanZoom(hEBLPanel self)
{
	slim_bool	panzoom = slim_false;

#ifdef EBL_USE_PAN_ZOOM
	sEBLPanel	*iself = (sEBLPanel *)slim_handle_lock(self);
	panzoom = iself->fPanZoomMode;
	slim_handle_unlock(self);
#endif

	return panzoom;
}

void EBLPanel_setEncoding(hEBLPanel self, slim_int in_charset,
						  slim_int in_langset)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	TBrowserLib_WindowSetPageCharset(iBrowser->browserLib, iself->bw,
									 in_charset, in_langset);
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_getCurrentCharset(hEBLPanel self, slim_int *out_charset)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	if (self != slim_nil) {
		iself = (sEBLPanel*)slim_handle_lock(self);
		iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

		*out_charset = TBrowserPane_CurrentCharSet(TBrowserWindow_RootPane(iself->bw));

		slim_handle_unlock((slim_handle)iself->ebl);
		slim_handle_unlock(self);
	}
}

void EBLPanel_getTitle(hEBLPanel self, slim_char* out_title,
					   slim_int* inout_titlelen)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	TString istr;
	slim_char* s;
	slim_int len;

	if (inout_titlelen == slim_nil)
		return;
	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);
	istr = TBrowser_WindowMakeRootPaneTitle(iBrowser->browserLib->fBrowser,
											iself->bw);
	if (istr)
	{
		s = TString_Lock(istr);
		len = slim_strlen(s);
		if ((out_title) && (*inout_titlelen >= len+1))
		{
			slim_memcpy(out_title,s,len+1);
		}
		*inout_titlelen = len+1;
		TString_Unlock(istr);
		TString_Delete(istr);
	}
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_getURL(hEBLPanel self, slim_char* out_url, slim_int* inout_urllen)
{
	sEBLPanel* iself;
	sEBL* iBrowser;
	TString istr;
	slim_char* s;
	slim_int len;
	TBrowser* Browser;
	slim_int err, mode;

	if (inout_urllen == slim_nil)
		return;

	/*DO NOT SET inout_urllen to zero BEFORE it's checked bellow!*/

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

	Browser = iBrowser->browserLib->fBrowser;
	mode = Browser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
	err = TBrowser_PaneMakeURLReadableString(Browser, TBrowserWindow_RootPane(iself->bw),
			LangSetInfo_GetArchCharSet(Browser->fPref.fI18NArchLangSet), mode, &istr);

	/*istr = TBrowser_WindowMakeRootPaneURL(iBrowser->browserLib->fBrowser,
										  iself->bw);*/
	if ((istr) && (SLIM_E_OK == err))
	{
		s = TString_Lock(istr);
		len = slim_strlen(s);
		if ((out_url) && (*inout_urllen >= len))
		{
			slim_memcpy(out_url,s,len+1);
		}
		*inout_urllen = len;
		TString_Unlock(istr);
		TString_Delete(istr);
	}
	else
	{
		*inout_urllen = 0;
	}
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

void EBLPanel_getProgressSecureStatus(hEBLPanel self, slim_int* out_progress,
									  slim_bool* out_secure)
{
	sEBLPanel* iself;
	sEBL* iBrowser;

	iself = (sEBLPanel*)slim_handle_lock(self);
	iBrowser = (sEBL*)slim_handle_lock((slim_handle)iself->ebl);

	if (out_progress != slim_nil)
	{
		*out_progress = iself->currentProgress;
	}
	if (out_secure != slim_nil)
	{
		*out_secure = TBrowser_IsRootDocSecure(iBrowser->browserLib->fBrowser,
											   iself->bw);
	}
	slim_handle_unlock((slim_handle)iself->ebl);
	slim_handle_unlock(self);
}

TBrowserWindow* EBLPanel_getBrowserWindow(hEBLPanel self)
{
	sEBLPanel* iself;
	TBrowserWindow* ret = slim_nil;

	if(self)
	{
		iself = (sEBLPanel *)slim_handle_lock(self);
		ret = iself->bw;
		slim_handle_unlock(self);
	}

	return ret;
}

slim_bool EBLPanel_searchText(hEBLPanel self, slim_char *in_s, slim_int in_len,
							  slim_int in_flag)
{
	slim_bool		ret = slim_false;
	sEBLPanel		*iself = (sEBLPanel *)slim_handle_lock(self);
	sEBL		*ifront = (sEBL *)slim_handle_lock(iself->ebl);
	slim_int		charset;
	TBrowserPref	prefs;

	EBL_getSettingsSnapshot(iself->ebl, &prefs, slim_nil);
	charset = LangSetInfo_GetArchCharSet(prefs.fI18NArchLangSet);

	ret = TBrowserLib_WindowSearchText(ifront->browserLib, iself->bw,
										  in_s, in_len, charset, in_flag);

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);

	return ret;
}

void EBLPanel_enableVirtualPointer(hEBLPanel self, slim_bool in_enable)
{
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER

	sEBLPanel		*iself = slim_handle_lock(self);
	sEBL		*iebl = slim_handle_lock(iself->ebl);
	TBrowser		*browser;

	TPointerHandler *pointer_handler;

	browser = TBrowserWindow_Browser(iself->bw);
	pointer_handler = TBrowser_VirtualPointer_PointerHandler(browser);

	TBrowser_PlateVP_WindowSetEnable(iebl->browserLib->fBrowser, iself->bw, in_enable);
	if (in_enable)
	{
		TPointerHandler_WindowMoveCursorToNearlyFocusedTarget(pointer_handler, iself->bw);
	}
	else
	{
		TPointerHandler_WindowSetFocusToNearlyTarget(pointer_handler, iself->bw);
		EBL_sendPaintEvent(iself->ebl);
	}

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);

#endif
#endif
}

slim_bool EBLPanel_isVirtualPointerEnabled(hEBLPanel self)
{
	slim_bool	ret = slim_false;

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER

	sEBLPanel *iself = slim_handle_lock(self);
	sEBL *iebl = slim_handle_lock(iself->ebl);

	ret = TBrowserLib_PlateVP_WindowIsEnableVP(iebl->browserLib, iself->bw);

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);

#endif

	return ret;
}

void EBLPanel_scrollTo(hEBLPanel self, slim_int in_x, slim_int in_y)
{
	sEBLPanel		*iself;
	TBrowserPane	*pane;

	iself = slim_handle_lock(self);
	pane = TBrowserWindow_RootPane(iself->bw);
	TBrowserPane_ScrollTo(pane, in_x, in_y);

	slim_handle_unlock(self);
}

void EBLPanel_selectAll(hEBLPanel self)
{
	sEBLPanel	*iself = slim_handle_lock(self);
	TBrowser_WindowSelectAllText(iself->bw->fApp, iself->bw);
	slim_handle_unlock(self);
}

void EBLPanel_clearSelectedText(hEBLPanel self)
{
	sEBLPanel	*iself = slim_handle_lock(self);
	TBrowser_WindowClearTextSelection(iself->bw->fApp, iself->bw);
	slim_handle_unlock(self);
}

void EBLPanel_scrollBy(hEBLPanel self, slim_int in_x, slim_int in_y)
{
	sEBLPanel	*iself;
	TBrowserPane   *pane;

	iself = slim_handle_lock(self);
	pane = TBrowserWindow_FocusedPane(iself->bw);
	if (slim_nil == pane)
	{
		pane = TBrowserWindow_RootPane(iself->bw);
	}
	TBrowserPane_ScrollBy(pane, in_x, in_y);
	slim_handle_unlock(self);
}

void EBLPanel_getSelectedText(hEBLPanel self, slim_char *inout_text, slim_int *inout_len)
{
	sEBLPanel	*iself;
	sEBL	*iebl;
	TString		s;

	if (inout_len)
	{
		*inout_len = 0;
	}

	iself = slim_handle_lock(self);
	iebl = slim_handle_lock(iself->ebl);

	if (TBrowser_WindowIsTextSelected(iebl->browserLib->fBrowser, iself->bw))
	{
		s = TBrowser_WindowMakeSelectedTextString(iebl->browserLib->fBrowser,
												  iself->bw, SLIM_T("\015\012"));

		if (inout_len)
		{
			*inout_len = TString_Length(s);
		}
		if (inout_text)
		{
			slim_memcpy(inout_text, TString_Lock(s), TString_Length(s));
			TString_Unlock(s);
		}
	}

	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}


void EBLPanel_getControlInfo(hEBLPanel self, TAWSControl in_control, TAWSControlInfo *out_info)
{
	TPageDepot			*depot;
	TBrowserPane		*focused_pane;
	sEBLPanel			*iself = slim_nil;
	TWnd wnd;
	slim_pix pix;

	iself = slim_handle_lock(self);
	focused_pane = TBrowserWindow_FocusedPane(iself->bw);
	wnd = (TWnd)TWnd_UserData(in_control);
	TPWSControl_GetControlInfo(in_control, out_info);

	if (focused_pane)
	{
		depot = TBrowserPane_PageDepot(focused_pane);
		pix = (slim_pix) TWnd_UserData(wnd);
		if (pix)
		{
			TPageDepot_InitAWSControlInfo(depot, pix, slim_nil,out_info);
		}
	}

	slim_handle_unlock(self);
}

hEBLPanel EBL_GetCurrentPanel(hEBL self)
{
	hEBLPanel panel;
	sEBL* front;
	front = (sEBL *)slim_handle_lock(self);
	panel = front->currentpanel;
	slim_handle_unlock(self);
	return panel;
}
#ifdef SLIM_CONFIG_USE_WIDGET
hEBLPanel EBL_GetPanelByNodeID(hEBL self, slim_int in_nodeid)
{

	hEBLPanel pnel = slim_nil;
	slim_pix pix;
	slim_pix next_pix;
	sEBLPanel* iself;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);

	pix = EBLList_first(&iEBL->fEBLPanelList);
	while (pix) {
		EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);
		iself = slim_handle_lock(pnel);
		if (iself->fNodeID == in_nodeid) {
			slim_handle_unlock(pnel);
			slim_handle_unlock(self);
			return pnel;
		}
		slim_handle_unlock(pnel);
		next_pix = EBLList_next(&iEBL->fEBLPanelList, pix);
		pix = next_pix;
	}

	slim_handle_unlock(self);

	return slim_nil;
}

void EBLPanel_setWidgetRect (hEBLPanel self, TRect* in_rect)
{
	sEBLPanel* iself;
	iself = (sEBLPanel*)slim_handle_lock(self);
	slim_handle_unlock(self);
	iself->fWidgetRect = *in_rect;
}

void EBLPanel_getWidgetRect (hEBLPanel self, TRect* out_rect)
{
	sEBLPanel* iself;
	iself = (sEBLPanel*)slim_handle_lock(self);
	slim_handle_unlock(self);
	*out_rect = iself->fWidgetRect;
}
#endif /* SLIM_CONFIG_USE_WIDGET */


void EBLPanel_getPanelOffset(hEBLPanel self,slim_int* out_dx, slim_int* out_dy)
{
	iTWnd			*iwnd = slim_nil;
	sEBLPanel	*iself = slim_handle_lock(self);

	iwnd = (iTWnd *)slim_handle_lock(iself->browserPanel);
	slim_handle_unlock(iself->browserPanel);

	*out_dx =iwnd->fBoundRect.fX;
	*out_dy =iwnd->fBoundRect.fY;
	slim_handle_unlock(self);
}

void EBLPanel_getPanelRect(hEBLPanel self, TRect* out_r)
{
	iTWnd			*iwnd = slim_nil;
	sEBLPanel	*iself = slim_handle_lock(self);

	iwnd = (iTWnd *)slim_handle_lock(iself->browserPanel);
	slim_handle_unlock(iself->browserPanel);

	*out_r =iwnd->fBoundRect;
 	slim_handle_unlock(self);
}

TBrowserCompo* EBLPanel_getBrowserCompo(hEBLPanel self)
{
	TBrowserCompo* ret;
	sEBLPanel* iself = (sEBLPanel *)slim_handle_lock(self);
	ret = iself->browserPanel;
	slim_handle_unlock(self);
	return ret;
}

#ifdef STB_PATCHES_WIDGET
hEBLPanel EBLPanel_activateByIndex(hEBL self, slim_int in_index)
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
		return pnel;
	}
	return slim_nil;
}
#endif /* STB_PATCHES_WIDGET */

slim_bool EBLPanel_IsFullscreen(hEBLPanel self)
{
	slim_bool ret = slim_false;
	sEBLPanel* iself = (sEBLPanel *)slim_handle_lock(self);
	ret = iself->fIsFullscreen;
	slim_handle_unlock(self);
	return ret;
}

void EBLPanel_SetFullscreen(hEBLPanel self, slim_bool in_fullscreen)
{
	sEBLPanel* iself = (sEBLPanel *)slim_handle_lock(self);
	iself->fIsFullscreen = in_fullscreen;
	slim_handle_unlock(self);
}

slim_int EBLPanel_GetType(hEBLPanel self)
{
	int type = EBLPANEL_U;
	sEBLPanel* iself = (sEBLPanel *)slim_handle_lock(self);
	type = iself->fPaneType;
	slim_handle_unlock(self);
	return type;
}


slim_bool EBLPanel_CanResize(hEBLPanel self)
{
	slim_bool ret= slim_false;
	sEBLPanel* iself = (sEBLPanel *)slim_handle_lock(self);
	ret = iself->fCanResize;
	slim_handle_unlock(self);
	return ret;
}
