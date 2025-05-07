/* *******************************************************************************************************
*  Copyright (c) 2009  : NDS Ltd. 
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************************
*
*  Project Name        :  daVinci CDI
*  Task/Module Name    :  daVinci Graphics Library for CDI Builds
*  Description		   :  Interface header for OSDFLIP module
*  File Name           :  osdflip.h
*  Author              :  barathirajab 
*  Originated          :  
*
***********************************************************************************************************/
#ifndef OSDFLIP_H_INCLUDED
#define OSDFLIP_H_INCLUDED

/*
 * Creates a task for performing viewport flip operation 
 * asynchronously, when requested from OSDRefreshTask
 */
int32_t OSDFlip_InitTask(void);

/*
 * Issues surface attach request for HDOSD viewport, which would happen async
 */
void OSDFlip_RequestFlip(int8_t surfaceId);

/*
 * signal refresh about the flip completion
 */
void OSDFlip_WaitForFlipResponse(void);

/*
 * This is post made to reset the wait for flip count, on error case
 */
void OSDFlip_NullifyWaitForFlipResponse(void);


extern void enableHDOSDFlip(void);

extern void disableHDOSDFlip(void);

extern BOOLEAN CDIFLIP_isHDOSDFlipEnabled(void);

#endif

