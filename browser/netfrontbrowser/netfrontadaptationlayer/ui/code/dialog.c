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
#include "dialogUI.h"
#include "netfrontmemory.h"

#ifdef ENABLE_DIALOG_BOX


#define MAX_NO_OF_LINE   3

/*change the postion of dialog box*/
#define DIALOG_BOX_X_COR             100
#define DIALOG_BOX_Y_COR             100

/*postion of buttons in dialog box*/
#define OK_BUTTON_X_COR       150
#define CANCEL_BUTTON_X_COR   50
#define BUTTON_Y_COR          7
#define TEXT_X_COR            15
#define TEXT_Y_COR            1

#define BUTTON_Y_COR_FROM_BOTTOM 35
#define INPUT_Y_COR_FROM_BOTTOM  70

/*position of text in input box/rectangle */
#define INPUT_BOX_TEXT_X_COR  0
#define INPUT_BOX_TEXT_Y_COR  90

#define NUMBER_OF_CHAR_IN_A_LINE     40
#define NF_SYSTEM_FONT_SIZE_DEFAULT  18


static DavinciCanvas *f_onCanvas = NULL;
static DavinciFont *f_SystemFont = NULL;
static DavinciCanvas *f_canvas   = NULL;

static int f_msg_line            = 0;
static int f_dialog_box_width    = 0;
static int f_dialog_box_height   = 0;

static DIALOG_BOX_TYPE f_DilogBoxType = DIALOG_BOX_NONE;
static BUTTON_TYPE f_button_type      = BUTTON_TYPE_NONE;


static void createInputTextBox(DavinciCanvas **canvas, slim_bool highilight)
{
    slim_char *buf = NULL;
    slim_int len =0;


    STATUS status = ERROR;
    status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", (highilight)? NetfrontGetDialogBoxInputHighlight():NetfrontGetDialogBoxInputNonHighlight(),(highilight)?DIALOG_BOX_INPUT_HIGHLIGHT_SIZE:DIALOG_BOX_INPUT_NONHIGHLIGHT_SIZE, canvas);
    getPromptBoxBuffer(&buf,&len);
    if(len >0)
    {
        APIDavinci_SetFont(*canvas, f_SystemFont);
        APIDavinci_DrawText(*canvas, buf, TEXT_X_COR ,TEXT_Y_COR );
    }
    buf = NULL;

}


static void createOKButton(DavinciCanvas **canvas,slim_bool hOK)
{


    APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",hOK ? NetfrontGetDialogBoxOkButtonHighlight(): NetfrontGetDialogBoxOkButtonNonHighlight(),hOK ? DIALOG_BOX_OK_BUTTON_HIGHLIGHT_SIZE : DIALOG_BOX_OK_BUTTON_NONHIGHLIGHT_SIZE  , canvas);
}

static void createCancelButton(DavinciCanvas **canvas,slim_bool hCancel)
{
    APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",hCancel ? NetfrontGetDialogBoxCancelButtonHighlight():NetfrontGetDialogBoxCancelButtonNonHighlight() ,hCancel? DIALOG_BOX_CANCEL_BUTTON_HIGHLIGHT_SIZE:DIALOG_BOX_CANCEL_BUTTON_NONHGHILIGHT_SIZE, canvas);
}


void NetfrontCreatePromptInputTextBox(DavinciCanvas **canvas, slim_bool highilight)
{
    createInputTextBox(canvas, highilight);
}


