/* *****************************************************************************
*  Copyright (c) 2009  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        :  daVinci CDI
*  Task/Module Name    :  daVinci Graphics Library for CDI Builds
*  Description		   :  Creates and control OSDFlipTask for performing viewport flip operation
*                           asynchronously, when requested from OSDRefreshTask
*  File Name           :  osdflip.c
*  Author              :  barathirajab
*  Originated          :
*
********************************************************************************

/**********************************************INCLUDES************************/
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <ucos.h>
#include "coretask.h"  /* For driver_sync_sem */
#include "apitype.h" /* STATUS */
#include "time.h"
#include <fcntl.h>
#include <errno.h>
#include <surface.h>
#include <viewport.h>
#include <blitter.h>
#include <common.h>

#include "cdi_blitter.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "cdi_init.h"
#include "cdi_surface.h"
#include "genutil.h"
#include "osdflip.h"
#include "davinci_compositor.h"
/******************************DEFINES*****************************************/
/*
 * Since OSDRefreshTask has to be lower priority than OSDFlipTask,
 * OSDRefreshTask is set with 89 and made OSDRefreshTask with priority 88
 */
#define OSD_FLIP_TASK_PRIORITY        (88)

#define OSD_FLIP_TASK_STACK_SIZE      (2048) /* CORE_BASIC_STACK_SIZE - mhcore's default stack size */

/***************************STATIC VARIABLES***********************************/

static BOOLEAN bEnableHDOSDFlip = FALSE;
static ULONG f_taskOSDFlipStack[OSD_FLIP_TASK_STACK_SIZE/sizeof(uint32_t)];
static OS_EVENT *f_flipLockSem = NULL;
static OS_EVENT *f_surfaceLockSem = NULL;
static uint8_t f_surfaceId = CDI_INVALID;
static ULONG f_flipEnableCount = 0;
/***************************STATIC VARIABLES END*******************************/

/*****************************FUNCTION PROTOTYPES************************/
static void osdFlipTask(void *p);
/***************************** FUNCTION PROTOTYPES END************************/
BOOLEAN CDIFLIP_isHDOSDFlipEnabled(void)
{
    return bEnableHDOSDFlip;
}
/*
 * Creates a task for performing viewport flip operation
 * asynchronously, when requested from OSDRefreshTask
 */
int32_t OSDFlip_InitTask(void)
{
    OS_STATUS err = OS_NO_ERR;
    int32_t status = ERR_DAVINCI_FAILED;

    err = OSAddTask(
                osdFlipTask,
                OSD_FLIP_TASK_PRIORITY,
                (ULONG*)f_taskOSDFlipStack,
                OSD_FLIP_TASK_STACK_SIZE);

    if(err == OS_NO_ERR)
    {
        /* semaphore which is used by OSDRefreshTask to signal OSDFlip task to trigger flip*/
        f_flipLockSem = OSSemCreate(0);

        if(f_flipLockSem != NULL)
        {
            /* semaphore which is used by OSDFlip to signal OSDRefresh task that flip has happened
             * and the primaryHD_1 is free to touch */
            f_surfaceLockSem  =  OSSemCreate(1);

            if(f_surfaceLockSem != NULL)
            {
                DBG((CVR_MJR, MOD_DAL, "osdfliptask.c:: osdFlipInitTask Success\n"));
                status = ERR_DAVINCI_OK;
            }
        }
    }

    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "osdfliptask.c:: osdFlipInitTask->OSAddTask() Failed err[%d]\n", err));
    }

    return status;
}

/*
 * Issues surface attach request for HDOSD viewport, which would happen asynchronously
 */
void OSDFlip_RequestFlip(int8_t surfaceId)
{
    f_surfaceId = surfaceId;
    OSSemPost(f_flipLockSem);
}

/*
  * signal refresh about the flip completion
 */
void OSDFlip_WaitForFlipResponse(void)
{
    uint8_t error = OS_NO_ERR;
    OSSemPend(f_surfaceLockSem,0,&error);
}

/*
 * This is post made to reset the wait for flip count, on error case
 */
void OSDFlip_NullifyWaitForFlipResponse(void)
{
    OSSemPost(f_surfaceLockSem);
}

/********************************PRIVATE FUNCTIONS*****************************/

/*
 * osdFlipTask - Does viewport flip on OSDRefresh task request.
 */
static void osdFlipTask(void *p)
{
    int32_t status = OS_NO_ERR;
    ViewportAttach viewportAttach = {0};

    DBG((CVR_MJR, MOD_DAL, "osdFlipTask start \n" ));

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, (uint8_t*)&status);
    OSSemPost(driver_sync_sem);
#ifdef GRAPHICS_SET_CPU_AFFINITY_TO_OSDREFRESH_TASK /* setting the affinity of OSDFlip task as RefreshTask*/
    OSThreadSetAffinity(GRAPHICS_SET_CPU_AFFINITY_TO_OSDREFRESH_TASK);
#endif
    for(;;)
    {
        /* wait for flip request to come */
        OSSemPend(f_flipLockSem,0,(uint8_t*)&status);

        /* flip surface */
        viewportAttach.flipFlag = VIEWPORT_FLIP_WAIT; /*VIEWPORT_FLIP_NONE |VIEWPORT_FLIP_ON_NEXT_VSYNC*/
        viewportAttach.surfaceId = f_surfaceId;
        cdi_viewportLock(0);

        status = ioctl(
                    CDIGetHDOSDViewportFD(),
                    VIEWPORT_ATTACH_SURFACE,
                    &viewportAttach);
        cdi_viewportUnLock();

        if(status == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "osdFlip.c: VIEWPORT_ATTACH_SURFACE surID[%d] errno[%d]",
                                    viewportAttach.surfaceId,
                                    errno));
        }

        /* signal refresh about the flip completion */
        OSSemPost(f_surfaceLockSem);
    }
}

void enableHDOSDFlip(void)
{
    DavinciRect tempRect = {0};

    f_flipEnableCount++;
    if(bEnableHDOSDFlip == FALSE)
    {
        tempRect.x =0;
        tempRect.y = 0;
        tempRect.width = osdresolution_getInputScreenWidth();
        tempRect.height = osdresolution_getInputScreenHeight();
        CDI_Update_DirtyRect(tempRect);
        /*Clear the Detached primary surface at the end of flip, so that  once next flip is enabled there are no residuals of current flip*/
        clearPrimaryHDBuffEx1OutputSurfaceRect(0, 0, osdresolution_getOutputScreenWidth(), osdresolution_getOutputScreenHeight());
        bEnableHDOSDFlip = TRUE;
    }
}

void disableHDOSDFlip(void)
{
    if(bEnableHDOSDFlip == TRUE)
    {
        f_flipEnableCount--;
        if(f_flipEnableCount == 0)
        {
        bEnableHDOSDFlip = FALSE;
        /* Reset prev dirty rect on flip disable */
        resetPrevBBDirtyRect();
        }
    }
}


