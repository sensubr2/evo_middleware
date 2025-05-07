/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdianim.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:38  $
*
******************************************************************************/

#ifndef HDIANIM_H       
#define HDIANIM_H      

typedef struct animation_control /* information on actual image */
{
  USHORT src_x;  /* position of bitmap in background buffer (used in animation only) */
  USHORT src_y;  /* position of bitmap in background buffer (used in animation only) */
  USHORT width;  /* width of actual image within logical screen (usually same as logical screen) */
  USHORT height; /* height of actual image within logical screen (usually same as logical screen) */
  USHORT dest_x; /* offset into the logical screen */
  USHORT dest_y; /* offset into the logical screen */
  USHORT frame_delay;  /* in 1/100ths of a second */
}ANIMATION_CONTROL;


typedef struct animated_bitmap
{
   TAG bg_area_tag;
   TAG fg_area_tag;
   BOOLEAN go;
   USHORT log_screen_width;
   USHORT log_screen_height;
   USHORT bitmap_x;
   USHORT bitmap_y;
   UBYTE num_frames;
   UBYTE sequence_num;
   ANIMATION_CONTROL *animation_control; 
}ANIMATED_BITMAP;


HDI_STATUS HDIAnimateBitmap(BOOLEAN go, TAG ani_tag);

#endif /* #ifndef HDIANIM_H */
