#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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
#include "apirtc.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfrontkey.h"
#include "netfunctdec.h"
#include "dialogUI.h"
#include "netfrontdialog.h"
#include "netfrontui.h"

/*Text editor used for keypad*/
typedef struct _NFAPP_TextEditor
{
    slim_bool   is_editor_more;
    void*       in_arg;
}NFAPP_TextEditor;

NFAPP_TextEditor text_editor;

BOOLEAN KEYINPUT_SetTextEditorMode(BOOLEAN editorstatus)
{
	BOOLEAN status = text_editor.is_editor_more;
	text_editor.is_editor_more	=	editorstatus;
	/*return the previous status*/
    return status;
}

BOOLEAN KEYINPUT_IsInTextEditorMode(void)
{
    return text_editor.is_editor_more;
}

void* KEYINPUT_GetTextEditorArg(void)
{
    return text_editor.in_arg;
}

void KEYINPUT_SetTextEditorArg(void* in_arg)
{
    text_editor.in_arg = in_arg;
}

#ifdef ENABLE_VIRTUAL_KEYPAD

#define MSG_BUFFER_LENGHT            256
#define NF_SYSTEM_FONT_SIZE_DEFAULT  18
#define KEY_PAD_X_COR 75
#define KEY_PAD_Y_COR 75

#define KEY_PAD_ENTER_KEY_X_COR      KEY_PAD_X_COR + 20
#define KEY_PAD_ENTER_KEY_Y_COR      KEY_PAD_Y_COR + 138

#define KEY_PAD_CANCEL_KEY_X_COR     KEY_PAD_X_COR + 120
#define KEY_PAD_CANCEL_KEY_Y_COR     KEY_PAD_ENTER_KEY_Y_COR

#define KEY_PAD_CAPS_ON_KEY_X_COR    KEY_PAD_X_COR + 230
#define KEY_PAD_CAPS_ON_KEY_Y_COR    KEY_PAD_ENTER_KEY_Y_COR

#define ALFA_NUM_KEY_X_COR_INITIAL   11
#define ALFA_NUM_KEY_Y_COR_INITIAL   44

#define ALFA_NUM_KEY_WIDTH  26
#define ALFA_NUM_KEY_HEIGHT 19

#define ALFA_NUM_KEY_DIFF_HORIZANTAL 4
#define ALFA_NUM_KEY_DIFF_VERTICAL   4

#define ALFA_NUM_KEY_MAX_ROW     5
#define ALFA_NUM_KEY_MAX_COLUMN 10


#define KEYPAD_TEXT_X_COR   6
#define KEYPAD_TEXT_Y_COR   5


#define KEYPAD_INPUT_AREA_X_COR   2
#define KEYPAD_INPUT_AREA_Y_COR   2
#define KEYPAD_INPUT_AREA_HEIGHT  33
#define KEYPAD_INPUT_AREA_WIDTH   275

#define KEYPAD_CAPS_ON_TEXT_X_COR  280
#define KEYPAD_CAPS_ON_TEXT_Y_COR  5
#define KEYPAD_CAPS_ON_TEXT_WIDTH  71
#define KEYPAD_CAPS_ON_TEXT_HEIGHT 51


#define  SMS_KEY_0_1_MAX_VALUE      7
#define  SMS_KEY_7_9_MAX_VALUE      5
#define  SMS_KEY_2_TO_6_8_MAX_VALUE 4

#define  NUMBER_OF_OSTICK  100

/*Key/button types*/
typedef enum
{
   SELECT,
   CANCEL,
   CAPS_ON,
   ALFA_NUMERIC
}KEY_TYPE;



/*BUFFER DEFINITION*/
static char f_bufferMsg_key_input[MSG_BUFFER_LENGHT];
static char f_bufferMsg_init[MSG_BUFFER_LENGHT];
static char f_bufferMsg_pwd[MSG_BUFFER_LENGHT];

/*FLAGS*/
static BOOLEAN f_pwd = FALSE;
static BOOLEAN f_dialogBox  = FALSE;
static BOOLEAN iscapson     = FALSE;

/*canvas*/
static DavinciCanvas *f_OnscreenCanvas  = NULL;
static DavinciCanvas *f_DynamicCanvas   = NULL;
static DavinciCanvas *f_dynamic_canvas_backup   = NULL;
static DavinciCanvas *f_InputAreaCanvas = NULL;
static DavinciCanvas *f_capsOnCanvas    = NULL;

static DavinciFont   *f_KeyboardFont   = NULL;

static ULONG f_CanvasWidth     = 0;
static ULONG f_CanvasHeight    = 0;
static ULONG f_buf_len = 0;
static ULONG f_initial_buf_len = 0;
static SHORT f_buf_draw_pos    = 0;

static slim_char f_key_value[4][10] = { {'Q','W','E','R','T','Y','U','I','O','P'},
{'A','S','D','F','G','H','J','K','L','@'},
{'Z','X','C','V','B','N','M',' ','.',0X08,},
{'1','2','3','4','5','6','7','8','9','0'}
};


static slim_char f_sms_key_7_9[2][5]={{'P','Q','R','S','7'},
{'W','X','Y','Z','9'}
};

static slim_char f_sms_key_0_1[2][7]={{'0',' ','!',';','_','(',')'},
{'1','@','.',',','-','&','#'}};

static slim_char f_sms_key[6][4]={{'A','B','C','2'},
{'D','E','F','3'},
{'G','H','I','4'},
{'J','K','L','5'},
{'M','N','O','6'},
{'T','U','V','8'}
};


/*key/button variables*/

static int f_current_row = ALFA_NUM_KEY_MAX_ROW - 1;
static int f_current_col = 0;
static KEY_TYPE f_keyType     = SELECT;


static UBYTE   f_timerId = 0;
static BOOLEAN f_isTimerExpired  =  FALSE;
static int     f_smsKeyArrValue  = -1;
static int     f_smsKeyArrIndex  = -1;
static BOOLEAN f_isKeyBoardOn    = FALSE;
static BOOLEAN f_dialogBoxInput = FALSE;


