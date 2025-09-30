/*
	standard_browser_dummy.c
	Copyright(c) 2004-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


/*#include <apps/browser/private.h>*/

#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include "slim/wave/wvpeer.h"

/* EBL related header files */
#include "ebl.h"
#include "eblprivate.h"

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <custom/cehtml/custom_cehtml.h>
#include <slim/cehtml/cehtml.h>
#endif /* CE-HTML Extension */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
static void
TStandardBrowser_CmdHandle_Request3PNSubScription(slim_opaque self, TBrowserCommand *in_cmd)
{
#ifdef SLIM_CONFIG_CEA_3PN //wildcat porting
	TBrowserCommand_3PN_Subscription *cmd = (TBrowserCommand_3PN_Subscription *)(in_cmd->u.User.fUserData);
	TApplicationManager *appmngr;
	TApplicationClass *classe;
	TApp3PNPolling app_3pn;
	slim_pix pix;
	slim_bool res = slim_false;
	slim_int i_ret;

	appmngr = TStandardBrowser_ApplicationManager(self);
	classe = TApplicationManager_FindClass(appmngr, STANDARD_APPNAME_3PNPOLLING);
	app_3pn = (TApp3PNPolling)classe->fApplication;

	pix = TApp3PNPolling_Check_PollingClient(app_3pn, cmd->fURL);
	if (cmd->fPeriod == 0) {		
		if (pix != slim_pix_nil) {
			TApp3PNPolling_Delete_PollingClient(app_3pn, pix);
			res = slim_true;
		}
	} else if (cmd->fPeriod < 0) {
		res = (pix != slim_pix_nil);
	} else {
		if (pix != slim_pix_nil) {
			res = (TApp3PNPolling_Update_PollingClient(app_3pn, pix, cmd->fName, cmd->fType, cmd->fPeriod * 1000) == SLIM_E_OK);
		} else {
			/* ignore the request if number is over */
			if (TApp3PNPolling_TotalNum(app_3pn) < SLIM_CONFIG_3PN_POLLING_LIMIT) {
				i_ret = CommonUtil_MessageDialog(TStandardBrowser_Wave(self), 
												TString_Lock(cmd->fType),
												GetText(IDS_3PN_SUBTONOTIFY_CAPTION),
												MESSAGEBOX_TYPE_OKCANCEL);
				TString_Unlock(cmd->fType);
				if(i_ret == IDOK) {
					if (TApp3PNPolling_SetHTTPHeader(app_3pn, TStandardBrowser_AppBrowser(self))) {
						res = (TApp3PNPolling_Add_PollingClient(app_3pn, cmd->fURL, cmd->fName, cmd->fType, cmd->fPeriod * 1000) == SLIM_E_OK);
					}
				}
			}
		}
	}
	cmd->fResult = res;	
#endif	
}
#endif/* SLIM_CONFIG_CEA_2014_A_EXTENSION */


slim_int
StandardBrowser_CommandProc(slim_opaque in_user_data, TBrowserCommand *in_cmd, TBrowserReply *inout_reply)
{

	slim_int ret = BROWSERLIB_HOOKCMD_DEFAULT;
	sEBL		*iself;	
	iself = slim_handle_lock(in_user_data);

	switch (in_cmd->fCommandID) {
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	case SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION:
		TStandardBrowser_CmdHandle_Request3PNSubScription(in_user_data, in_cmd);
		inout_reply = slim_nil;
		ret =  BROWSERLIB_HOOKCMD_CMPLETE;
		break;
#endif
	default:
		break;
	}

	slim_handle_unlock(in_user_data);

	
	return ret;
	
}

