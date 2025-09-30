/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  
*  File Name           :  nfvideo.h
*  Author              :  sasikumard
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFVIDEO_H_
#define NFVIDEO_H_

/*****************************************************************************
* Function Name :   NFVIDEO_OpenWindow
* Description   :   To open the video window
* Parameters    :   void
* Changes       :   
* Returns       :   void
*****************************************************************************/
void NFVIDEO_OpenWindow(void);


/*****************************************************************************
* Function Name :   NFVIDEO_EnableWindow
* Description   :   To enable / disable the video window
* Parameters    :   _in_ BOOLEAN state : TRUE  -> To enable the video window
*                                      : FALSE -> To disable the video window
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_EnableWindow(_in_ BOOLEAN state);


/*****************************************************************************
* Function Name :   NFVIDEO_IsWindowEnabled
* Description   :   To get the video window state
* Parameters    :   void
* Changes       :   
* Returns       :   BOOLEAN : TRUE  -> Video window is enabled
*                           : FALSE -> Video window is disabled
*****************************************************************************/
BOOLEAN NFVIDEO_IsWindowEnabled(void);


/*****************************************************************************
* Function Name :   NFVIDEO_SetInputWindow
* Description   :   To set the video input window based on given rect
* Parameters    :   _in_ TRect *rect
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_SetInputWindow(_in_ TRect *rect);


/*****************************************************************************
* Function Name :   NFVIDEO_SetOutputWindow
* Description   :   To set the video output window based on given rect
* Parameters    :   _in_ TRect *rect
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_SetOutputWindow(_in_ TRect *rect);


/*****************************************************************************
* Function Name :   NFVIDEO_SetFullScreen
* Description   :   To make the video to fullscreen
* Parameters    :   _in_ BOOLEAN is_fullscreen
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_SetFullScreen(_in_ BOOLEAN is_fullscreen);


/*****************************************************************************
* Function Name :   NFVIDEO_IsFullScreen
* Description   :   To get the fullscreen state of the video window
* Parameters    :   void
* Changes       :   
* Returns       :   BOOLEAN : TRUE  -> Fullscreen
*                           : FALSE -> Quarter screen
*****************************************************************************/
BOOLEAN NFVIDEO_IsFullScreen(void);


/*****************************************************************************
* Function Name :   NFVIDEO_ClearRect
* Description   :   To erase OSD content with trans color based on given rect
* Parameters    :   _in_ TRect *viewarea_rect
*                   _in_ TRect *dirty_rect
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_ClearRect(_in_ TRect *viewarea_rect, _in_ TRect *dirty_rect);


/*****************************************************************************
* Function Name :   NFVIDEO_RetainState
* Description   :   To retain the video window state based on the last status
* Parameters    :   void
* Changes       :   
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_RetainState(void);


/*****************************************************************************
* Function Name :   NFVIDEO_CloseWindow
* Description   :   To close the video window
* Parameters    :   void
* Changes       :   
* Returns       :   void
*****************************************************************************/
void NFVIDEO_CloseWindow(void);


/*****************************************************************************
* Function Name :   NFVIDEO_CloseAllWindows
* Description   :   To close all the video windows
* Parameters    :   void
* Changes       :   
* Returns       :   void
*****************************************************************************/
void NFVIDEO_CloseAllWindows(void);

/*****************************************************************************
* Function Name :   NFVIDEO_GetGivenOutputRect
* Description   :   To copy the video output window based on given rect
* Parameters    :   _out_ TRect *rect
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS NFVIDEO_GetGivenOutputRect(_out_ TRect *rect);

#endif /* !NFVIDEO_H_ */

