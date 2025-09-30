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


static TBrowserCommand* f_in_cmd   = NULL;
static slim_char *f_inputBuffer    = NULL;
static slim_int  f_inputBufferLen  = 0;
static slim_bool f_key_pad         = slim_false;
static NF_ENGINE_DATA_TYPE_EFront f_self = NULL;
static BUTTON_TYPE f_button_type = BUTTON_TYPE_NONE;
static void ChangeFocus(BUTTON_TYPE button_type);

slim_bool promptBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self)
{
  slim_bool ret = slim_true;
  slim_char *value = NULL;
  f_self = self;
  f_in_cmd = NetfrontMemory_Malloc(sizeof(TBrowserCommand));
  if(f_in_cmd)
  {
    memset(f_in_cmd,0,sizeof(TBrowserCommand)) ;
    f_in_cmd->fCommandID = in_cmd->fCommandID;
    f_in_cmd->u.JSPromptDialog.fBind = (TDOMBind *)NetfrontMemory_Malloc(sizeof(TDOMBind));
    if(f_in_cmd->u.JSPromptDialog.fBind)
    {
       *(f_in_cmd->u.JSPromptDialog.fBind) = *(in_cmd->u.JSPromptDialog.fBind);
       value = TString_Lock(in_cmd->u.JSPromptDialog.fValue);
       if(value)
       {
         f_inputBufferLen = strlen(value);
         f_inputBuffer = (slim_char *) NetfrontMemory_Malloc((f_inputBufferLen +1)* sizeof(slim_char));
         if(f_inputBuffer)
         {
           memcpy(f_inputBuffer,value,f_inputBufferLen);
           *(f_inputBuffer + f_inputBufferLen) = '\0';

         }

       }
       TString_Unlock(in_cmd->u.JSPromptDialog.fValue);
       f_in_cmd->u.JSPromptDialog.fMessage = String_NewCS(SLIM_T( TString_Lock(in_cmd->u.JSPromptDialog.fMessage)));
       TString_Unlock(in_cmd->u.JSPromptDialog.fMessage) ;
       f_in_cmd->u.JSPromptDialog.fValue = String_NewCS(SLIM_T(TString_Lock(in_cmd->u.JSPromptDialog.fValue)));
       TString_Unlock(in_cmd->u.JSPromptDialog.fValue);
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


void NetfrontPromptBoxSetHighilightButtonType(BUTTON_TYPE type)
{
   f_button_type = type;
}



STATUS NetfrontKeyHandlerPromptBox(ULONG event)
{

    STATUS status = STATUS_CONTINUE;
    if(f_key_pad )
    {
      status = NetfrontKeyInput_Handler(event, NULL);
    }
    else
    {
        switch(event)
        {
        case EV_IR_KEY_SELECT:
            status = OK;
            if(f_button_type == BUTTON_TYPE_OK || f_button_type == BUTTON_TYPE_CANCEL)
            {
                TBrowserReply  *in_reply = NULL;
                in_reply = (TBrowserReply *) NetfrontMemory_Malloc(sizeof(TBrowserReply));
                memset(in_reply,0,sizeof(TBrowserReply));
                NetfrontSetKeyPadOnOff(slim_false);
                if(f_button_type == BUTTON_TYPE_OK)
                {
                  in_reply->uJSPromptDialog.fConfirmed = slim_true;
                  in_reply->uJSPromptDialog.fValue =  (slim_char *) NetfrontMemory_Malloc((f_inputBufferLen +1) * sizeof(slim_char));
                  if(in_reply->uJSPromptDialog.fValue)
                  {
                     in_reply->uJSPromptDialog.fValue[f_inputBufferLen] = '\0';
                     memcpy(in_reply->uJSPromptDialog.fValue,f_inputBuffer,f_inputBufferLen);
                  }
                }
                else
                {
                  in_reply->uJSPromptDialog.fConfirmed = slim_false;
                }

                NF_ENGINE_API_Front_reply(f_self, f_in_cmd,in_reply);

				PROMPTBOX_Finalize();
            }
            else if(f_button_type == BUTTON_TYPE_INPUT)
            {
                NetfrontSetDialogBoxInput(TRUE);
                Handle_Netfront_key_input(TRUE, FALSE,f_inputBuffer, f_inputBufferLen);
                NetfrontSetKeyPadOnOff(slim_true);
            }
            break;
        case EV_IR_KEY_DOWN:
            status = OK;
            if(f_button_type == BUTTON_TYPE_INPUT)
            {
                ChangeFocus(BUTTON_TYPE_OK);
            }
            else if(f_button_type == BUTTON_TYPE_OK || f_button_type == BUTTON_TYPE_CANCEL)
            {
                ChangeFocus(BUTTON_TYPE_INPUT);
            }
            break;
        case EV_IR_KEY_LEFT:
            status = OK;
            if(f_button_type == BUTTON_TYPE_OK)
            {
               ChangeFocus(BUTTON_TYPE_CANCEL);
            }
            else
            {
                ChangeFocus(BUTTON_TYPE_OK);
            }
            break;
        case EV_IR_KEY_RIGHT:
            status = OK;
            if(f_button_type == BUTTON_TYPE_OK)
            {
               ChangeFocus(BUTTON_TYPE_CANCEL);
            }
            else
            {
                ChangeFocus(BUTTON_TYPE_OK);
            }
            break;
        case EV_IR_KEY_UP:
            status = OK;
            if(f_button_type == BUTTON_TYPE_OK || f_button_type == BUTTON_TYPE_CANCEL)
            {
                ChangeFocus(BUTTON_TYPE_INPUT);
            }
            else if(f_button_type == BUTTON_TYPE_INPUT)
            {
               ChangeFocus(BUTTON_TYPE_OK);
                /*NetfrontHighilightButton(BUTTON_TYPE_OK);
                f_button_type = BUTTON_TYPE_OK;
                NetfrontDialogBoxSetHighilightButtonType(f_button_type);*/
            }
            break;
        }
    }

    return status;
}



void NetfrontSetKeyPadOnOff(slim_bool onOff)
{
   f_key_pad = onOff;
}

void getPromptBoxBuffer(slim_char **buf, slim_int *len)
{

  *buf = f_inputBuffer;
  *len = f_inputBufferLen;
}



void DialogBoxCompleteTextCompleteTextEditor(slim_char *buffer,slim_int len)
{
  DavinciCanvas *canvas = NULL;

   NetfrontSetKeyPadOnOff(slim_false);
   if(len >0)
   {
      if(f_inputBuffer)
      {
        NetfrontMemory_Free(f_inputBuffer);
        f_inputBuffer    = NULL;
        f_inputBufferLen = 0;
      }
      f_inputBuffer = (slim_char *) NetfrontMemory_Malloc((len + 1)*sizeof(slim_char));
      if(f_inputBuffer)
      {
        memcpy(f_inputBuffer,buffer,len);
        f_inputBuffer[len] = '\0';
        f_inputBufferLen = len;
      }

      NetfrontCreatePromptInputTextBox(&canvas,slim_true);
      NetfrontDrawInputBox(canvas);
      APIDavinci_DestroyCanvas(&canvas);
      canvas = NULL;

   }
}
static void ChangeFocus(BUTTON_TYPE button_type)
{
    NetfrontHighilightButton(button_type);
    f_button_type = button_type;
    NetfrontDialogBoxSetHighilightButtonType(button_type);
}

STATUS PROMPTBOX_Finalize(void)
{
 	NetfrontSetKeyPadOnOff(slim_false);
    if(f_inputBuffer)
    {
      NetfrontMemory_Free(f_inputBuffer);
      f_inputBuffer =NULL;
      f_inputBufferLen = 0;
    }
	
	if (f_in_cmd)
	{	
		if (f_in_cmd->u.JSPromptDialog.fBind)
		{	
			NetfrontMemory_Free(f_in_cmd->u.JSPromptDialog.fBind);
			f_in_cmd->u.JSPromptDialog.fBind = NULL;
		}
		
		NetfrontMemory_Free(f_in_cmd);
		f_in_cmd = NULL;
	}
	
	NetfrontDestoryDialogBoxCanvas();	
	f_self = NULL;
    f_button_type = BUTTON_TYPE_NONE;
	return	OK;
}
#endif /*end of ENABLE_DIALOG_BOX*/



