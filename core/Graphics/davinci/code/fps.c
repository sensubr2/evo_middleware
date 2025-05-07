/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : 
*  Description     : 
*  Author          : MHCGraphics@nds.com
*  Module/Component: Graphics
*  Date            : 
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <string.h>
#include <ucos.h>
#include <blitter.h>
#include <common.h>
#include <surface.h>
#include "coretask.h"  
#include "davinciconfig.h"
#include "apitype.h"
#include "apigui.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "cdi_init.h"
#include "cdi_blitter.h"
#include "apigui32.h"

#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "davinciapi.h"
#include <time.h>
#include "fps.h"

#define FPS_PLANE_WIDTH  200//(1280)
#define FPS_PLANE_HEIGHT 50//(720)
extern WINDOW_MANAGER_CLIENT_ID LGClientID;

static float getTime(void);

static void *plane = NULL;
static DavinciCanvas *canvas = NULL;

int32_t FPS_createPlane(void)
{
    int32_t status = ERR_DAVINCI_OK;
    DavinciPlaneParams planeParams = {0};
    DavinciFont *font;

    DBG((CVR_API, MOD_FPS, ">>> FPS_createPlane ENTRY "));
    
    planeParams.globalAlpha = 255;

    planeParams.inputWindow.x       = 0;
    planeParams.inputWindow.y       = 0;
    planeParams.inputWindow.width   = FPS_PLANE_WIDTH;
    planeParams.inputWindow.height  = FPS_PLANE_HEIGHT;

    planeParams.outputWindow.x      = 0;
    planeParams.outputWindow.y      = 0;
    planeParams.outputWindow.width  = FPS_PLANE_WIDTH;
    planeParams.outputWindow.height = FPS_PLANE_HEIGHT;

    planeParams.size.width          = FPS_PLANE_WIDTH;
    planeParams.size.height         = FPS_PLANE_HEIGHT;

    planeParams.visible = TRUE;
    
    planeParams.zOrder  =  100;
    planeParams.name    = (UBYTE *)"FPS_PLANE";

    planeParams.appID   = (void *)DAVINCI_APP_ID_IPC_CLIENT;//(void *)DAVINCI_APP_ID_ONSCREEN;
    planeParams.type    = PLANE_TYPE_SURFACE;

    status = DavinciPlane_Create(&planeParams, &plane);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: DavinciPlane_Create() failed rc = %x",status));
        goto exit;
    }              

    int width = FPS_PLANE_WIDTH;
    int height = (FPS_PLANE_HEIGHT == 720?FPS_PLANE_HEIGHT-4:FPS_PLANE_HEIGHT);
   
    status = daVinci3_CreateCanvas(LGClientID, "FPS_PLANE", 0, 0 , width, height,(void**) &canvas);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_CreateCanvas() failed rc = %x",status));
        goto exit;
    } 

    status = daVinci3_CreateFont(LGClientID,(uint16_t*)"helvetica",20 ,(void**)&font);    
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_CreateCanvas() failed rc = %x",status));
        goto exit;
    } 
    
    status = daVinci3_SetFont(LGClientID, canvas, font);    
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_SetFont() failed rc = %x",status));
        goto exit;

    } 
    
    status = daVinci3_SetTextColorARGB(LGClientID, canvas, 0xFFFF0000);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_SetTextColorARGB() failed rc = %x",status));
        goto exit;

    } 
    
    status = daVinci3_SetTextBackColorARGB(LGClientID, canvas, 0xFFFF0FFF);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_SetTextColorARGB() failed rc = %x",status));
        goto exit;
    } 

    exit:
    if (status != ERR_DAVINCI_OK)
    {
        if(NULL != plane)
        {
            status = DavinciPlane_Destroy(plane);
            if(ERR_DAVINCI_OK == status)
            {
                status = daVinci3_DestroyCanvas(LGClientID,(void**) &canvas);
                if(ERR_DAVINCI_OK != status)
                {
                    DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: daVinci3_DestroyCanvas() failed[%x]",status));    
                }                
            }
            else
            {
                DBG((CVR_ERR, MOD_FPS, "FPS_createPlane: DavinciPlane_Destroy() failed[%x]",status));    
            }
        }
        status = ERR_DAVINCI_FAILED;
    }        

    DBG((CVR_API, MOD_FPS,"<<<FPS_createPlane EXIT with status[%x]",status));
    return status;
}

int32_t FPS_destroyPlane(void)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_FPS, ">>> FPS_destroyPlane ENTRY "));
    
    if(NULL != plane)
    {
        status = DavinciPlane_Destroy(plane);
        if(ERR_DAVINCI_OK == status)
        {
            status = daVinci3_DestroyCanvas(LGClientID,(void**) &canvas);
            if(ERR_DAVINCI_OK != status)
            {
                DBG((CVR_ERR, MOD_FPS, "FPS_destroyPlane: daVinci3_DestroyCanvas() failed[%x]",status));    
            }                
        }
        else
        {
            DBG((CVR_ERR, MOD_FPS, "FPS_destroyPlane: DavinciPlane_Destroy() failed[%x]",status)); 
            status = ERR_DAVINCI_FAILED;
        }
    }   
    
    DBG((CVR_API, MOD_FPS,"<<<FPS_destroyPlane EXIT with status[%x]",status));
    return status;
}

