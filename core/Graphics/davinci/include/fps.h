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
*  Task/Module Name    :  Davinci
*  File Name           :fps.h
*  Description         :  Interface to define macros for showing fps 
*  Author              :  Ruchi Gupta
*  Originated          :
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
***************************************************************************************/
#ifndef FPS_H_INCLUDED
#define FPS_H_INCLUDED

#define FPS_MAX_SAMPLE_TIME     (5) //prints FPS for every 5 seconds
#define FPS_MAX_SAMPLE_FRAMES   150//(150) //prints FPS for every 1000 frames

typedef struct _fps
{
    float startTime;
    float prevTime;
    int frameCount;
    float totalTime;
    float diffTime;
}FPS;

int32_t FPS_createPlane(void);
int32_t FPS_destroyPlane(void);
int32_t FPS_setPlaneVisibility(BOOLEAN visibility);
void FPS_ThreadStart(FPS *fps);
void FPS_ThreadEnd(FPS *fps);
void FPS_BlockStart(FPS *fps);
void FPS_BlockEnd(FPS *fps, char *str);


#endif  

