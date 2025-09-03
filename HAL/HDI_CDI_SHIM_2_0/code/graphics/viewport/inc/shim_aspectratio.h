/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_aspectratio.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Aspectratio component definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00874053 : Video of the Current tuned service is not properly scaled (Only half Video is seen) in the PIG window of the Menu.-v1.80
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
*/


#ifndef SHIM_ASPECTRATIO_H
#define SHIM_ASPECTRATIO_H

/* Macro to findout whether it is AVport (analog or digital) or not */
#define IS_AV_PORT(x)       ((x == DVI) || (x == HDMI) || \
                             (x == RGBHV) || (x == YPrPb) || \
                             (x == SD))

/* Macro to convert port to bit filed*/
#define AV_PORT_TO_BIT(x)   (1 << x)

 /*Aspect ratio Function Prototypes will be declared here*/

extern HDI_STATUS SHIMGetCurrentVideoAspectRatio(DEVICE_NO decoder,ASPECT_RATIOS *pCurrentVideoAspectRatio);

extern HDI_STATUS SHIM_DENC_GetViewportID(DEVICE_NO decoder, AV_PORT   Port_p,uint8_t *pViewportId_p);

extern HDI_STATUS SHIM_VIEWPORT_GetHDViewportID(DEVICE_NO decoder, uint8_t *pHDViewportId_p);
#ifndef ASPECT_RATIO_REFACTORING				
extern HDI_STATUS SHIM_AspectRatioSetup(void);
#endif /*ASPECT_RATIO_REFACTORING*/

#endif /* SHIM_ASPECTRATIO_H */