static void NetfrontSetDialogBoxButton(DIALOG_BOX_TYPE in_boxType,DavinciCanvas **canvas, slim_bool hCancel, slim_bool hOK)
{
   DavinciCanvas *buttonCanvas = NULL;
   if(in_boxType == DIALOG_BOX_PROMPT || in_boxType == DIALOG_BOX_CONFIRM)
   {
     ULONG  width=0,height=0;
     createOKButton(&buttonCanvas,hOK);
     APIDavinci_GetRealCanvasDimensions(buttonCanvas, &width, &height);
     APIDavinci_Blit( *canvas, OK_BUTTON_X_COR ,
                BUTTON_Y_COR ,
                OK_BUTTON_X_COR + width ,
                BUTTON_Y_COR +  height,
                buttonCanvas, 0,
                0,
                width,
                height,
                0,
                0);
     APIDavinci_DestroyCanvas(&buttonCanvas);
     buttonCanvas =NULL;

     createCancelButton(&buttonCanvas,hCancel);
     APIDavinci_GetRealCanvasDimensions(buttonCanvas, &width, &height);
     APIDavinci_Blit( *canvas, CANCEL_BUTTON_X_COR ,
                BUTTON_Y_COR ,
                CANCEL_BUTTON_X_COR + width ,
                BUTTON_Y_COR +  height,
                buttonCanvas, 0,
                0,
                width,
                height,
                0,
                0);
     APIDavinci_DestroyCanvas(&buttonCanvas);
     buttonCanvas =NULL;
     if(in_boxType == DIALOG_BOX_PROMPT)
     {
       f_button_type = BUTTON_TYPE_INPUT;
     }
     else
     {
       f_button_type = BUTTON_TYPE_OK;
     }
   }
   else if(in_boxType == DIALOG_BOX_ALERT)
   {
      ULONG width=0,height=0;
      createOKButton(&buttonCanvas,slim_true);
      APIDavinci_GetRealCanvasDimensions(buttonCanvas, &width, &height);
      APIDavinci_Blit( *canvas, OK_BUTTON_X_COR ,
                BUTTON_Y_COR ,
                OK_BUTTON_X_COR + width ,
                BUTTON_Y_COR +  height,
                buttonCanvas, 0,
                0,
                width,
                height,
                0,
                0);
      APIDavinci_DestroyCanvas(&buttonCanvas);
      buttonCanvas =NULL;
   }
}



static void setSystemFont(void)
{
    STATUS status = ERROR;
    UBYTE pointSize;
    UBYTE charSet;
    UBYTE *fontFaceName;

    if(f_SystemFont == NULL)
    {
        status = APPMGRGetFontDetails(0,&pointSize, &charSet, &fontFaceName);
        if(status == OK)
        {
            status = APIDavinci_CreateFont(fontFaceName, (pointSize <= 0 ? NF_SYSTEM_FONT_SIZE_DEFAULT : pointSize), &f_SystemFont);
            if(status != OK)
            {
                f_SystemFont = NULL;
            }

        }
    }

    return ;
}

