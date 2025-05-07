/*
Copyright (c) 2002    : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y     &      C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       gfxwrap.h
Purpose:    Declaration of graphics types and interfaces utilised by the CC stack
            to render captions on the OSD.

            These interfaces are implemented by the client.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   parryr  $$Date:   Feb 01 2007 17:27:52  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef __CAPTRANS_DECODE_CC_ATTRIBUTES_H__
#define __CAPTRANS_DECODE_CC_ATTRIBUTES_H__

#define CAPTRANS_DECODE_CC_708_Opacity_Solid                0U
#define CAPTRANS_DECODE_CC_708_Opacity_Translucent          1U
#define CAPTRANS_DECODE_CC_708_Opacity_Transparent          2U
#define CAPTRANS_DECODE_CC_708_Opacity_Flash                3U

#define CAPTRANS_DECODE_CC_708_Offset_Subscript             0U
#define CAPTRANS_DECODE_CC_708_Offset_Normal                1U
#define CAPTRANS_DECODE_CC_708_Offset_Superscript           2U

#define CAPTRANS_DECODE_CC_708_JustificationLeft            0U
#define CAPTRANS_DECODE_CC_708_JustificationRight           1U
#define CAPTRANS_DECODE_CC_708_JustificationCenter          2U
#define CAPTRANS_DECODE_CC_708_JustificationFull            3U

#define CAPTRANS_DECODE_CC_708_Direction_LeftToRight        0U
#define CAPTRANS_DECODE_CC_708_Direction_RightToLeft        1U
#define CAPTRANS_DECODE_CC_708_Direction_TopToBottom        2U
#define CAPTRANS_DECODE_CC_708_Direction_BottomToTop        3U

#define CAPTRANS_DECODE_CC_708_DisplayEffect_Snap           0U
#define CAPTRANS_DECODE_CC_708_DisplayEffect_Fade           1U
#define CAPTRANS_DECODE_CC_708_DisplayEffect_Wipe           2U

#define CAPTRANS_DECODE_CC_708_EdgeEffect_None              0U
#define CAPTRANS_DECODE_CC_708_EdgeEffect_Raised            1U
#define CAPTRANS_DECODE_CC_708_EdgeEffect_Depressed         2U
#define CAPTRANS_DECODE_CC_708_EdgeEffect_Uniform           3U
#define CAPTRANS_DECODE_CC_708_EdgeEffect_LeftDropShadow    4U
#define CAPTRANS_DECODE_CC_708_EdgeEffect_RightDropShadow   5U

#define CAPTRANS_DECODE_CC_708_AnchorPoint_UpperLeft        0U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_UpperCenter      1U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_UpperRight       2U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_MidLeft          3U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_MidCenter        4U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_MidRight         5U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_LowerLeft        6U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_LowerCenter      7U
#define CAPTRANS_DECODE_CC_708_AnchorPoint_LowerRight       8U

#define CAPTRANS_DECODE_CC_708_Size_Small                   0U
#define CAPTRANS_DECODE_CC_708_Size_Standard                1U
#define CAPTRANS_DECODE_CC_708_Size_Large                   2U

#define CAPTRANS_DECODE_CC_708_FontStyle_MonoSerifs         0U
#define CAPTRANS_DECODE_CC_708_FontStyle_PropSerifs         1U
#define CAPTRANS_DECODE_CC_708_FontStyle_Mono               2U
#define CAPTRANS_DECODE_CC_708_FontStyle_Prop               3U
#define CAPTRANS_DECODE_CC_708_FontStyle_Casual             4U
#define CAPTRANS_DECODE_CC_708_FontStyle_Cursive            5U
#define CAPTRANS_DECODE_CC_708_FontStyle_SmallCaps          6U
#define CAPTRANS_DECODE_CC_708_FontStyle_Unset              7U

#endif        /* __CAPTRANS_DECODE_CC_ATTRIBUTES_H__ */

/*==========================================================================
End of File.
=========================================================================*/

