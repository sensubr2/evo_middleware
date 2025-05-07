/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX
*  File Name           : gif.h
*  Author              : B. Ross
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   08 Feb 1999 11:21:10  $
*
******************************************************************************/

#ifndef GIF_H_INCLUDED
#define GIF_H_INCLUDED

/* Function prototypes */
extern void GifDecodeInitialise(void);
extern STATUS DecodeGif(GFX_PL_DECODE_GIF *payload);
extern STATUS GetAnimationMode(BOOLEAN *mode);
extern STATUS GetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height);

#endif /* GIF_H_INCLUDED */