/*static functions*/
static STATUS DisplayKeyPad(void);
static STATUS setSystemFont(void);

static void   createInputAreaCanvas(void);
static void   setKeypadEnterButton(BOOLEAN highlight);
static void   setKeypadCapsOnButton(BOOLEAN highlight);
static void   setKeypadCancelButton(BOOLEAN highlight);
static void   doLeftRightKeyAction(BOOLEAN leftkey);
static void   doUpDownKeyAction(BOOLEAN upkey);
static void   doSelectKeyAction(void);
static void   createCapsOnScreenArea(void);
static void   drawCapsOnOffString(void);
static void   smsKeySetTimer(void);
static void   doCancelKeyAction(void);


static void Handle_key_0_and_1(void);
static void Handle_key_7_and_9(void);
static void Handle_key_2_to_6_and_8(void);
static void Handle_key_7_and_9(void);


static void   drawTextToKeyPadInputArea(UBYTE * ,int ,BOOLEAN );
static void   HighlightAlfaNumKey(int ,int ,int ,int );

static void   copyBetweenDynamicCanvasToOnScreen(int dx1,int dy1,int dx2,int dy2,int sx1,int sy1,int sx2,int sy2,BOOLEAN toOnScreen);

static void DestroyKeyInputCanvas(void);

STATUS Handle_Netfront_key_input(BOOLEAN isDialogBox, BOOLEAN pwd,char *in_buf, int in_len)
{
    STATUS status = ERROR;

    memset(f_bufferMsg_key_input, 0, MSG_BUFFER_LENGHT);
    memset(f_bufferMsg_init, 0, MSG_BUFFER_LENGHT);
    memset(f_bufferMsg_pwd, 0, MSG_BUFFER_LENGHT);

    f_pwd = pwd;
    f_dialogBox    = isDialogBox;

    f_buf_len      = 0;
    iscapson       = FALSE;
    f_buf_draw_pos = 0;
    f_keyType      = SELECT;
    f_current_col  = 0;
    f_current_row  = ALFA_NUM_KEY_MAX_ROW - 1;

    if ((0 < in_len) && (MSG_BUFFER_LENGHT > in_len))
    {
        memcpy(f_bufferMsg_init,in_buf,in_len);
        strcpy(f_bufferMsg_key_input,f_bufferMsg_init);

        f_initial_buf_len = f_buf_len = in_len;
    }

    status  = setSystemFont();
    status |= DisplayKeyPad();

    return status;
}


static STATUS DisplayKeyPad(void)
{
    STATUS status = ERROR;

    status  = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", NetfrontGetKeyboard(), KEYBOARD_SIZE, &f_DynamicCanvas);
    if(status == OK)
    {
        status = APIDavinci_GetRealCanvasDimensions(f_DynamicCanvas, &f_CanvasWidth, &f_CanvasHeight);
        NetfrontSwapBetweenOnscreenAndDynamicCanvas(0,0,KEY_PAD_X_COR + f_CanvasWidth,KEY_PAD_Y_COR + f_CanvasHeight, TRUE, &f_dynamic_canvas_backup);
#ifdef FEATURE_OVERLAY_APP
        if (Netfront_IsOverlayApp() == TRUE)
        {
            status |= APIDavinci_CreateCanvas("VIRTUAL_ONSCREEN", 0, 0, KEY_PAD_X_COR + f_CanvasWidth +1,KEY_PAD_Y_COR + f_CanvasHeight +1, &f_OnscreenCanvas);            
        }
        else
#endif /* FEATURE_OVERLAY_APP */               
        {
        status |= APIDavinci_CreateCanvas("VISIBLE_SCREEN", 0, 0, KEY_PAD_X_COR + f_CanvasWidth +1,KEY_PAD_Y_COR + f_CanvasHeight +1, &f_OnscreenCanvas);
        }
		
        if(status == OK)
        {

            status = APIDavinci_Blit( f_OnscreenCanvas, KEY_PAD_X_COR,
                            KEY_PAD_Y_COR,
                                    KEY_PAD_X_COR + f_CanvasWidth,
                                    KEY_PAD_Y_COR + f_CanvasHeight,
                                    f_DynamicCanvas, 0,
                            0,
                                    f_CanvasWidth,
                                    f_CanvasHeight,
                                    0,
                                    0);

           if(status == OK)
           {
                f_isKeyBoardOn = TRUE;
                setKeypadEnterButton(TRUE);
                setKeypadCancelButton(FALSE);
                setKeypadCapsOnButton(FALSE);

                APIDavinci_SetFont( f_OnscreenCanvas, f_KeyboardFont );
                APIDavinci_SetTextColorRGBA(f_OnscreenCanvas,0xFFFFFFFF );
                createInputAreaCanvas();
                createCapsOnScreenArea();
                drawCapsOnOffString();
                if(!f_pwd)
                {
                    drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);
                }
                else if(f_pwd)
    {
        memset(f_bufferMsg_pwd, '*', f_buf_len);
        f_bufferMsg_pwd[f_buf_len +1] = '\0';
                    drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
    }
           }

        }
        else
        {
            if(f_OnscreenCanvas != NULL)
            {
                APIDavinci_DestroyCanvas(&f_OnscreenCanvas);
            }
            if(f_KeyboardFont != NULL)
            {
               APIDavinci_DestroyFont(&f_KeyboardFont);
            }
            if(f_dynamic_canvas_backup != NULL)
            {
                APIDavinci_DestroyCanvas(&f_dynamic_canvas_backup);
            }
            f_OnscreenCanvas = NULL;
            f_KeyboardFont   = NULL;
            f_dynamic_canvas_backup = NULL;
        }
        APIDavinci_DestroyCanvas(&f_DynamicCanvas);
        f_DynamicCanvas = NULL;

    }

    return status;
}

