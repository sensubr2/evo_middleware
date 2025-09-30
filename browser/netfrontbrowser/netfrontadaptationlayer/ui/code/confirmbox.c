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



static NF_ENGINE_DATA_TYPE_EFront f_self            = NULL;
static TBrowserCommand *f_in_cmd  = NULL ;
static BUTTON_TYPE f_button_type  = BUTTON_TYPE_NONE;


STATUS NetfrontKeyHandleConfirmBox(ULONG event)
{
   STATUS status = STATUS_CONTINUE;
   switch(event)
   {
      case EV_IR_KEY_LEFT:
           if(f_button_type == BUTTON_TYPE_OK)
           {
               f_button_type = BUTTON_TYPE_CANCEL;

           }
           else if(f_button_type == BUTTON_TYPE_CANCEL)
           {
               f_button_type = BUTTON_TYPE_OK;
           }
           NetfrontHighilightButton(f_button_type);
           NetfrontDialogBoxSetHighilightButtonType(f_button_type);
           status = OK;
           break;
      case EV_IR_KEY_RIGHT:
          if(f_button_type == BUTTON_TYPE_OK)
           {
               f_button_type = BUTTON_TYPE_CANCEL;

           }
           else if(f_button_type == BUTTON_TYPE_CANCEL)
           {
               f_button_type = BUTTON_TYPE_OK;
           }
           NetfrontHighilightButton(f_button_type);
           NetfrontDialogBoxSetHighilightButtonType(f_button_type);
           status = OK;
           break;
     case EV_IR_KEY_SELECT:
         {
             TBrowserReply  *reply = NULL;
             reply = (TBrowserReply *)NetfrontMemory_Malloc(sizeof(TBrowserReply));
             if(reply)
             {
                 if(f_button_type == BUTTON_TYPE_CANCEL)
                 {
                     reply->uJSConfirmDialog.fConfirmed = slim_false;
                 }
                 else
                 {
                     reply->uJSConfirmDialog.fConfirmed = slim_true;
                 }

                 NF_ENGINE_API_Front_reply(f_self, f_in_cmd,reply);

			CONFIRMBOX_Finalize();
             }
             else
             {
                 /*Error No memory*/
             }
         }
		 break;
   }

   return status;
}




slim_bool confirmBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self)
{
  slim_bool ret = slim_true;
  slim_char *tmpbuf = NULL;
  f_self = self;
  f_in_cmd = NetfrontMemory_Malloc(sizeof(TBrowserCommand));
  if(f_in_cmd)
  {
    memset(f_in_cmd,0,sizeof(TBrowserCommand)) ;
    f_in_cmd->fCommandID = in_cmd->fCommandID;
    f_in_cmd->u.JSConfirmDialog.fBind = (TDOMBind *)NetfrontMemory_Malloc(sizeof(TDOMBind));
    if(f_in_cmd->u.JSConfirmDialog.fBind)
    {
       *(f_in_cmd->u.JSConfirmDialog.fBind) = *(in_cmd->u.JSConfirmDialog.fBind);

       tmpbuf = TString_Lock(in_cmd->u.JSConfirmDialog.fMessage);
       if(tmpbuf)
        f_in_cmd->u.JSConfirmDialog.fMessage = String_NewCS(SLIM_T(tmpbuf));
       TString_Unlock(in_cmd->u.JSConfirmDialog.fMessage);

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


void NetfrontConfirmBoxSetHighilightButtonType(BUTTON_TYPE type)
{
   f_button_type = type;
}

STATUS	CONFIRMBOX_Finalize(void)
{
	f_self = NULL;
	if (f_in_cmd)
	{	
		if (f_in_cmd->u.JSConfirmDialog.fBind)
	{	
		NetfrontMemory_Free(f_in_cmd->u.JSConfirmDialog.fBind);
		f_in_cmd->u.JSConfirmDialog.fBind = NULL;
	}	

	 NetfrontMemory_Free(f_in_cmd);
	}	 
	NetfrontDestoryDialogBoxCanvas();	
	f_in_cmd = NULL;
	f_button_type  = BUTTON_TYPE_NONE;		 
	return OK;
}
#endif /*endof  ENABLE_DIALOG_BOX*/

