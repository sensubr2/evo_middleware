
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfrontkey.h"
#include "netfunctdec.h"
#include "netfrontdialog.h"

#include "netfrontmemory.h"


#ifdef ENABLE_DIALOG_BOX

static NF_ENGINE_DATA_TYPE_EFront         f_self     = NULL;
static TBrowserCommand *f_in_cmd   = NULL ;
static BUTTON_TYPE f_button_type   = BUTTON_TYPE_NONE;



slim_bool alertBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self)
{
  slim_bool ret = slim_true;

  f_self = self;
  f_in_cmd = NetfrontMemory_Malloc(sizeof(TBrowserCommand));
  if(f_in_cmd)
  {
    memset(f_in_cmd,0,sizeof(TBrowserCommand));
    f_in_cmd->fCommandID = in_cmd->fCommandID;
    f_in_cmd->u.JSAlertDialog.fBind = (TDOMBind *)NetfrontMemory_Malloc(sizeof(TDOMBind));
    if(f_in_cmd->u.JSAlertDialog.fBind)
    {
       *(f_in_cmd->u.JSAlertDialog.fBind) = *(in_cmd->u.JSAlertDialog.fBind);
       f_in_cmd->u.JSAlertDialog.fMessage = String_NewCS(SLIM_T( TString_Lock(in_cmd->u.JSAlertDialog.fMessage)));
       TString_Unlock(in_cmd->u.JSAlertDialog.fMessage);
    }
    else
    {
      ret = slim_false;
      NetfrontMemory_Free(f_in_cmd);
      f_in_cmd = NULL;
    }
  }
  else
  {
     ret = slim_false;
  }
  return ret;
}

void NetfrontAlertBoxSetHighilightButtonType(BUTTON_TYPE type)
{
   f_button_type = type;
}


STATUS NetfrontKeyHandlerAlertBox(ULONG event)
{
   STATUS status = STATUS_CONTINUE;
   switch(event)
   {
     case EV_IR_KEY_SELECT:
		{	
          status = OK;
          NF_ENGINE_API_Front_reply(f_self, f_in_cmd,NULL);
				ALERTBOX_Finalize();
		}
   }

   return status;
}

STATUS ALERTBOX_Finalize(void)
{	
	if (f_in_cmd)
	{	
		if (f_in_cmd->u.JSAlertDialog.fBind)
		{	
			NetfrontMemory_Free(f_in_cmd->u.JSAlertDialog.fBind);
			f_in_cmd->u.JSAlertDialog.fBind = NULL;
		}
		NetfrontMemory_Free(f_in_cmd);
	}	
	NetfrontDestoryDialogBoxCanvas();
	f_in_cmd   = NULL;
	f_self     = NULL;
	return OK;
}
#endif /*end of ENABLE_DIALOG_BOX*/


