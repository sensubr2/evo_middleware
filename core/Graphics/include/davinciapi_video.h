/* ***************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : DaVinci Graphics Library API Header for Video Notifications
*  File Name           : davinciapi_video.h
*  Author              : Janakiram
*  Originated          : 
******************************************************************************/

#ifndef __DAVINCIAPI_VIDEO_H__
#define __DAVINCIAPI_VIDEO_H__

/*******************************************************
 *  Function Name : APIDavinci_NotifyOutputVideoWindowParams                                                                                        *
 *  Description   : This API is used for notifying the graphics about the video window output parameteres                          *
 *  Parameters    :                                                                                                                                                                  *
 *                  @x(Input)   - X Position of the starting point of the video Window                                                                  *
 *                  @y(Input)   - Y Position of the starting point of the video Window                                                                  *
 *                  @width(Input)   -  width of the video Window                                                                                                *
 *                  @height(Input)   - height of the video Window                                                                                                *
 *                                        if width and height are sent as Zero, then its as per Hdi spec. full screen video
 *  Returns       : Returns appropriate Davinci Error Code                                                                                                      *
 ******************************************************/
extern STATUS APIDavinci_NotifyOutputVideoWindowParams(LONG x, LONG y, LONG width, LONG height);

/************************************************************************************************************************************
 *  Function Name : APIDavinci_NotifyVideoPlaneStatus                                                                                                        *
 *  Description   : This API is used for notifying the graphics the video plane status                                                             *
 *  Parameters    :                                                                                                                                                                  *
 *                  @enabled(Input)   - The flag to enable/disable video plane from the composition from refresh task              *
 *  Returns       : Returns appropriate Davinci Error Code                                                                                                      *
 ************************************************************************************************************************************/
extern STATUS APIDavinci_NotifyVideoPlaneStatus(BOOLEAN enabled);
#endif