static void createDialogBoxLogo(DavinciCanvas **canvas, UBYTE* img, int len)
{
  DavinciCanvas *logoCanvas = NULL;
  ULONG width=0,height=0;
  APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",img,len, &logoCanvas);
  APIDavinci_GetRealCanvasDimensions(logoCanvas, &width, &height);
  APIDavinci_Blit( *canvas, 0 ,
                0 ,
                 width ,
                 height,
                logoCanvas, 0,
                0,
                width,
                height,
                0,
                0);
}
static slim_bool NetfrontCreateDialogBox(DIALOG_BOX_TYPE in_boxType, const char *in_msg)
{
  slim_bool ret = slim_true;
  DavinciCanvas **canvas = NULL;
  int noOfcanvas =0;
  int msg_len = 0;
  if(in_msg)
  {
    msg_len   = strlen(in_msg);
    setSystemFont();
  }
  f_msg_line = (((msg_len/NUMBER_OF_CHAR_IN_A_LINE) + 1) < MAX_NO_OF_LINE)? ((msg_len/NUMBER_OF_CHAR_IN_A_LINE) + 1): MAX_NO_OF_LINE;


  noOfcanvas = 3;
  canvas = (DavinciCanvas **) NetfrontMemory_Malloc(noOfcanvas*sizeof(DavinciCanvas *));
  if(canvas)
  {
      STATUS status = OK;
      /*create top of dialog box*/
      status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", NetfrontGetDialogHeader(), DIALOG_BOX_HEADER_SIZE, &(canvas[0]));
      if(status == OK)
      {/*create the text of Dialog box*/
            status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", NetfrontGetDialogBoxTextArea(),DIALOG_BOX_TEXT_AREA_SIZE, &(canvas[1]));
            if(status ==OK)
            {
                int i=0;
                APIDavinci_SetFont(canvas[1], f_SystemFont);
                for(i=0;i<f_msg_line;i++)
                {

                    if(f_SystemFont)
                    {
                        int j = 0, height=25;
                        char buf[NUMBER_OF_CHAR_IN_A_LINE +1];

                        for(j =0;j<NUMBER_OF_CHAR_IN_A_LINE && j<(msg_len - i*NUMBER_OF_CHAR_IN_A_LINE );j++)
                        {
                            buf[j] = in_msg[j+i*NUMBER_OF_CHAR_IN_A_LINE ];
                        }
                        buf[j] = '\0';
                        APIDavinci_DrawText(canvas[1], buf, TEXT_X_COR,TEXT_Y_COR*((i== 0)?1:i*height));
                    }
                }
                status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", NetfrontGetDialogFooter(),DIALOG_BOX_FOOTER_SIZE, &(canvas[2]));
                if(status !=OK)
                {
                   APIDavinci_DestroyCanvas(&(canvas[0]));
                   APIDavinci_DestroyCanvas(&(canvas[1]));
                   NetfrontMemory_Free(canvas);
                }

            }
            else
            {
              APIDavinci_DestroyCanvas(&(canvas[0]));
              NetfrontMemory_Free(canvas);
            }
            if(status == OK)
            {
                ULONG width =0,h_top =0,h_mid =0,h_footer=0,total,i;
                if(in_boxType == DIALOG_BOX_PROMPT)
                {
                    ULONG height =0;
                    DavinciCanvas *dcanvas = NULL;
                    NetfrontCreatePromptInputTextBox(&dcanvas,slim_true);
                    APIDavinci_GetRealCanvasDimensions(dcanvas, &width, &height);

                    APIDavinci_Blit( canvas[1], INPUT_BOX_TEXT_X_COR ,
                                    INPUT_BOX_TEXT_Y_COR ,
                                    INPUT_BOX_TEXT_X_COR + width ,
                                    INPUT_BOX_TEXT_Y_COR +  height,
                                    dcanvas, 0,
                                    0,
                                    width,
                                    height,
                                    0,
                                    0);
                    APIDavinci_DestroyCanvas(&dcanvas);
                    NetfrontSetDialogBoxButton(in_boxType,&canvas[2],slim_false,slim_false);
                }

                if(in_boxType == DIALOG_BOX_CONFIRM)
                {
                    createDialogBoxLogo(&canvas[0],NetfrontGetConfirmBoxSymbol(),CONFIRM_BOX_SYMBOL_SIZE);
                    NetfrontSetDialogBoxButton(in_boxType,&canvas[2],slim_false,slim_true);
                }
                else if(in_boxType == DIALOG_BOX_ALERT)
                {
                    createDialogBoxLogo(&canvas[0],NetfrontGetAlertBoxSymbol(),ALERT_SYMBOL_SIZE);
                    NetfrontSetDialogBoxButton(in_boxType,&canvas[2],slim_false,slim_true);
                }
                /*calculating the width & height of dialog box*/
                /*calculating the height of top portion of dialog box*/
                APIDavinci_GetRealCanvasDimensions(canvas[0], &width, &h_top);
                f_dialog_box_width    = width;

                /*calculating the height of text portion of dialog box*/
                APIDavinci_GetRealCanvasDimensions(canvas[1], &width, &h_mid);

                /*calculating the height of footer of dialog box*/
                APIDavinci_GetRealCanvasDimensions(canvas[2], &width, &h_footer);

                f_dialog_box_height = h_top + h_mid + h_footer;
                total = 3;
                /* blit to onscreen canvas*/
#ifdef FEATURE_OVERLAY_APP	
				if (Netfront_IsOverlayApp() == TRUE)
				{
					status  = APIDavinci_CreateCanvas( "VIRTUAL_ONSCREEN", 0, 0, f_dialog_box_width + DIALOG_BOX_X_COR , f_dialog_box_height +DIALOG_BOX_Y_COR +5, &f_onCanvas);
				}       
				else
#endif /* FEATURE_OVERLAY_APP */ 
				{
	                status  = APIDavinci_CreateCanvas( "VISIBLE_SCREEN", 0, 0, f_dialog_box_width + DIALOG_BOX_X_COR , f_dialog_box_height +DIALOG_BOX_Y_COR +5, &f_onCanvas);
				}

                NetfrontSwapBetweenOnscreenAndDynamicCanvas(DIALOG_BOX_X_COR,DIALOG_BOX_Y_COR,f_dialog_box_width + DIALOG_BOX_X_COR,f_dialog_box_height +DIALOG_BOX_Y_COR +5,TRUE,&f_canvas);
                for(i=0;i<total;i++)
                {
                    status = APIDavinci_Blit( f_onCanvas, DIALOG_BOX_X_COR ,
                                             DIALOG_BOX_Y_COR + ((i==0)?  0 :( (i==1) ? h_top:h_top + h_mid)),
                                             DIALOG_BOX_X_COR + f_dialog_box_width,
                                             DIALOG_BOX_Y_COR + ((i==0)? h_top :( h_top + ( (i==1? h_mid:h_mid + h_footer)))),
                                             canvas[i], 0,0,
                                             f_dialog_box_width,((i==0) ?  h_top : (i==1? h_mid: h_footer)),
                                             0,
                                             0);
                }


                for(i=0;i<total;i++)
                {
                    APIDavinci_DestroyCanvas(&canvas[i]);
                }
                NetfrontMemory_Free(canvas);
            }

      }
      else
      {
        ret = slim_false;
        NetfrontMemory_Free(canvas);
      }

  }
  else
  {
    ret = slim_false;
  }
  return ret;
}





