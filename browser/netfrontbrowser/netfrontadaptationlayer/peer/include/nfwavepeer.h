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
*  Task/Module Name    :  Netfront Wave Peer
*  File Name           :  nfwavepeer.h
*  Author              :  
*
*  Description         :
*
******************************************************************************/

#ifndef _NETFRONT_WAVE_PEER_H
#define _NETFRONT_WAVE_PEER_H

/* Defines */
#define IS_TRANSLUCENT_COLOR(color)  (((color & 0xff000000) != 0) &&  ((color & 0xff000000) != 0xff000000))
#define BYTE_PER_PIXEL              NetFrontWavePeer_GetBytesPerPixel()
#define SCAN_LINE_ALIGN             BYTE_PER_PIXEL


/* Functions */

/*******************************************************************************
 *  NetFrontWavePeer_GetOnScreenCanvas()
 *    This function is called to obtain the ON screen canvas.
 *
 * brief    Gets ON screen canvas
 *
 * param[out]   canvas
 *                    off screen canvas 
 * return    void
 *
 ********************************************************************************/
DavinciCanvas* NetFrontWavePeer_GetOnScreenCanvas(void);

/*******************************************************************************
 *  NetFrontWavePeer_DrawText()
 *    This function draws the text on the target canvas
 *
 * brief    Draws the text on the target canvas
 *
 * param   
 *
 * return    
 *
 ********************************************************************************/
void NetFrontWavePeer_DrawText(DavinciCanvas* dest_canvas, slim_int in_x, slim_int in_y, 
                               slim_char *in_text, slim_int in_len, TColor in_color, 
                               slim_int in_font, TRect *in_clip);

/*******************************************************************************
 *  NetFrontWavePeer_GetBytesPerPixel()
 *    This function gets the number of bytes used per pixel
 *
 * brief    Gets the number of bytes used per pixel
 *
 * param   
 *
 * return    
 *
 ********************************************************************************/
UBYTE NetFrontWavePeer_GetBytesPerPixel(void);

#endif /*END OF _NETFRONT_WAVE_PEER_H*/