static void createInputAreaCanvas(void)
{
   APIDavinci_CreateCanvas("DYNAMIC_MEMORY",0,0,KEYPAD_INPUT_AREA_WIDTH,KEYPAD_INPUT_AREA_HEIGHT,&f_InputAreaCanvas);
   APIDavinci_Blit( f_InputAreaCanvas, 0,
                    0,
                    KEYPAD_INPUT_AREA_WIDTH,
                    KEYPAD_INPUT_AREA_HEIGHT,
                    f_OnscreenCanvas, KEYPAD_INPUT_AREA_X_COR + KEY_PAD_X_COR ,
                    KEYPAD_INPUT_AREA_Y_COR + KEY_PAD_Y_COR,
                    KEYPAD_INPUT_AREA_X_COR + KEY_PAD_X_COR + KEYPAD_INPUT_AREA_WIDTH,
                    KEYPAD_INPUT_AREA_Y_COR + KEY_PAD_Y_COR + KEYPAD_INPUT_AREA_HEIGHT,
                    0,
                    0);

/* TO CHECK ONLY NEED TO DELETE APIDavinci_Blit(f_OnscreenCanvas, 0 ,
                    0,
                    KEYPAD_INPUT_AREA_WIDTH,
                    KEYPAD_INPUT_AREA_HEIGHT,
                    f_InputAreaCanvas, 0,
                    0,
                    KEYPAD_INPUT_AREA_WIDTH,
                    KEYPAD_INPUT_AREA_HEIGHT,
                    0,
                    0);*/


}
static STATUS setSystemFont(void)
{
   STATUS status = ERROR;
   UBYTE pointSize;
   UBYTE charSet;
   UBYTE *fontFaceName;


   status = APPMGRGetFontDetails(0,&pointSize, &charSet, &fontFaceName);
   if(status == OK)
   {
     status = APIDavinci_CreateFont(fontFaceName, (pointSize <= 0 ? NF_SYSTEM_FONT_SIZE_DEFAULT : pointSize), &f_KeyboardFont);
     if(status != OK)
     {
           f_KeyboardFont = NULL;
     }

   }

   return status;
}


static void setKeypadCapsOnButton(BOOLEAN highlight)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;
    ULONG height = 0;
    ULONG width  = 0;

    status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",highlight ? NetfrontGetKeyboardCapsOnButtonHighlight(): NetfrontGetKeyboardCapsOnButtonNonHighlight(),highlight ? KEYBOARD_CAPS_ON_BUTTON_HIGHLIGHT_SIZE : KEYBOARD_CAPS_ON_BUTTON_NONHIGHLIGHT_SIZE  , &canvas);
    if(status == OK)
    {
        APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
        status = APIDavinci_Blit( f_OnscreenCanvas, KEY_PAD_CAPS_ON_KEY_X_COR,
                                KEY_PAD_CAPS_ON_KEY_Y_COR,
                                KEY_PAD_CAPS_ON_KEY_X_COR + width,
                                KEY_PAD_CAPS_ON_KEY_Y_COR + height,
                                canvas, 0,
                                0,
                                width,
                                height,
                                0,
                                BLITMODE_TRANSPARENT_BLEND);

        APIDavinci_DestroyCanvas(&canvas);
    }
}



static void setKeypadCancelButton(BOOLEAN highlight)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;
    ULONG height = 0;
    ULONG width  = 0;

    status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",highlight ? NetfrontGetKeyboardCancelButtonHighlight(): NetfrontGetKeyboardCancelButtonNonHighlight(),highlight ? KEYBOARD_CANCEL_BUTTON_HIGHLIGHT_SIZE : KEYBOARD_ENTER_BUTTON_NONHIGHLIGHT_SIZE  , &canvas);
    if(status == OK)
    {
        APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
        status = APIDavinci_Blit( f_OnscreenCanvas, KEY_PAD_CANCEL_KEY_X_COR,
                                KEY_PAD_CANCEL_KEY_Y_COR,
                                KEY_PAD_CANCEL_KEY_X_COR + width,
                                KEY_PAD_CANCEL_KEY_Y_COR + height,
                                canvas, 0,
                                0,
                                width,
                                height,
                                0,
                                BLITMODE_TRANSPARENT_BLEND);

        APIDavinci_DestroyCanvas(&canvas);
    }
}



static void setKeypadEnterButton(BOOLEAN highlight)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;
    ULONG height = 0;
    ULONG width  = 0;

    status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",highlight ? NetfrontGetKeyboardEnterButtonHighlight(): NetfrontGetKeyboardEnterButtonNonHighlight(),highlight ? KEYBOARD_ENTER_BUTTON_HIGHLIGHT_SIZE : KEYBOARD_ENTER_BUTTON_NONHIGHLIGHT_SIZE  , &canvas);
    if(status == OK)
    {
        APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
        status = APIDavinci_Blit( f_OnscreenCanvas, KEY_PAD_ENTER_KEY_X_COR,
                                KEY_PAD_ENTER_KEY_Y_COR,
                                KEY_PAD_ENTER_KEY_X_COR + width,
                                KEY_PAD_ENTER_KEY_Y_COR + height,
                                canvas, 0,
                                0,
                                width,
                                height,
                                0,
                                BLITMODE_TRANSPARENT_BLEND);

        APIDavinci_DestroyCanvas(&canvas);
    }
}