int32_t FPS_setPlaneVisibility(BOOLEAN visibility)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_FPS, ">>> FPS_setPlaneVisibility ENTRY [%d] ",visibility));

    if(NULL != plane)
    {
        status = DavinciPlane_SetVisibility(plane,visibility);;
        if(ERR_DAVINCI_OK != status)
        {
            DBG((CVR_ERR, MOD_FPS, "FPS_setPlaneVisibility: DavinciPlane_SetVisibility() failed[%x]",status)); 
            status = ERR_DAVINCI_FAILED;
        }
    }   

    DBG((CVR_API, MOD_FPS,"<<<FPS_setPlaneVisibility EXIT with status[%x]",status));
    return status;
}

static int32_t showFPSCounter(uint8_t *string ,int32_t x, int32_t y)
{
    int32_t status = ERR_DAVINCI_OK;
    uint16_t string16[20] = { 0 };
    int width = FPS_PLANE_WIDTH;
    int height = (FPS_PLANE_HEIGHT == 720?FPS_PLANE_HEIGHT-4:FPS_PLANE_HEIGHT);
    int cnt = 0;

    if((NULL == canvas) || (NULL == string))
    {
        DBG((CVR_ERR, MOD_FPS, "printFPS:  INVALID PARAMS"));
        return ERR_DAVINCI_BADPARAM;  
    }   
    
    while(string[cnt] != '\0')
    {
        if(cnt >= 20)
        {
            break;
        }
        
        string16[cnt] = string[cnt];
        cnt++;
    }
    
    string16[cnt] = '\0';
    
    status = daVinci3_SetBrushColorARGB(LGClientID, canvas, 0x7FFFFF00);
    if(ERR_DAVINCI_OK != status)
    {
        DBG((CVR_ERR, MOD_FPS, "printFPS: daVinci3_SetBrushColorARGB() failed[%x]",status));    
    } 
    
    status = daVinci3_FillRect( LGClientID,canvas,0, 0, width, height);
    if(ERR_DAVINCI_OK != status)
    {
        DBG((CVR_ERR, MOD_FPS, "printFPS: daVinci3_FillRect() failed[%x]",status));    
    }
    
    status = daVinci3_DrawText(LGClientID, canvas, string16, x, y);
    if (status != ERR_DAVINCI_OK)
    {
         DBG((CVR_ERR, MOD_FPS, "printFPS: daVinci3_FillRect() failed[%x]",status));
    }
    
    return status;    
}


static float getTime(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    float millisec = (ts.tv_sec *1000) + (ts.tv_nsec/(1000*1000));
    return (millisec/1000);
}

void FPS_ThreadStart(FPS *fps)
{
    char string[100];
    int32_t status = ERR_DAVINCI_OK;
    
    fps->startTime = getTime();
    if(fps->prevTime == 0 )
    {
        fps->totalTime += 0;
    }
    else
    {
        fps->totalTime += fps->startTime - fps->prevTime;
    }

    if(/*(fps->frameCount >= FPS_MAX_SAMPLE_FRAMES) || */(fps->totalTime >= 1.0))
    {
        int numFramesPerSecond = fps->frameCount/(fps->totalTime);
        
        DBG((CVR_FRQ, MOD_FPS, "DAVINCI COMPOSITOR FPS[%d]",numFramesPerSecond));
        
        fps->frameCount = 0;
        fps->totalTime = 0.0f;
        fps->prevTime = 0.0f;
        
        snprintf(string, 100, "%s%d","FPS :: ", numFramesPerSecond);
        status = showFPSCounter(string , 50,10);
        if (status != ERR_DAVINCI_OK)
        {
           DBG((CVR_ERR, MOD_FPS, "FPS_ThreadStart: printFPS() failed[%x]",status));
        }
    }        
}

void FPS_ThreadEnd(FPS *fps)
{
    fps->frameCount++;
    fps->prevTime = fps->startTime;
}

void FPS_BlockStart(FPS *fps)
{
    fps->startTime = getTime();       
}

void FPS_BlockEnd(FPS *fps, char *str)
{
    fps->frameCount++;
    fps->diffTime = getTime()- fps->startTime;
    fps->totalTime += fps->diffTime;
    
    if(fps->frameCount >= FPS_MAX_SAMPLE_FRAMES)
    {        
        DBG((CVR_FRQ, MOD_FPS, " TIME TAKEN FOR[%s]::Avg[%.4f]MS",str,(fps->totalTime/fps->frameCount)*1000));        
        fps->frameCount = 0;
        fps->totalTime = 0.0f;
    }
}


