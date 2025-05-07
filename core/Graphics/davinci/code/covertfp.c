
/***************************************************************************
Add Copyright information
File Name: cdifp.c
Description: It contains the entire functions specific to Covert FP on CDI platform.
Author: Sindhura
Module/Component: Graphics
Date: 03-01-2011
****************************************************************************/
#include<blitter.h>
#include "type.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "covertfp.h"
#include "plane.h"
#include "davinciapi_type.h" 
#include "davinciapi.h" /* BlitMode */

#define COVERT_FP_WIDTH (720)   /* ToDo: CovertFP will not work with HD to SD downscale switch */
#define COVERT_FP_HEIGHT (2)

OS_EVENT *fingerprintSem = NULL;
static FingerprintData fpData = {0,0,0,0,NULL,0,0,0,0,NULL};
static DavinciCanvas *destCanvas = NULL;
static void *fpPlaneID = NULL;

static void fingerprintSemPend(void);
static void fingerprintSemPost(void);
static void *createCovertFPPlane(void);




void fingerprint_init(void * tag, uint16_t x, uint16_t y, uint16_t w, uint16_t h, hDavinciCanvas fingerprintCanvas, uint8_t showOnFullscreenOSD)
{
    DBG((CVR_API, MOD_STT, "fingerprint_init Entry tag =%d x=%d y=%d width=%d height =%d fingerprintCanvas =%x ",tag,x,y,w,h,fingerprintCanvas));
    fingerprintSemPend();
    fpData.dataStart = (uint8_t *)fingerprintCanvas;
    fpData.tag = tag;
    fpData.x = x;
    fpData.y = y;
    fpData.w = w;
    fpData.h = h;
    fpData.showOnFullscreenOSD = showOnFullscreenOSD;
    fpData.initialised = TRUE;

    if (destCanvas == NULL || fpPlaneID == NULL)
    {
        /* First FP, create destination plane and canvas */
        fpPlaneID = createCovertFPPlane();
        daVinci2D_CreateCanvas( "COVERT_FP", 0, 0, COVERT_FP_WIDTH, COVERT_FP_HEIGHT, &destCanvas);
        if (destCanvas == NULL || fpPlaneID == NULL)
        {
             DBG((CVR_FTL, MOD_STT, "fingerprint_init dest canvas(canvas = %p) or plane creation(fpPlaneID= %p) failed", destCanvas, fpPlaneID));
        }
    }
    fingerprintSemPost();
    DBG((CVR_API, MOD_STT, "fingerprint_init Exit"));
}
void fingerprint_show(uint8_t show)
{
    DavinciCanvas *srcCanvas = NULL;
   

    DBG((CVR_API, MOD_STT, "fingerprint_show Entry show =%d",show));
    fingerprintSemPend();
    if (fpData.initialised != TRUE || destCanvas == NULL )
    {
        return;
    }
    
    if (show == TRUE)
    {

        srcCanvas = (DavinciCanvas*)fpData.dataStart;
        daVinci2D_Blit(destCanvas, 0, 0, COVERT_FP_WIDTH - 1, COVERT_FP_HEIGHT -1,
                                srcCanvas, 0, 0, COVERT_FP_WIDTH -1, COVERT_FP_HEIGHT-1,
                                0, BLITMODE_TRANSPARENT_BLEND);
        DavinciPlane_SetVisibility(fpPlaneID, TRUE);
       
    }
    else
    {
         DavinciPlane_SetVisibility(fpPlaneID, FALSE);
         daVinci2D_ClearRect(destCanvas, 0, 0, COVERT_FP_WIDTH, COVERT_FP_HEIGHT);
    }
    fingerprintSemPost();
    DBG((CVR_API, MOD_STT, "fingerprint_show Exit"));
}

void fingerprint_deinit(TAG tag)
{
    DBG((CVR_API, MOD_STT, "fingerprint_deinit Entry tag = %d",tag));
    fingerprintSemPend();
    if (fpData.tag == tag)
    {
        fingerprint_show(FALSE);
        /*resetting the fpData structure*/
        fpData.initialised = FALSE;
        fpData.x = 0;
        fpData.y = 0;
        fpData.w = 0;
        fpData.h = 0;
        fpData.showOnFullscreenOSD = 0;
        fpData.dataStart = NULL;
        fpData.tag = NULL;
    }
     if (destCanvas != NULL)
     {
         daVinci2D_DestroyCanvas(&destCanvas);
     }
     if (fpPlaneID != NULL)
     {
         DavinciPlane_Destroy(fpPlaneID);
     }
    fingerprintSemPost();
    DBG((CVR_API, MOD_STT, "fingerprint_deinit Exit"));
}
static void fingerprintSemPend(void)
{
    static BOOLEAN initialised = FALSE;
    uint8_t err = NOT_OK;
    if(initialised == FALSE)
    {
        fingerprintSem = OSSemCreate(1);
        initialised = TRUE;
    }
    OSSemPend(fingerprintSem, 30, &err);
}
static void fingerprintSemPost(void)
{
    OSSemPost(fingerprintSem);
}

static void *createCovertFPPlane()
{
    void *planeID = NULL;
    int32_t rc = ERR_DAVINCI_OK;
    DavinciPlaneParams planeParam = {0};

    planeParam.name = "COVERT_FP";
    planeParam.visible = FALSE;
    planeParam.zOrder = 1;  /* Not important as covertFP application zorder will be top most */ 
    planeParam.type = PLANE_TYPE_SURFACE;
    planeParam.color = 0;
    planeParam.globalAlpha = 255;
    planeParam.size.width = COVERT_FP_WIDTH;
    planeParam.size.height = COVERT_FP_HEIGHT; 
    planeParam.inputWindow.x = 0;
    planeParam.inputWindow.y = 0;
    planeParam.inputWindow.width = COVERT_FP_WIDTH;
    planeParam.inputWindow.height = COVERT_FP_HEIGHT;
    planeParam.outputWindow.x = 0;
    planeParam.outputWindow.y = 0;
    planeParam.outputWindow.width = COVERT_FP_WIDTH;
    planeParam.outputWindow.height = COVERT_FP_HEIGHT;
    planeParam.appID = (void *)DAVINCI_APP_ID_COVERT_FP;
    rc = DavinciPlane_Create(&planeParam, &planeID);
    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_STT, " Plane creation failed status: %d ",rc));
    }
    else
    {
        DavinciPlane_setBlitOperation( planeID,  BLITTER_OPERATION_COPY_AREA);
        DBG((CVR_MJR, MOD_STT, "%d planeID is created \n",planeID));
    }
    return planeID;
}




