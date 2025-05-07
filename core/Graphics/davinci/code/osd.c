/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: OSD.c,v 1.10 2005/08/22 11:03:04 james Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciglob.h"

#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "dal_flip.h"
#include "dal_surface.h"
#include "davincidriver_proc.h"
#include "genutil.h"
#include "osd.h"
#include "plane.h"

#define __MIN(a,b)		( (int)(a) < (int)(b) ? (a) : (b) )
#define __MAX(a,b)		( (int)(a) > (int)(b) ? (a) : (b) )


/* ************************************************************************* */
int32_t ReConfigureCDISurface(USHORT width,USHORT height);


/* ************************************************************************ */



DavinciDriver davinciDriver_anim;


DavinciDriver davinciDriver_osd1;
DavinciDriver davinciDriver_osd1_offscreen;

DavinciDriver davinciDriver_osd2;
DavinciDriver davinciDriver_osd2_offscreen;

/* compatibility */
DavinciDriver davinciDriver_onscreen;
DavinciDriver davinciDriver_offscreen;

DavinciDriver davinciDriver_shadow;

int32_t	davinciDriver_anim_max_width;
int32_t	davinciDriver_anim_max_height;

int32_t	davinciDriver_onscreen_max_width;
int32_t	davinciDriver_onscreen_max_height;
int32_t	davinciDriver_offscreen_max_width;
int32_t	davinciDriver_offscreen_max_height;




static CDISurface osd1_anim;
static CDISurface osd1_p0;
static CDISurface osd1_p1;

static CDISurface osd2_p0;
static CDISurface osd2_p1;

static CDISurface *anim_active = &osd1_anim;
static CDISurface *osd1_active = &osd1_p0;
static CDISurface *osd1_inactive = &osd1_p1;


static CDISurface *osd2_active = &osd2_p0;
static CDISurface *osd2_inactive = &osd2_p1;

int32_t BytesPerPixel1( void );
uint32_t GetPixelFormat1( void );



#define SD_OSD_ONSCREEN              (0) /* CDI OSD Surface 0 as the ONSCREEN Surface  */
#define SD_OSD_OFFSCREEN             (1) /* CDI OSD Surface 1 as the OFFSCREEN Surface */
/* First 'N' entries much match above structure, since it's type cast */
typedef struct tagShadowDriverData
{
	COMMON_DRIVER_DATA_FIELDS
	/* up to this point, a copy of ScreenDavinciDriverData */
	uint16_t					reserved;
	int16_t						*dirty[2];
	int32_t						minDirtyY;
	int32_t						maxDirtyY;
} ShadowDriverData;


extern int8_t GenUtil_GetSystemPixelFormat(void);
extern CDISurface* getSurface(DavinciDriver *driver);
static int32_t onscreenPlaneFlip(void);
/* ************************************************************************ */

