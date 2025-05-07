/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Edge FX
*  File Name           :    ccedgefx.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Tue 24 May 2005
*
*  Description         :    Closed Captioning Edge FX Support
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   kennedyl  $$Date:   May 26 2005 11:10:40  $
*
******************************************************************************/

#ifndef CC_EDGEFX_H_INCLUDED
#define CC_EDGEFX_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/************************
 *
 *   Defines/Macros
 *
 ************************/


 /************************
 *
 *   Typedefs
 *
 ************************/


/****************************************************************************
 *
 *  Function Name : ccEdgeGetExtraDimensions
 *  Description   : Modifies the given dimensions to cater for the
 *                  pen style's edge effect.
 *
 *  Arguments In  : pen_style   Pointer to the pen style to use.
 *                  left        Left offset from the origin.
 *                  top         Top offset above the text baseline/origin.
 *                              Positive is above the baseline.
 *                  width       Width of the box.
 *                  height      Height of the box.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccEdgeGetExtraDimensions(CC_PEN_STYLE *pen_style, 
                                     int *left, int *top, 
                                     int *width, int *height);

#if 0
/****************************************************************************
 *
 *  Function Name : ccEdgeProcessEdgeFX
 *  Description   : Processes the edge effects for the given glyph using
 *                  the pen style's edge effect settings.
 *
 *  Arguments In  : pen_style   Pointer to the pen style to use.
 *                  glyph       Pointer to the glyph to process.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccEdgeProcessEdgeFX(CC_PEN_STYLE *pen_style, 
                                CC_GLYPH_BITMAP *glyph);
#endif


#ifdef __cplusplus
};
#endif

#endif /* CC_EDGEFX_H_INCLUDED */
