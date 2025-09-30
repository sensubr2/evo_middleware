

#ifndef _DIALOG_H_
#define _DIALOG_H_


typedef enum
{
    DIALOG_BOX_NONE = 0,
    DIALOG_BOX_ALERT,
    DIALOG_BOX_CONFIRM,
    DIALOG_BOX_PROMPT
}DIALOG_BOX_TYPE;


/*key handling for dialog box*/
typedef enum
{
  BUTTON_TYPE_NONE,
  BUTTON_TYPE_INPUT,
  BUTTON_TYPE_OK,
  BUTTON_TYPE_CANCEL
}BUTTON_TYPE;


extern slim_bool NetfrontDisplayDialogBox(DIALOG_BOX_TYPE in_boxType,
                              const char *in_msg,NF_ENGINE_DATA_TYPE_EFront self,
                              TBrowserCommand* in_cmd,
                              TBrowserReply* in_reply);

extern STATUS NetfrontKeyInputDialogueBox(ULONG event, void *payload);
extern void   NetfrontSetKeyPadOnOff(slim_bool onOff);
extern void   NetfrontDestoryDialogBoxCanvas(void);
extern STATUS NetfrontKeyHandlerAlertBox(ULONG event);
extern void   NetfrontHighilightButton(BUTTON_TYPE type);
extern void   NetfrontDrawInputBox(DavinciCanvas *canvas);
extern void   NetfrontDrawOkButton(DavinciCanvas *canvas);
extern void   NetfrontDrawCancelButton(DavinciCanvas *canvas);
extern void   getPromptBoxBuffer(slim_char **buf, slim_int *len);
extern void   NetfrontSwapBetweenOnscreenAndOffScreenArea(int x_1,int y_1,int x_2,int y_2,int putToOnScreen);
extern void   NetfrontSwapBetweenOnscreenAndDynamicCanvas(ULONG x_1,ULONG y_1,ULONG x_2,ULONG y_2,BOOLEAN putToOnScreen,DavinciCanvas **canvas);

extern slim_bool confirmBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self);
extern slim_bool alertBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self);
extern slim_bool promptBoxAllocateMemoryForCommand(TBrowserCommand *in_cmd,NF_ENGINE_DATA_TYPE_EFront self);

extern void      NetfrontPromptBoxSetHighilightButtonType(BUTTON_TYPE type);
extern void      NetfrontAlertBoxSetHighilightButtonType(BUTTON_TYPE type);

extern STATUS NetfrontKeyHandlerPromptBox(ULONG event);
extern STATUS NetfrontKeyHandleConfirmBox(ULONG event);
extern void   NetfrontSetDialogBoxInput(BOOLEAN type);
extern void   NetfrontDialogBoxSetHighilightButtonType(BUTTON_TYPE type);
extern void   DialogBoxCompleteTextCompleteTextEditor(slim_char *,slim_int );


extern void CompleteTextEditor(slim_char *,slim_int , BOOLEAN );
extern BOOLEAN NetfrontDialog_IsInDialogBoxMode(void);
extern void NetfrontConfirmBoxSetHighilightButtonType(BUTTON_TYPE type);
extern void NetfrontCreatePromptInputTextBox(DavinciCanvas **canvas, slim_bool highilight);

/*******************************************************************************
* Function Name :   DIALOG_Finalize
* Description   :   Finalise the dialog
*
* Parameters    :   void
*
* Returns       :   OK:  Finalise successfully
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS DIALOG_Finalize(void);

/*******************************************************************************
* Function Name :   ALERTBOX_Finalize
* Description   :   finalise the alertbox
*
* Parameters    :   void
*
* Returns       :   STATUS
					OK:  Finalise successfully
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS ALERTBOX_Finalize(void);
/*******************************************************************************
* Function Name :   PROMPTBOX_Finalize
* Description   :   finalise the alertbox
*
* Parameters    :   void
*
* Returns       :   STATUS
					OK:  Finalise successfully
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS PROMPTBOX_Finalize(void);

/*******************************************************************************
* Function Name :   CONFIRMBOX_Finalize
* Description   :   finalise the alertbox
*
* Parameters    :   void
*
* Returns       :   STATUS
					OK:  Finalise successfully
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS CONFIRMBOX_Finalize(void);
#endif /*_DIALOG_H_*/