STATUS NetfrontKeyInput_Handler(ULONG event, void *payload)
{
    STATUS status = STATUS_CONTINUE;
    static ULONG prev_event = 0;

    if ((f_timerId != 0) && (prev_event != event) && (prev_event >= EV_IR_KEY_ZERO) && (prev_event <= EV_IR_KEY_NINE))
    {
        EV_PL_TIMER_EXPIRED pl_timerid;
        pl_timerid.TimerId = f_timerId;
        Netfront_Sms_key_TimerExpired(0, &pl_timerid);
        APIClearTimer(pl_timerid.TimerId);
    }

    switch (event)
    {
        case EV_IR_KEY_LEFT:
             status = OK;
             doLeftRightKeyAction(TRUE);
        break;
        case EV_IR_KEY_RIGHT:
             status = OK;
             doLeftRightKeyAction(FALSE);
        break;
        case EV_IR_KEY_UP:
             status = OK;
             doUpDownKeyAction(TRUE);
        break;
        case EV_IR_KEY_DOWN:
             status = OK;
             doUpDownKeyAction(FALSE);
        break;
    case EV_IR_KEY_SELECT:
             doSelectKeyAction();
             status = OK;
        break;
    case EV_IR_KEY_CANCEL:
             status = OK;

             doCancelKeyAction();
        break;
    case EV_IR_KEY_ZERO:
        status = OK;
             f_isTimerExpired    = FALSE;
             f_smsKeyArrIndex = 0;
             smsKeySetTimer();
        Handle_key_0_and_1();
        break;
    case EV_IR_KEY_ONE:
        status = OK;
             f_isTimerExpired    = FALSE;
             f_smsKeyArrIndex = 1;
             smsKeySetTimer();
        Handle_key_0_and_1();
        break;
    case EV_IR_KEY_TWO:
        status = OK;
             f_isTimerExpired    = FALSE;
             f_smsKeyArrIndex = 2;
             smsKeySetTimer();
        Handle_key_2_to_6_and_8();
        break;
    case EV_IR_KEY_THREE:
        status = OK;
             f_isTimerExpired    = FALSE;
             f_smsKeyArrIndex = 3;
             smsKeySetTimer();
        Handle_key_2_to_6_and_8();
        break;
    case EV_IR_KEY_FOUR:
        status = OK;
             f_isTimerExpired = FALSE;
             smsKeySetTimer();
             f_smsKeyArrIndex = 4;
        Handle_key_2_to_6_and_8();
        break;

    case EV_IR_KEY_FIVE:
        status = OK;
             f_smsKeyArrIndex = 5;
             f_isTimerExpired    = FALSE;
             smsKeySetTimer();
        Handle_key_2_to_6_and_8();
        break;
    case EV_IR_KEY_SIX:
        status = OK;
             f_smsKeyArrIndex = 6;
             f_isTimerExpired    = FALSE;
             smsKeySetTimer();
        Handle_key_2_to_6_and_8();
        break;
    case EV_IR_KEY_SEVEN:
        status = OK;
             f_smsKeyArrIndex = 7;
             f_isTimerExpired    = FALSE;
             smsKeySetTimer();
        Handle_key_7_and_9();
        break;
    case EV_IR_KEY_EIGHT:
        status = OK;
             f_smsKeyArrIndex = 8;
             f_isTimerExpired    = FALSE;
             smsKeySetTimer();
        Handle_key_2_to_6_and_8();
        break;
    case EV_IR_KEY_NINE:
        status = OK;
             f_smsKeyArrIndex = 9;
             f_isTimerExpired    = FALSE;
             smsKeySetTimer();
        Handle_key_7_and_9();
        break;
    default:
        status = OK;
        break;

    }
    prev_event = event;
    return status;
}


static void   doCancelKeyAction(void)
{
    if(f_buf_len >0)
    {
        f_buf_len--;
        f_bufferMsg_key_input[f_buf_len] = '\0';
        if(!f_pwd)
        {
            drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);

        }
        else if(f_pwd)
        {
             f_bufferMsg_pwd[f_buf_len] = '\0'; 
            /*f_bufferMsg_pwd[f_buf_len] = '*';*/
            drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
        }

    }
    else 
    {
        f_buf_len = 0;
        f_initial_buf_len = f_buf_len;
        if(f_dialogBoxInput)
        {
#ifdef ENABLE_DIALOG_BOX    
          DialogBoxCompleteTextCompleteTextEditor(f_bufferMsg_init,f_initial_buf_len);
#endif /*ENABLE_DIALOG_BOX*/
        }
        else
          CompleteTextEditor(f_bufferMsg_init,f_initial_buf_len,0);

		DestroyKeyInputCanvas();
    }
}

static void   doSelectKeyAction(void)
{

    if(f_keyType == ALFA_NUMERIC)
    {
        if(f_key_value[f_current_row][f_current_col] != 0x08)
        {
            if(f_buf_len < MSG_BUFFER_LENGHT -1)
            {
                if(!iscapson)
                {
                    if(f_key_value[f_current_row][f_current_col] >= 'A' && f_key_value[f_current_row][f_current_col] <= 'Z')
                    {
                        f_bufferMsg_key_input[f_buf_len] = tolower(f_key_value[f_current_row][f_current_col]);
                    }
                    else
                    {
                        f_bufferMsg_key_input[f_buf_len] = f_key_value[f_current_row][f_current_col];
                    }
                }
                else
                {
                    f_bufferMsg_key_input[f_buf_len] = f_key_value[f_current_row][f_current_col];
                }
                if(!f_pwd)
                {
                    drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,FALSE);

                }
                else if(f_pwd)
                {
                    f_bufferMsg_pwd[f_buf_len] = '*';
                    drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,FALSE);
                }
                f_buf_len++;
            }

        }/*end of backspce if check*/
        else if(f_key_value[f_current_row][f_current_col] == 0x08  )
        {
            if(f_buf_len > 0)
            {
                f_buf_len--;
            }
            
                
            f_bufferMsg_key_input[f_buf_len] = '\0';
            if(!f_pwd)
              drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);
            else if(f_pwd)
            {
                f_bufferMsg_pwd[f_buf_len] = '\0';
                drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
            }
        }
    }/*End of ALFA_NUM key*/
    if(f_keyType == SELECT)
    {
        if(f_dialogBoxInput)
        {
#ifdef ENABLE_DIALOG_BOX    
          DialogBoxCompleteTextCompleteTextEditor(f_bufferMsg_key_input,f_buf_len);
#endif /*ENABLE_DIALOG_BOX*/
        }
        else
        CompleteTextEditor(f_bufferMsg_key_input,f_buf_len,1);

		DestroyKeyInputCanvas();
    }
    else if(f_keyType == CANCEL)
    {
        if(f_dialogBoxInput)
        {
#ifdef ENABLE_DIALOG_BOX        
          DialogBoxCompleteTextCompleteTextEditor(f_bufferMsg_init,f_initial_buf_len);
#endif /*ENABLE_DIALOG_BOX*/
        }
        else
        CompleteTextEditor(f_bufferMsg_init,f_initial_buf_len,1);

		DestroyKeyInputCanvas();
    }
    else if(f_keyType == CAPS_ON)
    {
        iscapson = ~(iscapson);
        drawCapsOnOffString();
    }
}

