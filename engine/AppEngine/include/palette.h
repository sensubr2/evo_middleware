/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Palatte Module									  *
*  File Name           :  Palatte.h			                                  *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application Palatte		  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   surendras  $$Date:   Aug 29 2006 18:32:56  $ *
*                                                                             *
******************************************************************************/
#ifndef FEATURE_DV3
#ifndef _PALETTE_H_
#define _PALETTE_H_

#define TRANSP		(0)
#define LT_YELLOW	(1)
#define CYAN		(2)
#define OSD_BACK	(3)
#define BLACK		(4)
#define DK_BLUE		(5)
#define GREEN		(6)
#define RED			(7)
#define YELLOW		(8)

extern const OSDRGBCOLOUR default_rgb_palette[256];

STATUS
	PALETTE_ConvertRGBToYUV(const OSDRGBCOLOUR *rgb_palette,
							OSDYUVCOLOUR *yuv_palette, USHORT palette_size);

#endif /* _PALETTE_H_ */
#endif /* FEATURE_DV3 */
