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
*  File Name           :  EvoWkVideo.h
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

#ifndef _EVOWKVIDEO_H_
#define _EVOWKVIDEO_H_

typedef struct _TRect{
    int32_t fX;
    int32_t fY;
    int32_t fWidth;
    int32_t fHeight;
}EvoTRect;

/*****************************************************************************
* Function Name :   EvoWkVideo_OpenWindow
* Description   :   To open the video window
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void EvoWkVideo_OpenWindow(void);


/*****************************************************************************
* Function Name :   EvoWkVideo_EnableWindow
* Description   :   To enable / disable the video window
* Parameters    :   _in_ BOOLEAN state : TRUE  -> To enable the video window
*                                      : FALSE -> To disable the video window
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_EnableWindow(_in_ BOOLEAN state);


/*****************************************************************************
* Function Name :   EvoWkVideo_IsWindowEnabled
* Description   :   To get the video window state
* Parameters    :   void
* Changes       :
* Returns       :   BOOLEAN : TRUE  -> Video window is enabled
*                           : FALSE -> Video window is disabled
*****************************************************************************/
BOOLEAN EvoWkVideo_IsWindowEnabled(void);


/*****************************************************************************
* Function Name :   EvoWkVideo_SetInputWindow
* Description   :   To set the video input window based on given rect
* Parameters    :   _in_ TRect *rect
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_SetInputWindow(_in_ EvoTRect *rect);


/*****************************************************************************
* Function Name :   EvoWkVideo_SetOutputWindow
* Description   :   To set the video output window based on given rect
* Parameters    :   _in_ EvoTRect *rect
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_SetOutputWindow(_in_ EvoTRect *rect);


/*****************************************************************************
* Function Name :   EvoWkVideo_SetFullScreen
* Description   :   To make the video to fullscreen
* Parameters    :   _in_ BOOLEAN is_fullscreen
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_SetFullScreen(_in_ BOOLEAN is_fullscreen);


/*****************************************************************************
* Function Name :   EvoWkVideo_IsFullScreen
* Description   :   To get the fullscreen state of the video window
* Parameters    :   void
* Changes       :
* Returns       :   BOOLEAN : TRUE  -> Fullscreen
*                           : FALSE -> Quarter screen
*****************************************************************************/
BOOLEAN EvoWkVideo_IsFullScreen(void);


/*****************************************************************************
* Function Name :   EvoWkVideo_ClearRect
* Description   :   To erase OSD content with trans color based on given rect
* Parameters    :   _in_ EvoTRect *viewarea_rect
*                   _in_ EvoTRect *dirty_rect
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_ClearRect(_in_ EvoTRect *viewarea_rect, _in_ EvoTRect *dirty_rect);


/*****************************************************************************
* Function Name :   EvoWkVideo_RetainState
* Description   :   To retain the video window state based on the last status
* Parameters    :   void
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS EvoWkVideo_RetainState(void);


/*****************************************************************************
* Function Name :   EvoWkVideo_CloseWindow
* Description   :   To close the video window
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void EvoWkVideo_CloseWindow(void);


/*****************************************************************************
* Function Name :   EvoWkVideo_CloseAllWindows
* Description   :   To close all the video windows
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void EvoWkVideo_CloseAllWindows(void);

#endif // _EVOWKVIDEO_H_