static void drawTextToKeyPadInputArea(UBYTE *bufferMsg,int buflen,BOOLEAN isbackSp)
{
    ULONG width = 0;
    int dif =20;

    if(!isbackSp)
    {
        while(f_buf_draw_pos< buflen)
        {
           APIDavinci_FontStringWidth(f_KeyboardFont,(bufferMsg + f_buf_draw_pos),&width);
           if(width +dif >= KEYPAD_INPUT_AREA_WIDTH -dif)
                f_buf_draw_pos++;
           else
               break;
        }


    }
    else
    {
      APIDavinci_FontStringWidth(f_KeyboardFont,(bufferMsg + f_buf_draw_pos),&width);
      if(buflen <= f_buf_draw_pos)
      {
          while(f_buf_draw_pos>=0)
                {
                     APIDavinci_FontStringWidth(f_KeyboardFont,(bufferMsg + f_buf_draw_pos),&width);
                   if(width +dif <= KEYPAD_INPUT_AREA_WIDTH -dif)
                        f_buf_draw_pos--;
                   else
                       break;
        }
      }

      if(f_buf_draw_pos <=0)
          f_buf_draw_pos = 0;

    }
    APIDavinci_Blit( f_OnscreenCanvas, KEYPAD_INPUT_AREA_X_COR + KEY_PAD_X_COR ,
                       KEYPAD_INPUT_AREA_Y_COR + KEY_PAD_Y_COR,
                       KEYPAD_INPUT_AREA_X_COR + KEY_PAD_X_COR + KEYPAD_INPUT_AREA_WIDTH,
                       KEYPAD_INPUT_AREA_Y_COR + KEY_PAD_Y_COR + KEYPAD_INPUT_AREA_HEIGHT,
                       f_InputAreaCanvas, 0,
                       0,
                       KEYPAD_INPUT_AREA_WIDTH,
                       KEYPAD_INPUT_AREA_HEIGHT,
                       0,
                       0);
    if(f_buf_draw_pos <0)
       f_buf_draw_pos = 0;
    APIDavinci_DrawText( f_OnscreenCanvas,(bufferMsg + f_buf_draw_pos),KEYPAD_TEXT_X_COR + KEY_PAD_X_COR,KEYPAD_TEXT_Y_COR+KEY_PAD_Y_COR);
}




static void doUpDownKeyAction(BOOLEAN upkey)
{
    int x_1 = 0;
    int y_1 = 0;
    int x_2 = 0;
    int y_2 = 0;

    if(f_keyType == ALFA_NUMERIC)
    {
        if(f_DynamicCanvas)
        {
            x_1 = (ALFA_NUM_KEY_WIDTH + ALFA_NUM_KEY_DIFF_HORIZANTAL)*f_current_col + KEY_PAD_X_COR + ALFA_NUM_KEY_X_COR_INITIAL;
            y_1 = (ALFA_NUM_KEY_HEIGHT + ALFA_NUM_KEY_DIFF_VERTICAL)*f_current_row + KEY_PAD_Y_COR + ALFA_NUM_KEY_Y_COR_INITIAL;
            x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
            y_2 = y_1 + ALFA_NUM_KEY_HEIGHT;
            copyBetweenDynamicCanvasToOnScreen(x_1,y_1,x_2,y_2,0,0,ALFA_NUM_KEY_WIDTH,ALFA_NUM_KEY_HEIGHT,TRUE);
            APIDavinci_DestroyCanvas(&f_DynamicCanvas);
            f_DynamicCanvas = NULL;
        }

    }
    else
    {
        if(f_keyType == SELECT)
        {
            setKeypadEnterButton(FALSE);
        }
        else if(f_keyType == CANCEL)
        {
            setKeypadCancelButton(FALSE);
        }
        else
        {
            setKeypadCapsOnButton(FALSE);
        }

        f_keyType = ALFA_NUMERIC;
    }

    f_current_row = upkey ? f_current_row -1 : f_current_row +1;
    if(f_current_row < 0)
    {
        f_current_row = ALFA_NUM_KEY_MAX_ROW -1;
        f_keyType = SELECT;
    }
    else if(f_current_row >= ALFA_NUM_KEY_MAX_ROW)
    {
        f_current_row = 0;
        f_keyType = ALFA_NUMERIC;
    }
    else if(f_current_row == ALFA_NUM_KEY_MAX_ROW -1)
    {
        f_keyType = SELECT;
    }

    if(f_keyType == ALFA_NUMERIC)
    {
        x_1 = (ALFA_NUM_KEY_WIDTH + ALFA_NUM_KEY_DIFF_HORIZANTAL)*f_current_col + KEY_PAD_X_COR + ALFA_NUM_KEY_X_COR_INITIAL;
        y_1 = (ALFA_NUM_KEY_HEIGHT + ALFA_NUM_KEY_DIFF_VERTICAL)*f_current_row + KEY_PAD_Y_COR + ALFA_NUM_KEY_Y_COR_INITIAL;
        x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
        x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
        y_2 = y_1 + ALFA_NUM_KEY_HEIGHT;
        APIDavinci_CreateCanvas("DYNAMIC_MEMORY", 0,0,ALFA_NUM_KEY_WIDTH +1,ALFA_NUM_KEY_HEIGHT +1, &f_DynamicCanvas);
        copyBetweenDynamicCanvasToOnScreen(0,0,ALFA_NUM_KEY_WIDTH,ALFA_NUM_KEY_HEIGHT,x_1,y_1,x_2,y_2,FALSE);
        HighlightAlfaNumKey(x_1,y_1,x_2,y_2);
    }
    else if(f_keyType == SELECT)
    {
        setKeypadEnterButton(TRUE);
    }

}


