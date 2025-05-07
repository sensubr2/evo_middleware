/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX Task
*  File Name           : GFXCFG.H
*  Author              : Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.6  $$Author:   TAYLORST  $$Date:   Sep 09 1999 16:45:58  $
*
******************************************************************************/

#ifndef _GFXCFG_H_INCLUDED
#define _GFXCFG_H_INCLUDED

/* This file is used to configure how the gfx task is built 
   When editing features on and off please ensure that you
   #define or #undef the feature. Do NOT remove the lines
   containing #define otherwise it is difficult to replace them!
 */

/************************************************************/
/*            Still Plane Definitions                       */
/************************************************************/

#ifndef DISABLE_STILL_PLANE_SUPPORT
#define BUILD_STILL_PLANE_SUPPORT 
#endif

/************************************************************/
/*            Video Plane Definitions                       */
/************************************************************/

#ifndef DISABLE_VIDEO_PLANE_SUPPORT
#define BUILD_VIDEO_PLANE_SUPPORT 
#endif

/************************************************************/
/*            PNG Definitions                               */
/************************************************************/
#ifdef PNGDECODE_USED
#ifndef GFXTASK_USED
#error GFXTASK required for PNGDECODE
#endif
#endif

/************************************************************/
/*            GIF Definitions                               */
/************************************************************/
#ifdef GIFDECODE_USED
#ifndef GFXTASK_USED
#error GFXTASK required for GIFDECODE
#else
#ifndef CMM_USED
#define MAX_ANIMATED_GIF 10         /* Maximum number of animated gifs supported */
#endif /* CMM_USED */
#define MAX_ANIMATED_GIF_FRAMES 40  /* Maximum number of frames allowed for animated gif sequences */
#endif /* GFXTASK_USED */
#endif /* GIFDECODE_USED */

/************************************************************/
/*            EXPERIMENTAL Advanced 3520L features          */
/*            Using non-standard API/HDI                    */
/*             APIMoveOutputVideoWindow                     */
/*             APISlideOSDArea                              */
/************************************************************/
#ifndef DISABLE_MOVE_VIDEO_WINDOW_SUPPORT
#define MOVE_VIDEO_WINDOW_SUPPORT
#endif
#ifndef DISABLE_SLIDE_OSD_AREA_SUPPORT
#define SLIDE_OSD_AREA_SUPPORT
#endif
#ifndef DISABLE_FADE_OSD_AREA_SUPPORT
#define FADE_OSD_AREA_SUPPORT
#endif

#endif /* #ifndef _GFXCFG_H_INCLUDED */

