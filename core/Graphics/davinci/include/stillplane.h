/* *************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Legacy
*  File Name           :  stillplane.h
*  Description         :  Stillplane header containing public interfaces for  iframe decoding.
*  Author              :  
*  Originated          :  
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
***************************************************************************************/
#ifndef STILLPLANE_H_INCLUDED
#define STILLPLANE_H_INCLUDED

/* Reference base for GFX events */
#define GFXEVENTS_OFFSET                          0x54000000UL

#define IFRAME_DECODE_EVENT                 (GFXEVENTS_OFFSET + 0x700) 

typedef struct
{
    LONG x;
    LONG y;
    void *data;
    ULONG length;
#ifdef GRAPHICS_IFRAME_CACHE_USED
    ULONG resourceID;
#endif
}IframeDecodePayload;

/* ************************************************************************ */
/***************************************************************************
 *
 *  Function Name : DecodeIFrame
 *
 *  Description   : Routine to decode Iframe.
 ***************************************************************************/

int32_t DecodeIFrame(DavinciCanvas *canvas, int32_t x, int32_t y, void *data, uint32_t len, uint32_t resourceID);

/******************************************************************************
 *
 *  Function Name : decodeIFrameFromTask
 *
 *  Description   : This routine is called from GFXtask or refreshTask  for asynchronous iframe 
 *                  decoding when IFRAME_DECODE_EVENT is received
 ******************************************************************************/
void decodeIFrameFromTask(IframeDecodePayload *iframe);


#endif /* STILLPLANE_H_INCLUDED */