slim_bool NetfrontDisplayDialogBox(DIALOG_BOX_TYPE in_boxType,
                              const char *in_msg,NF_ENGINE_DATA_TYPE_EFront self,
                              TBrowserCommand* in_cmd,
                              TBrowserReply* in_reply)
{

   slim_bool ret  = slim_false;
   f_DilogBoxType = in_boxType;


   if(in_boxType == DIALOG_BOX_PROMPT)
   {
     ret = promptBoxAllocateMemoryForCommand(in_cmd,self);
     NetfrontPromptBoxSetHighilightButtonType(BUTTON_TYPE_INPUT);

   }
   else if(in_boxType == DIALOG_BOX_ALERT)
   {
      ret = alertBoxAllocateMemoryForCommand(in_cmd,self);
      NetfrontAlertBoxSetHighilightButtonType(BUTTON_TYPE_OK);
   }
   else if(in_boxType == DIALOG_BOX_CONFIRM)
   {
      ret = confirmBoxAllocateMemoryForCommand(in_cmd,self);
      NetfrontConfirmBoxSetHighilightButtonType(BUTTON_TYPE_OK);

   }
   if(ret)
   {

      NetfrontCreateDialogBox(in_boxType,in_msg);

   }
   else
   {
     f_DilogBoxType = DIALOG_BOX_NONE;
   }
   return ret;
}



void NetfrontHighilightButton(BUTTON_TYPE type)
{

  DavinciCanvas *canvas = NULL;

  if(BUTTON_TYPE_OK == type)
  {

     createOKButton(&canvas,slim_true);
     NetfrontDrawOkButton(canvas);
     APIDavinci_DestroyCanvas(&canvas);
     if(f_button_type == BUTTON_TYPE_INPUT)
     {
       NetfrontCreatePromptInputTextBox(&canvas,slim_false);
       NetfrontDrawInputBox(canvas);
       APIDavinci_DestroyCanvas(&canvas);
       canvas = NULL;
     }
     else if(f_button_type == BUTTON_TYPE_CANCEL)
     {

       createCancelButton(&canvas,slim_false);
       NetfrontDrawCancelButton(canvas);
       APIDavinci_DestroyCanvas(&canvas);
     }
  }
  else if(BUTTON_TYPE_INPUT == type)
  {
      NetfrontCreatePromptInputTextBox(&canvas,slim_true);
      NetfrontDrawInputBox(canvas);
      APIDavinci_DestroyCanvas(&canvas);
      canvas = NULL;
     if(f_button_type == BUTTON_TYPE_OK)
     {
       createOKButton(&canvas,slim_false);
       NetfrontDrawOkButton(canvas);
       APIDavinci_DestroyCanvas(&canvas);
       canvas = NULL;
     }
     else if(f_button_type == BUTTON_TYPE_CANCEL)
     {
        createCancelButton(&canvas,slim_false);
        NetfrontDrawCancelButton(canvas);
        APIDavinci_DestroyCanvas(&canvas);
        canvas = NULL;
     }
  }
  else if(BUTTON_TYPE_CANCEL == type)
  {

     createCancelButton(&canvas,slim_true);
     NetfrontDrawCancelButton(canvas);
     APIDavinci_DestroyCanvas(&canvas);
     canvas = NULL;
     if(f_button_type == BUTTON_TYPE_OK)
     {
       createOKButton(&canvas,slim_false);
       NetfrontDrawOkButton(canvas);
       APIDavinci_DestroyCanvas(&canvas);
       canvas = NULL;
     }
     else if(f_button_type == BUTTON_TYPE_INPUT)
     {

       NetfrontCreatePromptInputTextBox(&canvas,slim_false);
       NetfrontDrawInputBox(canvas);
       APIDavinci_DestroyCanvas(&canvas);
       canvas = NULL;
     }
  }
}