static void doLeftRightKeyAction(BOOLEAN leftkey)
{
    int x_1 = 0;
    int y_1 = 0;
    int x_2 = 0;
    int y_2 = 0;

    if(f_keyType == ALFA_NUMERIC)
    {
        if(f_DynamicCanvas)
        {
            x_1 = (ALFA_NUM_KEY_WIDTH + ALFA_NUM_KEY_DIFF_HORIZANTAL)*f_current_col + KEY_PAD_X_COR + ALFA_NUM_KEY_X_COR_INITIAL;
            y_1 = (ALFA_NUM_KEY_HEIGHT + ALFA_NUM_KEY_DIFF_VERTICAL)*f_current_row + KEY_PAD_Y_COR + ALFA_NUM_KEY_Y_COR_INITIAL;
            x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
            y_2 = y_1 + ALFA_NUM_KEY_HEIGHT;
            copyBetweenDynamicCanvasToOnScreen(x_1,y_1,x_2,y_2,0,0,ALFA_NUM_KEY_WIDTH,ALFA_NUM_KEY_HEIGHT,TRUE);
            APIDavinci_DestroyCanvas(&f_DynamicCanvas);
            f_DynamicCanvas = NULL;
        }
    }
    else
    {
        /*SELECT, CANCEL, CAPS-ON BELLOW DEFINED ARRAY i.e highlightkey[3] RERESENT IN SAME SEQ. */
        BOOLEAN highlightkey[3]={FALSE,FALSE,FALSE};
        if(f_keyType == SELECT)
        {
            if(leftkey)
            {
                f_keyType       = CAPS_ON;
                highlightkey[2] = TRUE;
            }
            else
            {
                f_keyType       = CANCEL;
                highlightkey[1] = TRUE;
            }

        }
        else if(f_keyType == CANCEL)
        {
            if(leftkey)
            {
                f_keyType       = SELECT;
                highlightkey[0] = TRUE;
            }
            else
            {
                f_keyType       = CAPS_ON;
                highlightkey[2] = TRUE;
            }
        }
        else if(f_keyType == CAPS_ON)
        {
            if(leftkey)
            {
                f_keyType       = CANCEL;
                highlightkey[1] = TRUE;
            }
            else
            {
                f_keyType       = SELECT;
                highlightkey[0] = TRUE;
            }
        }

        setKeypadEnterButton(highlightkey[0]);
        setKeypadCancelButton(highlightkey[1]);
        setKeypadCapsOnButton(highlightkey[2]);
    }

    if(f_current_row != (ALFA_NUM_KEY_MAX_ROW -1))
    {
        f_current_col = leftkey ? f_current_col -1 : f_current_col +1;
        if(f_current_col < 0)
        {
            f_current_col = ALFA_NUM_KEY_MAX_COLUMN -1;
        }
        else if(f_current_col >= ALFA_NUM_KEY_MAX_COLUMN)
        {
            f_current_col = 0;
        }
        x_1 = (ALFA_NUM_KEY_WIDTH + ALFA_NUM_KEY_DIFF_HORIZANTAL)*f_current_col + KEY_PAD_X_COR + ALFA_NUM_KEY_X_COR_INITIAL;
        y_1 = (ALFA_NUM_KEY_HEIGHT + ALFA_NUM_KEY_DIFF_VERTICAL)*f_current_row + KEY_PAD_Y_COR + ALFA_NUM_KEY_Y_COR_INITIAL;
        x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
        x_2 = x_1 + ALFA_NUM_KEY_WIDTH;
        y_2 = y_1 + ALFA_NUM_KEY_HEIGHT;
        APIDavinci_CreateCanvas("DYNAMIC_MEMORY", 0,0,ALFA_NUM_KEY_WIDTH +1,ALFA_NUM_KEY_HEIGHT +1, &f_DynamicCanvas);
        copyBetweenDynamicCanvasToOnScreen(0,0,ALFA_NUM_KEY_WIDTH,ALFA_NUM_KEY_HEIGHT,x_1,y_1,x_2,y_2,FALSE);
        HighlightAlfaNumKey(x_1,y_1,x_2,y_2);
    }
}


static void copyBetweenDynamicCanvasToOnScreen(int dx1,int dy1,int dx2,int dy2,int sx1,int sy1,int sx2,int sy2,BOOLEAN toOnScreen)
{
    DavinciCanvas *scanvas = NULL;
    DavinciCanvas *dcanvas = NULL;
    if(toOnScreen)
    {
        scanvas = f_DynamicCanvas ;
        dcanvas = f_OnscreenCanvas;
    }
    else
    {
        scanvas = f_OnscreenCanvas;
        dcanvas = f_DynamicCanvas;
    }
    APIDavinci_Blit(dcanvas,dx1,dy1,dx2,dy2,
                    scanvas,sx1,sy1,sx2,sy2,
                    0,
                    0);
}


static void HighlightAlfaNumKey(int x_1,int y_1,int x_2,int y_2)
{
    DavinciCanvas *canvas = NULL;
    ULONG width = 0,height = 0;
    STATUS status = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", NetfrontGetKeyboardTextHighlight(), KEYBOARD_TEXT_BUTTON_HIGHLIGHT_SIZE  , &canvas);
    if(status == OK)
    {
        APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
        APIDavinci_Blit(f_OnscreenCanvas,x_1,y_1,x_2,y_2,
                        canvas,0,0,width,height,
                        0,
                        BLITMODE_TRANSPARENT_BLEND);
        APIDavinci_DestroyCanvas(&canvas);
    }

}


static void createCapsOnScreenArea(void)
{
    APIDavinci_CreateCanvas("DYNAMIC_MEMORY", 0,0, KEYPAD_CAPS_ON_TEXT_WIDTH,KEYPAD_CAPS_ON_TEXT_HEIGHT, &f_capsOnCanvas);
    APIDavinci_Blit(f_capsOnCanvas, 0,0,KEYPAD_CAPS_ON_TEXT_WIDTH ,KEYPAD_CAPS_ON_TEXT_HEIGHT ,
                    f_OnscreenCanvas,KEYPAD_CAPS_ON_TEXT_X_COR + KEY_PAD_X_COR,
                    KEYPAD_CAPS_ON_TEXT_Y_COR +  KEY_PAD_Y_COR,
                    KEYPAD_CAPS_ON_TEXT_X_COR + KEYPAD_CAPS_ON_TEXT_WIDTH  + KEY_PAD_X_COR,
                    KEYPAD_CAPS_ON_TEXT_Y_COR + KEYPAD_CAPS_ON_TEXT_HEIGHT + KEY_PAD_Y_COR,
                    0,
                    0 );
}


