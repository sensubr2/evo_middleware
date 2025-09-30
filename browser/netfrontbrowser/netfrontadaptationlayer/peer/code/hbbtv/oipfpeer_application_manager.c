
#include <ebl.h>
#include "nfengine_intf.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#include <oipf_application_manager_private.h>

extern slim_int
OIPFApplicationPrivateData_GetCurrentChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID);

void 
OIPFAppMgr_notifyApplicationPeer(TOIPFContext in_ctx, OIPFAppMgrNotificationEnum in_notificationType, 
    uTOIPFPeerNotificationTarget* in_target)
{
    SLIM_DP(("Peer API call: OIPFAppMgr_notifyApplicationPeer"));
}

slim_bool
OIPFAppMgr_isBroadbandOperationalPeer(TOIPFContext in_ctx)
{
	SLIM_DP(("Peer API call: OIPFAppMgr_isBroadbandOperationalPeer"));
	/* "if up" or similar command could be issued. However, this method is subject to dispute,
	since it is difficult (if not impossible) to figure whether a page can be loaded just based on this method. */
	return slim_true;
}

slim_word currentkeyset;

slim_word
OIPFAppMgr_getPlatformAvailableKeySetPeer(TOIPFContext in_ctx)
{
	currentkeyset = 0x7FF;/* all */
	return currentkeyset;
}

void
OIPFAppMgr_setKeySetPeer(TOIPFContext in_ctx, slim_word in_keyset)
{
	currentkeyset = in_keyset;
	SLIM_DP(("Peer API call: OIPFAppMgr_setKeySetPeer %08X", in_keyset));
}

slim_int
OIPFApplicationPrivateData_GetCurrentChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID)
{
	*out_ccID = slim_nil;
	SLIM_DP(("Peer API call: OIPFApplicationPrivateData_GetCurrentChannelPeer"));
	*out_ccID = OIPF_AllocateString(SLIM_T("ccid:1"), 6);
	return SLIM_E_OK;
}


slim_bool
OIPFAppMgr_onCreateApplication(TOIPFAppMgr self, slim_pix in_apppix, slim_char* in_uri,
							   slim_opaque in_ctx, TBrowserWindow** out_bw,
							   slim_opaque* out_panel)
{
	hEBLPanel panel;
	slim_opaque ebl;
#ifndef NF_VERSION_MAJOR_THREE
	TRect rect = {0};
#endif /* !NF_VERSION_MAJOR_THREE */

	ebl = in_ctx;
	
#ifdef NF_VERSION_MAJOR_THREE
	panel = EBL_createPanel((hEBL)ebl);
#else
	EBL_getDefaultPanelSize((hEBL)ebl, &rect.fWidth, &rect.fHeight);
    
	SLIM_DP(("OIPFAppMgr_onCreateApplication: Panel size = [%d: %d: %d: %d]\n",
			rect.fX,rect.fY,rect.fWidth,rect.fHeight));
	panel = EBL_createPanel((hEBL)ebl, &rect, slim_true, EBLPANEL_N | EBLPANEL_H);
#endif
	if (!panel)
	{
		SLIM_DP(("OIPFAppMgr_onCreateApplication: Not able to create panel"));
		return slim_false;
	}
	if (in_uri)
	{
		EBLPanel_setLocation(panel, in_uri);
		SLIM_DP(("OIPFAppMgr_onCreateApplication: %s", in_uri));
	}
	else
	{
		SLIM_DP(("OIPFAppMgr_onCreateApplication"));
	}
	if (out_panel)
	{
		*out_panel = (slim_opaque)panel;
	}
	if (out_bw)
	{
		*out_bw = EBLPanel_getBrowserWindow(panel);
	}
	return slim_true;
}

slim_bool
OIPFAppMgr_onSetLocation(TOIPFAppMgr self, slim_opaque in_ctx, slim_opaque in_panel, slim_char* in_url)
{
	slim_bool ret;

	ret = (EBLPanel_setLocation((hEBLPanel)in_panel, in_url) == SLIM_E_OK) ? slim_true : slim_false;
	return ret;
}

slim_bool
OIPFAppMgr_onDestroyApplication(TOIPFAppMgr self, slim_pix in_apppix,
								slim_opaque in_ctx, TBrowserWindow* in_bw,
								slim_opaque in_panel)

{
	slim_opaque ebl;

	ebl = in_ctx;

	EBLPanel_delete((hEBLPanel)in_panel);

	SLIM_DP(("OIPFAppMgr_onDestroyApplication"));
	return slim_true;

}


slim_bool
OIPFApplication_onShow(slim_opaque in_panel, slim_opaque in_ctx)
{
	EBLPanel_activate((hEBLPanel)in_panel);
	SLIM_DP(("OIPFApplication_onShow"));
	return slim_true;
}

slim_bool
OIPFApplication_onHide(slim_opaque in_panel, slim_opaque in_ctx)
{
	slim_opaque ebl;

	ebl = in_ctx;

	EBLPanel_hide((hEBLPanel)in_panel);

	SLIM_DP(("OIPFApplication_onHide"));
	return slim_true;
}

#endif /*SLIM_CONFIG_USE_HBBTV*/