BOOLEAN NetfrontDialog_IsInDialogBoxMode(void)
{
    BOOLEAN mode = FALSE;
    if (f_DilogBoxType != DIALOG_BOX_NONE)
    {
        mode = TRUE;
    }
    return mode;
}


STATUS NetfrontKeyInputDialogueBox(ULONG event, void *payload)
{
    STATUS status = STATUS_CONTINUE;
    if(f_DilogBoxType != DIALOG_BOX_NONE)
    {
        if(f_DilogBoxType == DIALOG_BOX_PROMPT)
        {
            status = NetfrontKeyHandlerPromptBox(event);
        }
        else if(f_DilogBoxType == DIALOG_BOX_ALERT)
        {
           status = NetfrontKeyHandlerAlertBox(event);
        }
        else if(f_DilogBoxType == DIALOG_BOX_CONFIRM)
        {
           status = NetfrontKeyHandleConfirmBox(event);
        }
    }

    return status;
}

STATUS DIALOG_Finalize(void)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    if(f_DilogBoxType != DIALOG_BOX_NONE)
    {
        if(f_DilogBoxType == DIALOG_BOX_PROMPT)
        {
            status = PROMPTBOX_Finalize();
        }
        else if(f_DilogBoxType == DIALOG_BOX_ALERT)
        {
           status = ALERTBOX_Finalize();
        }
        else if(f_DilogBoxType == DIALOG_BOX_CONFIRM)
        {
           status = CONFIRMBOX_Finalize();
        }
    }
    return status;
}

void NetfrontDestoryDialogBoxCanvas(void)
{
   NetfrontSwapBetweenOnscreenAndDynamicCanvas(DIALOG_BOX_X_COR,DIALOG_BOX_Y_COR,f_dialog_box_width + DIALOG_BOX_X_COR,f_dialog_box_height +DIALOG_BOX_Y_COR +5,FALSE,&f_canvas);
   APIDavinci_DestroyCanvas(&f_onCanvas);

   f_DilogBoxType = DIALOG_BOX_NONE;
   f_onCanvas     = NULL;
   f_canvas       = NULL;
   f_button_type  = BUTTON_TYPE_NONE;


}

void NetfrontDialogBoxSetHighilightButtonType(BUTTON_TYPE type)
{
   f_button_type = type;
}

void NetfrontDrawInputBox(DavinciCanvas *canvas)
{
  ULONG width =0,height =0;
      APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
      APIDavinci_Blit( f_onCanvas, DIALOG_BOX_X_COR ,
                     DIALOG_BOX_Y_COR + f_dialog_box_height - INPUT_Y_COR_FROM_BOTTOM ,
                     DIALOG_BOX_X_COR + width ,
                     DIALOG_BOX_Y_COR + f_dialog_box_height - INPUT_Y_COR_FROM_BOTTOM + height,
                     canvas, 0,0,
                     width, height,
                     0,
                     0);
      NetfrontSetDialogBoxInput(FALSE);

}



void NetfrontDrawOkButton(DavinciCanvas *canvas)
{
  ULONG width =0,height =0;
       APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
       APIDavinci_Blit( f_onCanvas, DIALOG_BOX_X_COR  + OK_BUTTON_X_COR,
                     DIALOG_BOX_Y_COR + f_dialog_box_height - BUTTON_Y_COR_FROM_BOTTOM ,
                     DIALOG_BOX_X_COR + + OK_BUTTON_X_COR + width ,
                     DIALOG_BOX_Y_COR + f_dialog_box_height - BUTTON_Y_COR_FROM_BOTTOM + height,
                     canvas, 0,0,
                     width, height,
                     0,
                     0);


}

void NetfrontDrawCancelButton(DavinciCanvas *canvas)
{
    ULONG width =0,height =0;

        APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
        APIDavinci_Blit( f_onCanvas, DIALOG_BOX_X_COR + CANCEL_BUTTON_X_COR ,
            DIALOG_BOX_Y_COR + f_dialog_box_height - BUTTON_Y_COR_FROM_BOTTOM ,
            DIALOG_BOX_X_COR + CANCEL_BUTTON_X_COR + width ,
            DIALOG_BOX_Y_COR + f_dialog_box_height - BUTTON_Y_COR_FROM_BOTTOM + height,
            canvas, 0,0,
            width, height,
            0,
            0);
}

#endif /*ENABLE_DIALOG_BOX*/