static void drawCapsOnOffString(void)
{
  APIDavinci_Blit(f_OnscreenCanvas,KEYPAD_CAPS_ON_TEXT_X_COR + KEY_PAD_X_COR,
                  KEYPAD_CAPS_ON_TEXT_Y_COR +  KEY_PAD_Y_COR,
                  KEYPAD_CAPS_ON_TEXT_X_COR + KEYPAD_CAPS_ON_TEXT_WIDTH  + KEY_PAD_X_COR,
                  KEYPAD_CAPS_ON_TEXT_Y_COR + KEYPAD_CAPS_ON_TEXT_HEIGHT + KEY_PAD_Y_COR,
                  f_capsOnCanvas, 0,0,KEYPAD_CAPS_ON_TEXT_WIDTH ,KEYPAD_CAPS_ON_TEXT_HEIGHT ,
                  0,
                  0);

    if(iscapson)
        APIDavinci_DrawText( f_OnscreenCanvas,"ABC",KEYPAD_CAPS_ON_TEXT_X_COR+KEY_PAD_X_COR,KEYPAD_CAPS_ON_TEXT_Y_COR+KEY_PAD_Y_COR);
    else
        APIDavinci_DrawText( f_OnscreenCanvas,"abc",KEYPAD_CAPS_ON_TEXT_X_COR+KEY_PAD_X_COR,KEYPAD_CAPS_ON_TEXT_Y_COR+KEY_PAD_Y_COR);
}



static void smsKeySetTimer(void)
{
    if (f_timerId != 0)
    {
        APIClearTimer(f_timerId);
    }

    APISetTimer(&f_timerId, NUMBER_OF_OSTICK * 10);

    return;
}



static void Handle_key_2_to_6_and_8(void)
{
    if(f_isTimerExpired == FALSE)
    {
        int keyIndex = (f_smsKeyArrIndex<=6 ? (f_smsKeyArrIndex -2):5);
        f_smsKeyArrValue++;
        if(f_smsKeyArrValue >= SMS_KEY_2_TO_6_8_MAX_VALUE)
        {
            f_smsKeyArrValue =0;
        }
        if(!iscapson)
        {
            if(f_sms_key[keyIndex][f_smsKeyArrValue] >= 'A' && f_sms_key[keyIndex][f_smsKeyArrValue] <= 'Z')
            {
               f_bufferMsg_key_input[f_buf_len] = tolower(f_sms_key[keyIndex][f_smsKeyArrValue]);
               f_bufferMsg_key_input[f_buf_len +1] = '\0';
            }
            else
            {
                f_bufferMsg_key_input[f_buf_len] = f_sms_key[keyIndex][f_smsKeyArrValue];
                f_bufferMsg_key_input[f_buf_len +1] = '\0';
            }
        }
        else
        {
            f_bufferMsg_key_input[f_buf_len] = f_sms_key[keyIndex][f_smsKeyArrValue];
            f_bufferMsg_key_input[f_buf_len +1] = '\0';
        }

        if(!f_pwd)
        {
            drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);

        }
        else if(f_pwd)
        {
            f_bufferMsg_pwd[f_buf_len] = '*';
            drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
        }

    }

}

static void Handle_key_7_and_9(void)
{
    int sms_key_index = 0;

    if(f_isTimerExpired == FALSE)
    {
        int keyIndex = (f_smsKeyArrIndex == 7 ? 0:1);
        f_smsKeyArrValue++;
        if(f_smsKeyArrValue >= SMS_KEY_7_9_MAX_VALUE)
        {
            f_smsKeyArrValue =0;
        }
        if(!iscapson)
        {
            sms_key_index = (SMS_KEY_2_TO_6_8_MAX_VALUE <= f_smsKeyArrValue) ? 0 : f_smsKeyArrValue;

            if(f_sms_key_7_9[keyIndex][f_smsKeyArrValue] >= 'A' && f_sms_key[keyIndex][sms_key_index] <= 'Z')
            {
               f_bufferMsg_key_input[f_buf_len] = tolower(f_sms_key_7_9[keyIndex][f_smsKeyArrValue]);
            }
            else
            {
                f_bufferMsg_key_input[f_buf_len] = f_sms_key_7_9[keyIndex][f_smsKeyArrValue];
            }
        }
        else
        {
            f_bufferMsg_key_input[f_buf_len] = f_sms_key_7_9[keyIndex][f_smsKeyArrValue];
        }

        f_bufferMsg_key_input[f_buf_len + 1] = '\0';

        if(!f_pwd)
        {
            drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);

        }
        else if(f_pwd)
        {
            f_bufferMsg_pwd[f_buf_len] = '*';
            drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
        }

    }

}


static void Handle_key_0_and_1(void)
{

    if(f_isTimerExpired == FALSE)
    {

        f_smsKeyArrValue++;
        if(f_smsKeyArrValue >= SMS_KEY_0_1_MAX_VALUE)
        {
            f_smsKeyArrValue =0;
        }

        f_bufferMsg_key_input[f_buf_len] = f_sms_key_0_1[f_smsKeyArrIndex][f_smsKeyArrValue];
        f_bufferMsg_key_input[f_buf_len +1] = '\0';

        if(!f_pwd)
        {
            drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,TRUE);

        }
        else if(f_pwd)
        {
            f_bufferMsg_pwd[f_buf_len] = '*';
            drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,TRUE);
        }

    }
}



