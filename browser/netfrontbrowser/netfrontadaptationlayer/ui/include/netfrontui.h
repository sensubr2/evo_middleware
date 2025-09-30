/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Browser UI
*  File Name           :  netfrontui.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NETFRONT_UI_H_
#define _NETFRONT_UI_H_


/*****************************************************************************/
/*                   STATUS BAR RELATED APIs                                 */
/*****************************************************************************/

extern void RefreshStatusBar(void);

void CreateStatusBar(slim_int x, slim_int y, slim_int width, slim_int height);

extern void RemoveStatusBar(void);

void StatusBarLoadingStatus(slim_int loading_state);

void StatusBarSetURL(void);

void StatusBarSetPercentage(slim_int percentage);


/*****************************************************************************/
/*                   KEY BOARD RELATED APIs                                  */
/*****************************************************************************/

/*******************************************************************************
* Function Name :   KEYINPUT_Finalize
* Description   :   Finalise the keypad mode
*
* Parameters    :   void
*
* Returns       :   STATUS
					OK:  Finalise successfully
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS KEYINPUT_Finalize(void);

/*******************************************************************************
* Function Name :   KEYINPUT_SetTextEditorMode
* Description   :   set the text editor mode
*
* Parameters    :   void
*
* Returns       :   return the previous text editor mode.
*******************************************************************************/
BOOLEAN KEYINPUT_SetTextEditorMode(BOOLEAN editorstatus);

/*******************************************************************************
* Function Name :   KEYINPUT_IsInTextEditorMode
* Description   :   Check the text editor mode status
*
* Parameters    :   void
*
* Returns       :   return the texteditor mode status.
*******************************************************************************/
BOOLEAN KEYINPUT_IsInTextEditorMode(void);

/*******************************************************************************
* Function Name :   KEYINPUT_GetTextEditorArg
* Description   :   get the texteditor argument
*
* Parameters    :   void
*
* Returns       :   return the texteditor argument.
*******************************************************************************/
void* KEYINPUT_GetTextEditorArg(void);

/*******************************************************************************
* Function Name :   KEYINPUT_SetTextEditorArg
* Description   :   set the text editor argument
*
* Parameters    :   IN-void* : argument
*
* Returns       :   return the previous text editor mode.
*******************************************************************************/
void KEYINPUT_SetTextEditorArg(void* in_arg);

slim_bool EZPlus_texteditorproc(NF_ENGINE_DATA_TYPE_EPanel self, void* arg, NF_ENGINE_DATA_TYPE_EFepParam *in_param);

#endif /* _NETFRONT_UI_H_ */