static
int32_t UnLock( DavinciCanvas *canvas )
{
    
    CDISurface *cdi = (CDISurface *)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DV3, "UnLock"));
    CDISurface_generic_updated(cdi);
    DBG((CVR_API, MOD_DV3, "UnLock - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Lock( DavinciCanvas *canvas )
{
    DBG((CVR_API, MOD_DV3, "Lock"));
    DBG((CVR_API, MOD_DV3, "Lock - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Onscreen_UnLock( DavinciCanvas *canvas )
{

    CDISurface *cdi = (CDISurface *)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DV3, "Onscreen_UnLock"));
    if(canvas->driverData->dirtyRect.width != 0)
    {
         CDI_Update_DirtyRect(canvas->driverData->dirtyRect);
         CDISurface_generic_updated(cdi);
         
    }
    cdi_refreshUnLock();

    DBG((CVR_API, MOD_DV3, "Onscreen_UnLock - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Onscreen_Lock( DavinciCanvas *canvas )
{
    DBG((CVR_API, MOD_DV3, "Onscreen_Lock"));

    cdi_refreshLock(0);

    DBG((CVR_API, MOD_DV3, "Onscreen_Lock - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}



/* ************************************************************************ */

static
int32_t Anim_Lock(DavinciCanvas *canvas)
{
    return 0;
}

/* ************************************************************************ */

static
int32_t Anim_Unlock(DavinciCanvas *canvas)
{
    return 0;
}


/* ************************************************************************ */

static
int32_t Destroy( DavinciCanvas *canvas )
{
	daVinciHEAP_free( canvas->driverData );
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

uint32_t GetPixelFormat1( void )
{
    uint32_t OSD_Format;
    daVinci2D_GetOSDFormat(&OSD_Format);
    return OSD_Format;
}

static
uint32_t GetPixelFormat2( void )
{
	return osd2_p0.pixelFormat;
}

/* ************************************************************************ */


int32_t BytesPerPixel1( void )
{
    return daVinci2D_GetBytesPerPixel(GetPixelFormat1());
}

static
int32_t BytesPerPixel2( void )
{
	return osd2_p0.bytes_per_pixel;
}
/* ************************************************************************ */
int32_t CreateCanvas(uint32_t ddsize, CDISurface *cdi, DavinciCanvas *canvas,
                     int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t rc = ERR_DAVINCI_SCREENSIZE;

    if(x >= 0 && y >= 0 && w >= 0 && h >= 0 &&
       (x + w) <= cdi->pixWidth && (y + h) <= cdi->pixHeight)
    {
        canvas->driverData =
            daVinciHEAP_allocate(ddsize, DAVINCI_HEAP_USER_CANVAS_DRIVER);
        if ( canvas->driverData == NULL )
        {
            DBG((CVR_ERR, MOD_DV3, "CreateCanvas: OSD: failed to allocate driver data struct"));
            rc = ERR_DAVINCI_NOMEM;
        }
        else
        {
            memset(canvas->driverData, 0 ,ddsize);
            canvas->driverData->x = x;
            canvas->driverData->y = y;
            canvas->driverData->width = w;
            canvas->driverData->height = h;
            canvas->driverData->implementationData = cdi;
            canvas->driverData->readLine = NULL;
            canvas->driverData->readCache = NULL;
            canvas->driverData->getPointerCount = 0;
            canvas->driverData->referenceCount= 1;
            canvas->driverData->lockCount = 0;
            rc = ERR_DAVINCI_OK;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3, "CreateCanvas: failed ERR_DAVINCI_SCREENSIZE [%d %d %d %d] cdi->pixWidth %d, cdi->pixHeight %d", x,y,w,h,cdi->pixWidth, cdi->pixHeight));
    }
    return rc;
}

static
int32_t osd1_onCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                      int32_t w, int32_t h)
{
	return CreateCanvas(sizeof(DavinciDriverData), osd1_active, canvas,
                        x, y, w, h);
}

static
int32_t anim_Create(DavinciCanvas *canvas, int32_t x, int32_t y,
                      int32_t w, int32_t h)
{
	return CreateCanvas(sizeof(DavinciDriverData), anim_active, canvas,
                        x, y, w, h);
}

static
int32_t osd1_offCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                       int32_t w, int32_t h)
{
	return CreateCanvas(sizeof(DavinciDriverData), osd1_inactive, canvas,
                        x, y, w, h);
}

static
int32_t osd2_onCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                      int32_t w, int32_t h)
{
	return CreateCanvas(sizeof(DavinciDriverData), osd2_active, canvas,
                        x, y, w, h );
}

static
int32_t osd2_offCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                       int32_t w, int32_t h)
{
	return CreateCanvas(sizeof(DavinciDriverData), osd2_inactive, canvas,
                        x, y, w, h);
}


static
int32_t onCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                 int32_t w, int32_t h)
{
	int32_t rc = osd1_onCreate(canvas, x, y + 4, w, h);
    if(rc == ERR_DAVINCI_OK)
        canvas->driver = &davinciDriver_osd1;
    return rc;
}

static
int32_t animCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                 int32_t w, int32_t h)
{
    int32_t rc = anim_Create(canvas, x, y , w, h);
    if(rc == ERR_DAVINCI_OK)
        canvas->driver = &davinciDriver_anim;
    return rc;
}

static
int32_t offCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                  int32_t w, int32_t h)
{
	int32_t rc = osd1_offCreate(canvas, x, y + 4, w, h);
    if(rc == ERR_DAVINCI_OK)
        canvas->driver = &davinciDriver_osd1_offscreen;
    return rc;
}

static
int32_t osd1_enable(BOOLEAN enable)
{
    return CDISurface_generic_enable(osd1_active, enable);
}

static
int32_t osd2_enable(BOOLEAN enable)
{
    return CDISurface_generic_enable(osd2_active, enable);
}





/* ************************************************************************ */

static
int32_t Disconnect( void )
{
	CDISurface_finalize(&osd1_p0);
	CDISurface_finalize(&osd1_p1);
	CDISurface_finalize(&osd2_p0);
	CDISurface_finalize(&osd2_p1);

	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

 int32_t
ConnectSurface(DavinciDriver *drv, CDISurface *cdi, int32_t w, int32_t h,
               int idx)
{
    int32_t rc = CDISurface_new(cdi, w, h, idx);
	
    if((rc == ERR_DAVINCI_OK) || (rc == ERR_DAVINCI_NOACCESS)) {
        CDISurface_generic_setInputWindow(cdi, 0, 0, w, h);
        CDISurface_generic_setOutputWindow(cdi, 0, 0, w, h);
        CDISurface_generic_setMixWeight(cdi, cdi->globalAlphaMax);
        drv->pfRegisterPalette = CDISurface_proc_RegisterPalette(cdi);
        drv->pfToDriverColor = CDISurface_proc_ToDriverColor(cdi);
        drv->pfToARGBColor = CDISurface_proc_FromDriverColor(cdi);
    }

    if(rc == ERR_DAVINCI_OK) {
        drv->pfFill2D = CDISurface_proc_Fill2D(cdi);
        drv->pfWriteScanLine8BPP = CDISurface_proc_Write8BPPScanline(cdi);
        drv->pfAdjustBrightness = CDISurface_proc_AdjustBrightness(cdi);
        drv->pfGetPointer = CDISurface_proc_GetPointer(cdi);
        drv->pfReleasePointer = CDISurface_proc_ReleasePointer(cdi);
        drv->pfWriteBackPointer = CDISurface_proc_WriteBackPointer(cdi);
        drv->pfWriteImageLine = CDISurface_proc_WriteImageLine(cdi);
        drv->pfWriteImageLineVertical = CDISurface_proc_WriteImageLineVert(cdi);
        drv->pfWriteImageLineReverse = CDISurface_proc_WriteImageLineReverse(cdi);
        drv->pfWriteImageLineVerticalReverse = CDISurface_proc_WriteImageLineVertReverse(cdi);
        drv->pfBlit = CDISurface_proc_Blit(cdi);
		drv->pfShadeRect = CDISurface_proc_ShadeRect(cdi);
        drv->pfWriteImage= (DRIVER_PROC_BLENDIMAGE)CDISurface_proc_WriteImage(cdi);
    }

    return rc;
}


static int32_t
OSDConnect(int32_t w, int32_t h)
{
    int32_t rc;

    DBG((CVR_MJR, MOD_DV3, "OSDConnect(%d, %d)", w, h));
    osd1_p0.surfaceIdx = OSD1_P0_INDEX;
#ifdef HDI_IMPLEMENTATION  
    rc = ConnectSurface(&davinciDriver_osd1, &osd1_p0, w, h, OSD1_P0_INDEX);
    rc = ConnectSurface(&davinciDriver_osd1_offscreen, &osd1_p1, w, h, OSD1_P1_INDEX);
    rc = ConnectSurface(&davinciDriver_osd2, &osd2_p0, w, h, OSD2_P0_INDEX);
    rc = ConnectSurface(&davinciDriver_osd2_offscreen, &osd2_p1, w, h, OSD2_P1_INDEX);
    davinciDriver_onscreen = davinciDriver_osd1;
    davinciDriver_onscreen.ansiName = (uint8_t *)"VISIBLE_SCREEN";
    davinciDriver_onscreen.pfCreate = onCreate;
    davinciDriver_offscreen = davinciDriver_osd1_offscreen;
    davinciDriver_offscreen.ansiName = (uint8_t *)"OFF_SCREEN";
    davinciDriver_offscreen.pfCreate = offCreate;
    CDISurface_generic_enable(&osd1_p0, TRUE);
    davinciDriver_onscreen_max_width    = osd1_p0.pixWidth;
    davinciDriver_onscreen_max_height  = osd1_p0.pixHeight;
    davinciDriver_offscreen_max_width  = osd1_p1.pixWidth;
    davinciDriver_offscreen_max_height =  osd1_p1.pixHeight;
    CDISurface_generic_enable(&osd2_p0, TRUE);
#endif    
    rc = ConnectSurface(&davinciDriver_anim, &osd1_anim, w, h, ANIM_INDEX);

    davinciDriver_anim.ansiName = (uint8_t *)"ANIM";
    davinciDriver_anim.pfCreate = animCreate;
    CDISurface_generic_enable(&osd1_anim, TRUE);
    davinciDriver_anim_max_width    = osd1_anim.pixWidth;
    davinciDriver_anim_max_height  = osd1_anim.pixHeight;

#ifdef DAVINCI_SHADOW_OSD
    davinciDriver_shadow.pfToDriverColor =
    CDISurface_proc_ToDriverColor(&osd1_p0);
    davinciDriver_shadow.pfToARGBColor =
    CDISurface_proc_FromDriverColor(&osd1_p0);
    davinciDriver_shadow.pfGetPointer = CDISurface_proc_GetPointer(&osd1_p0);
    davinciDriver_shadow.pfReleasePointer =
    CDISurface_proc_ReleasePointer(&osd1_p0);
    davinciDriver_shadow.pfWriteBackPointer =
    CDISurface_proc_WriteBackPointer(&osd1_p0);
#endif

    return rc;
}

/* ************************************************************************ */
/*CQ: 277203 Screen Flip Change for DBS.*/

int32_t ScreenFlip( DavinciCanvas *list_head )
{
    int32_t rc = ERR_DAVINCI_OK;
#ifdef GRAPHICS_TWO_SURFACE_MODEL
    void *temp = NULL;
#endif    
#ifdef GRAPHICS_TWO_SURFACE_MODEL
    int32_t i  = 0;
    int32_t height = MAX_SCANLINES;
#endif
#ifdef CDI_IMPLEMENTATION
    cdi_refreshLock(0);
    rc = onscreenPlaneFlip();
#else
    hdiTransition_Lock(0);
#ifdef GRAPHICS_TWO_SURFACE_MODEL
    for(i = 0; i< height; i++)
    {
        temp = osd1_active->mem[i];
        osd1_active->mem[i] = osd1_inactive->mem[i];
        osd1_inactive->mem[i]= temp;

    }
	
#else
    {
        CDISurface tempSurfacePtr = {0};
        memcpy((void*)&tempSurfacePtr, (void*)osd1_active, sizeof(CDISurface));
        memcpy((void*)osd1_active, (void*)osd1_inactive, sizeof(CDISurface));
        memcpy((void*)osd1_inactive, (void*)&tempSurfacePtr, sizeof(CDISurface));
	}
#endif
#endif

    hdiBlt_Lock(0);
    /* COMMON FUNCTION in cdi.c, cdi_hd.c and hdi.c */
    rc |= CDIScreen_Flip();

    hdiBlt_UnLock();
#ifdef CDI_IMPLEMENTATION
    cdi_refreshUnLock();
#else
    hdiTransition_UnLock();
#endif
    return rc;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : swapCanvasScreenReference                                                                                        *
 *                                                                                                                              *
 *  Description   : This function swaps the memory reference of on/off screen 
                    canvas respectively. 
                    There is no need to change the driver instances since both on/off screen 
                    canvas refer to same Driver functions  
                                                                                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  DavinciCanvas *canvasList    :   List of active canvases                                                *
 *                                                                                                                              *
 *  Returns       : Returns void                                                                                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 




/* ***************************************************************************

  Customplane Interface definitions

*************************************************************************** */
/* TODOU:#define DRIVER_TYPE "OVERLAY_ON"--got from DavinciPlaneCreate function
#define DRIVER_TYPE "OVERLAY_ON"

#if 0 */




/* ***************************************************************************

  HAL Interface definitions

*************************************************************************** */
DavinciDriver davinciDriver_anim = {
    (uint8_t*)"ANIM",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_ANIMATION,
    OSDConnect,
    Disconnect,
    BytesPerPixel1,
    GetPixelFormat1,
    NULL,         /* ScreenFlip */
    NULL,         /* RegisterPalette -- filled on connect */
    animCreate,
    Destroy,
    Anim_Lock,
    Anim_Unlock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    osd1_enable,  /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,         /* pfBlit */
    NULL,         /* pfAdjustBrightness */
    NULL,         /* pfMove */
    NULL,         /* pfShadeRect */
    NULL,         /* pfWriteImage */
};


DavinciDriver davinciDriver_osd1 = {
    (uint8_t*)"OSD1",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_ONSCREEN,
    OSDConnect,
    Disconnect,
    BytesPerPixel1,
    GetPixelFormat1,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    osd1_onCreate,
    Destroy,
    Onscreen_Lock,
    Onscreen_UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    osd1_enable,  /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */
};

DavinciDriver davinciDriver_osd1_offscreen = {
    (uint8_t*)"OSD1_OFFSCREEN",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_OFFSCREEN,
    OSDConnect,
    Disconnect,
    BytesPerPixel1,
    GetPixelFormat1,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    osd1_offCreate,
    Destroy,
    Lock,
    UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    osd1_enable,  /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */
};

DavinciDriver davinciDriver_osd2 = {
    (uint8_t*)"OSD2",
    DRIVER_MODE_EXCLUSIVE ,
    DRIVER_TYPE_ONSCREEN,
    OSDConnect,
    Disconnect,
    BytesPerPixel2,
    GetPixelFormat2,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    osd2_onCreate,
    Destroy,
    Lock,
    UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    osd2_enable,  /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */
};

DavinciDriver davinciDriver_osd2_offscreen = {
    (uint8_t*)"OSD2_OFFSCREEN",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_OFFSCREEN,
    OSDConnect,
    Disconnect,
    BytesPerPixel2,
    GetPixelFormat2,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    osd2_offCreate,
    Destroy,
    Lock,
    UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    osd2_enable,  /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */

};

DavinciDriver davinciDriver_onscreen = {
    (uint8_t*)"VISIBLE_SCREEN",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_ONSCREEN,
    OSDConnect,
    Disconnect,
    BytesPerPixel1,
    GetPixelFormat1,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    onCreate,
    Destroy,
    Onscreen_Lock,
    Onscreen_UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    NULL,         /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */

};

DavinciDriver davinciDriver_offscreen = {
    (uint8_t*)"OFF_SCREEN",
    DRIVER_MODE_EXCLUSIVE,
    DRIVER_TYPE_OFFSCREEN,
    NULL,
    NULL,
    BytesPerPixel1,
    GetPixelFormat1,
    ScreenFlip,
    NULL,         /* RegisterPalette -- filled on connect */
    offCreate,
    Destroy,
    Lock,
    UnLock,
    NULL,         /* ToDriverColor -- filled on connect() */
    NULL,         /* FromDriverColor -- filled on connect() */
    NULL,         /* Fill2D -- filled on connect() */
    NULL,         /* WriteScanLine8BPP -- filled on connect() */
    NULL,         /* GetPointer -- filled on connect() */
    NULL,         /* ReleasePointer -- filled on connect() */
    NULL,         /* WriteBackPointer -- filled on connect() */
    NULL,         /* WriteImageLine -- filled on connect() */
    NULL,         /* WriteImageLineVertical -- filled on connect() */
    NULL,         /* WriteImageLineReverse -- filled on connect() */
    NULL,         /* WriteImageLineVerticalReverse -- filled on connect() */
    NULL,         /* pfEnable */
    NULL,         /* pfGetEnableStatus */
    NULL,         /* pfSetMixWeight */
    NULL,         /* pfGetMixWeight */
    NULL,         /* pfSetInputWindow */
    NULL,         /* pfGetInputWindow */
    NULL,         /* pfSetOutputWindow */
    NULL,         /* pfGetOutputWindow */
    NULL,         /* pfGetDimensions */
    NULL,         /* pfSync */
    NULL,         /* pfDecodeIFrame */
    NULL,		  /* pfBlit */
	NULL,		  /* pfAdjustBrightness */
	NULL, 		  /* pfMove */
	NULL,		  /* pfShadeRect */
    NULL,         /* pfWriteImage */

};




#ifdef DAVINCI_SHADOW_OSD
/* ***************************************************************************

  Shadow HAL Driver - A superclass of OFF_SCREEN

*************************************************************************** */

static
void shadowMarkDirty( ShadowDriverData *dd, int32_t x, int32_t y,
					  int32_t width, int32_t height )
{
	width = x + width - 1;
	height = y + height - 1;

	dd->minDirtyY = __MIN( dd->minDirtyY, y );
	dd->maxDirtyY = __MAX( dd->maxDirtyY, height );
	while ( y <= height )
	{
		dd->dirty[0][y] = __MIN( dd->dirty[0][y], x );
		dd->dirty[1][y] = __MAX( dd->dirty[1][y], width );
		y++;
	}
}

static
int32_t ShadowSync( DavinciCanvas *canvas )
{
	int32_t i, width;
	ShadowDriverData *dd = (ShadowDriverData*)canvas->driverData;
	for ( i = dd->minDirtyY; i <= dd->maxDirtyY; i ++ )
	{
		width = dd->dirty[1][i] - dd->dirty[0][i] + 1;
		if ( width > 0 )
		{
			CDISurface_generic_syncLine( osd1_inactive, osd1_active, i + dd->y, dd->dirty[0][i] + dd->x, width );
			dd->dirty[0][i] = 32767;
			dd->dirty[1][i] = -32768;
		}
	}
	dd->minDirtyY = (int32_t)dd->height;
	dd->maxDirtyY = (int32_t)0;
	return ERR_DAVINCI_OK;
}

static
int32_t ShadowCreate(	DavinciCanvas *canvas, int32_t x, int32_t y,
						int32_t width, int32_t height )
{
    int i;
    ShadowDriverData *s;

    CreateCanvas(sizeof(*s), osd1_inactive, canvas, x, y, width, height);
    if ( GetPixelFormat1() != GetPixelFormat2() )
    {
        DBG((CVR_ERR, MOD_DV3, "Davinci cannot provide a shadow canvas. The on and offscreen displays have different pixel formats\n"));
        daVinciHEAP_free( canvas->driverData );
        return ERR_DAVINCI_NOT_SUPPORTED;
    }

    s = (ShadowDriverData *)canvas->driverData;
    s->dirty[0] = (int16_t*)daVinciHEAP_allocate( height * sizeof(int16_t), DAVINCI_HEAP_USER_CANVAS_DRIVER );
    s->dirty[1] = (int16_t*)daVinciHEAP_allocate( height * sizeof(int16_t), DAVINCI_HEAP_USER_CANVAS_DRIVER );
    for ( i = 0; i < height; i ++ )
    {
        s->dirty[0][i] = 32767;
        s->dirty[1][i] = -32768;
    }
    s->minDirtyY = (int32_t)height;
    s->maxDirtyY = (int32_t)0;
}

static
int32_t ShadowDestroy( DavinciCanvas *canvas )
{
	if ( canvas != NULL )
	{
		ShadowDriverData *dd = (ShadowDriverData *)(canvas->driverData );
		if ( dd->dirty[0] != NULL ) daVinciHEAP_free( dd->dirty[0] );
		if ( dd->dirty[1] != NULL ) daVinciHEAP_free( dd->dirty[1] );
	}
	return davinciDriver_onscreen.pfDestroy( canvas );
}

static
int32_t ShadowFill2D( DavinciCanvas *canvas, uint32_t x, uint32_t y,
					  uint32_t width, uint32_t height, uint32_t driverColor )
{
	int32_t rc = davinciDriver_onscreen.pfFill2D( canvas, x, y, width, height, driverColor );
	shadowMarkDirty(	(ShadowDriverData*)( canvas->driverData ),
						(int32_t)x, (int32_t)y, (int32_t)width, (int32_t)height );
	return rc;
}

static
int32_t ShadowWriteScanLine8BPP( 	DavinciCanvas *canvas, uint32_t x, uint32_t y,
									void *data, uint32_t dataLen,
									uint8_t *translationTable,
									uint32_t *optionalPalette )
{
	int32_t rc = davinciDriver_onscreen.pfWriteScanLine8BPP( canvas, x, y, data, dataLen,
									translationTable, optionalPalette );
	shadowMarkDirty(	(ShadowDriverData*)(canvas->driverData),
						(int32_t)x, (int32_t)y, (int32_t)dataLen, (int32_t)1 );
	return rc;
}

static
int32_t ShadowWriteImageLine(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
								uint32_t dataLen, void *data, int32_t copyZeros,
								uint32_t replaceZeroColor )
{
	int32_t rc = davinciDriver_onscreen.pfWriteImageLine( canvas, x, y, dataLen, data, copyZeros,
								 replaceZeroColor );
	shadowMarkDirty( 	(ShadowDriverData*)(canvas->driverData),
						(int32_t)x, (int32_t)y, (int32_t)dataLen, (int32_t)1 );
	return rc;
}

static
int32_t ShadowWriteImageLineReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
										uint32_t dataLen, void *data,
										int32_t copyZeros, uint32_t replaceZeroColor )
{
	int32_t rc = davinciDriver_onscreen.pfWriteImageLineReverse( canvas, x, y, dataLen, data, copyZeros,
										replaceZeroColor );
	shadowMarkDirty( 	(ShadowDriverData*)(canvas->driverData),
						(int32_t)(x-dataLen+1), (int32_t)y,
						(int32_t)dataLen, (int32_t)1 );
	return rc;
}

static
int32_t ShadowWriteImageLineVertical(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
										uint32_t dataLen, void *data,
										int32_t copyZeros, uint32_t replaceZeroColor )
{
	int32_t rc = davinciDriver_onscreen.pfWriteImageLineVertical( canvas, x, y, dataLen, data, copyZeros,
											   replaceZeroColor );
	shadowMarkDirty( 	(ShadowDriverData*)(canvas->driverData),
						(int32_t)x, (int32_t)(y-dataLen+1),
						(int32_t)1, (int32_t)dataLen );
	return rc;
}

static
int32_t ShadowWriteImageLineVerticalReverse(	DavinciCanvas *canvas,
												uint32_t x, uint32_t y,
												uint32_t dataLen, void *data,
												int32_t copyZeros,
												uint32_t replaceZeroColor )
{
	int32_t rc = davinciDriver_onscreen.pfWriteImageLineVerticalReverse( canvas, x, y, dataLen, data, copyZeros,
				  							    replaceZeroColor );
	shadowMarkDirty( 	(ShadowDriverData*)(canvas->driverData),
						(int32_t)x, (int32_t)y, (int32_t)1, (int32_t)dataLen );
	return rc;
}

DavinciDriver davinciDriver_shadow = { (uint8_t*)"SHADOW",
		1,
		DRIVER_TYPE_UNKNOWN,
		NULL,
		NULL,
		BytesPerPixel1,
		GetPixelFormat1,
		NULL,
		NULL,
		ShadowCreate,
		ShadowDestroy,
		Lock,
		UnLock,
		NULL,							/* ToDriverColor -- filled on connect() */
	 	NULL,							/* FromDriverColor -- filled on connect() */
		ShadowFill2D,
		ShadowWriteScanLine8BPP,
		NULL,							/* GetPointer -- filled on connect() */
		NULL,							/* ReleasePointer -- filled on connect() */
		NULL,							/* WriteBackPointer -- filled on connect() */
		ShadowWriteImageLine,
		ShadowWriteImageLineVertical,
		ShadowWriteImageLineReverse,
		ShadowWriteImageLineVerticalReverse,
		NULL,				/* pfEnable */
		NULL,				/* pfGetEnableStatus */
		NULL,				/* pfSetMixWeight */
		NULL,				/* pfGetMixWeight */
		NULL,				/* pfSetInputWindow */
		NULL,				/* pfGetInputWindow */
		NULL,				/* pfSetOutputWindow */
		NULL,				/* pfGetOutputWindow */
		NULL,				/* pfGetDimensions */
		ShadowSync,			/* pfSync */
		NULL,				/* pfDecodeIFrame */
	    NULL,		  		/* pfBlit */
		NULL,		  		/* pfAdjustBrightness */
		NULL, 		  		/* pfMove */
		NULL,		  		/* pfShadeRect */
		NULL,               /* pfWriteImage */
	};
#endif

/* ************************************************************************ */

/* Balaguru - Transparency fix */
int32_t ReConfigureCDISurface(USHORT width,USHORT height)
{
    int32_t rc;

#ifdef HDI_IMPLEMENTATION  
    Disconnect();
  
    rc = ConnectSurface(&davinciDriver_osd1, &osd1_p0, width, height, OSD1_P0_INDEX);
    rc = ConnectSurface(&davinciDriver_osd1_offscreen, &osd1_p1, width, height, OSD1_P1_INDEX);
    rc = ConnectSurface(&davinciDriver_osd2, &osd2_p0, width, height, OSD2_P0_INDEX);
    rc = ConnectSurface(&davinciDriver_osd2_offscreen, &osd2_p1, width, height, OSD2_P1_INDEX);
#endif
    rc = ConnectSurface(&davinciDriver_anim, &osd1_anim, width, height, ANIM_INDEX);


#ifndef CDI_IMPLEMENTATION
    /* No still plane is available in cdi implementation */
#ifdef HD_GRAPHICS
    rc = daVinci2D_ConnectStillPlane((int32_t *)&width, (int32_t *)&height);
#endif
#endif

    return ERR_DAVINCI_OK;

}

void SetOsdDirtyBit (void)
{
    CDISurface_generic_updated(osd1_active);
}
static int32_t onscreenPlaneFlip(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDriver *onDriver = NULL,*offDriver = NULL;
    CDISurface *onSurface = NULL,*offSurface=NULL;
    int32_t *tempBmhandle = NULL;  
    onDriver = DavinciPlane_findPlaneDynamicDriver("VISIBLE_SCREEN");
    offDriver = DavinciPlane_findPlaneDynamicDriver("OFF_SCREEN");
    if(onDriver == NULL || offDriver == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, "\n ScreenFlip: onDriver or offDriver is NULL \n"));
        return ERR_DAVINCI_BADPARAM;
    } 
    onSurface = getSurface(onDriver);
    offSurface = getSurface(offDriver);
    if(onSurface == NULL || offSurface == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, "\n ScreenFlip: onSurface or offSurface is NULL \n"));
        return ERR_DAVINCI_BADPARAM;
    } 
    if(onSurface->visible == FALSE || offSurface->visible == TRUE)
    {
        DBG((CVR_ERR, MOD_DV3, "\n ScreenFlip: onSurface->visible is false or offSurface->visible is true \n"));
        return ERR_DAVINCI_BADPARAM;
    } 
    if((onSurface->input.x == offSurface->input.x)&&(onSurface->input.y == offSurface->input.y) && (onSurface->input.w == offSurface->input.w)&& (onSurface->input.h == offSurface->input.h))
    {
        tempBmhandle = onSurface->bmhandle;
        onSurface->bmhandle = offSurface->bmhandle;
        offSurface->bmhandle=tempBmhandle;
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3, "\n ScreenFlip:onscreen and offscreen are not same size \n"));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;
}