STATUS Netfront_Sms_key_TimerExpired(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    EV_PL_TIMER_EXPIRED     *pl_timerid = (EV_PL_TIMER_EXPIRED*)payload;

    if ((f_isKeyBoardOn == TRUE) && (pl_timerid->TimerId == f_timerId))
    {
        f_timerId = 0;
        status    = OK;

        f_isTimerExpired = TRUE;
        if((f_smsKeyArrIndex >=2 && f_smsKeyArrIndex < 7) || f_smsKeyArrIndex ==8)
        {
            int tmp_index = (f_smsKeyArrIndex<=6?(f_smsKeyArrIndex -2):5);
            if(!iscapson)
            {
                if(f_sms_key[tmp_index][f_smsKeyArrValue] >= 'A' && f_sms_key[tmp_index][f_smsKeyArrValue] <= 'Z')
                {
                   f_bufferMsg_key_input[f_buf_len] = tolower(f_sms_key[tmp_index][f_smsKeyArrValue]);
                   f_bufferMsg_key_input[f_buf_len +1] = '\0';
                }
                else
                {
                    f_bufferMsg_key_input[f_buf_len] = f_sms_key[tmp_index][f_smsKeyArrValue];
                    f_bufferMsg_key_input[f_buf_len +1] = '\0';
                }
            }
            else
            {
                f_bufferMsg_key_input[f_buf_len] = f_sms_key[tmp_index][f_smsKeyArrValue];
                f_bufferMsg_key_input[f_buf_len +1] = '\0';
            }

            f_buf_len++;
            f_smsKeyArrValue = -1;
            f_bufferMsg_key_input[f_buf_len] = '\0';
            if(!f_pwd)
            {
                drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,FALSE);

            }
            else if(f_pwd)
            {
                f_bufferMsg_pwd[f_buf_len] = '*';
                drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,FALSE);
            }
        }
        else if(f_smsKeyArrIndex ==7 || f_smsKeyArrIndex ==9)
        {
            int tmp_index = (f_smsKeyArrIndex == 7?0:1),
                sms_key_index = 0;

            if(f_smsKeyArrValue >= SMS_KEY_7_9_MAX_VALUE)
            {
                f_smsKeyArrValue = 0;
            }
            if(!iscapson)
            {
                sms_key_index = (SMS_KEY_2_TO_6_8_MAX_VALUE <= f_smsKeyArrValue) ? 0 : f_smsKeyArrValue;

                if(f_sms_key_7_9[tmp_index][f_smsKeyArrValue] >= 'A' && f_sms_key[tmp_index][sms_key_index] <= 'Z')
                {
                   f_bufferMsg_key_input[f_buf_len] = tolower(f_sms_key_7_9[tmp_index][f_smsKeyArrValue]);
                }
                else
                {
                    f_bufferMsg_key_input[f_buf_len] = f_sms_key_7_9[tmp_index][f_smsKeyArrValue];
                }
            }
            else
            {
                f_bufferMsg_key_input[f_buf_len] = f_sms_key_7_9[tmp_index][f_smsKeyArrValue];
            }

            f_bufferMsg_key_input[f_buf_len + 1] = '\0';
            f_buf_len++;

            f_smsKeyArrValue = -1;
            f_bufferMsg_key_input[f_buf_len] = '\0';

            if(!f_pwd)
            {
                drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,FALSE);

            }
            else if(f_pwd)
            {
                f_bufferMsg_pwd[f_buf_len] = '*';
                drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,FALSE);
            }
        }
        else if(f_smsKeyArrIndex ==0 || f_smsKeyArrIndex ==1)
        {
            f_bufferMsg_key_input[f_buf_len] = f_sms_key_0_1[f_smsKeyArrIndex][f_smsKeyArrValue];
            f_bufferMsg_key_input[f_buf_len +1] = '\0';

            f_buf_len++;
            f_smsKeyArrValue = -1;
            f_bufferMsg_key_input[f_buf_len] = '\0';

            if(!f_pwd)
            {
                drawTextToKeyPadInputArea(f_bufferMsg_key_input,f_buf_len,FALSE);

            }
            else if(f_pwd)
            {
                f_bufferMsg_pwd[f_buf_len] = '*';
                drawTextToKeyPadInputArea(f_bufferMsg_pwd,f_buf_len,FALSE);
            }
        }
    }
    return status;
}


void NetfrontSetDialogBoxInput(BOOLEAN type)
{
   f_dialogBoxInput = type;
}

static void DestroyKeyInputCanvas(void)
{
    if(f_dynamic_canvas_backup  != NULL)
    {
        NetfrontSwapBetweenOnscreenAndDynamicCanvas(0,0,KEY_PAD_X_COR + f_CanvasWidth, KEY_PAD_X_COR +f_CanvasHeight,FALSE,&f_dynamic_canvas_backup);
        f_dynamic_canvas_backup = NULL;
    }
    APIDavinci_DestroyCanvas(&f_OnscreenCanvas);
    APIDavinci_DestroyCanvas(&f_DynamicCanvas);
    APIDavinci_DestroyCanvas(&f_InputAreaCanvas);
    APIDavinci_DestroyCanvas(&f_capsOnCanvas);
	
    f_keyType     = SELECT;
    f_current_col = 0;
    f_current_row = 0;
    f_buf_len     = 0;

	f_OnscreenCanvas  =	NULL;
	f_DynamicCanvas	  =	NULL;
	f_InputAreaCanvas = NULL;
	f_capsOnCanvas	  =	NULL;
	f_dynamic_canvas_backup = NULL;
	
    f_isKeyBoardOn   = FALSE;
    f_smsKeyArrIndex = -1;
    f_smsKeyArrValue = -1;
}

STATUS KEYINPUT_Finalize(void)
{
	STATUS ret = STATUS_DEFER_DEFAULT;

	if ( TRUE == KEYINPUT_IsInTextEditorMode() )
	{	
		KEYINPUT_SetTextEditorMode(slim_false);
		/*Finalise the keyinput resources */
		DestroyKeyInputCanvas();
		ret = OK;
	}
	return ret;
}
#endif /*end of ENABLE_VIRTUAL_KEYPAD*/

