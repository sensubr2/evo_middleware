/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Video handler
*  File Name           :  video.c
*  Author              :  Steve Taylor
*
*  Description         :  This modules handles full screen video and, optionally,
*                      :  embedded video windows in HTML pages.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:10:04  $
*
******************************************************************************/

#ifndef _VIDEO_H
#define _VIDEO_H

extern void Video_Initialise(BOOLEAN bVideoShown);
extern STATUS Video_Reset(void);

/*extern STATUS Video_ShowWindow(FRAME *frame, USHORT x, USHORT y, USHORT width, USHORT height, UBYTE bg_colour, BOOLEAN bClearOsdArea);*/
extern STATUS Video_ShowWindow(FRAME *frame, USHORT x, USHORT y, USHORT width, USHORT height, ULONG bg_colour, BOOLEAN bClearOsdArea);

extern STATUS Video_ShowFullScreen(BOOLEAN bClearOsdArea);
extern void Video_Hide(FRAME *frame);
extern BOOLEAN Video_IsShowingFullScreen(void);
extern BOOLEAN Video_IsShowing(void);
extern STATUS Video_RecoverAfterApp(void);
#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
extern STATUS Video_SetInputWindow( USHORT horz_value, WIDTH_SPECIFICATION horz_value_spec,
                                    USHORT vert_value, WIDTH_SPECIFICATION vert_value_spec,
                                    USHORT width_value, WIDTH_SPECIFICATION width_value_spec,
                                    USHORT height_value, WIDTH_SPECIFICATION height_value_spec);
extern STATUS Video_SetInputWindowFrame(FRAME *frame);
#endif /* INPUT_VIDEO_WINDOW_SUPPORTED */

#endif /* _VIDEO_H */

