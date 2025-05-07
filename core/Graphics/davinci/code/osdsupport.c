#include "hdidebug.h"

#include <stdio.h>    /* for CDI debugging */
#include <string.h>   /* memset() */

#include <errno.h>    /* allow access to the errno variable */
#include <fcntl.h>    /* open() O_RDONLY etc */
#include <unistd.h>   /* close() */
#include <stropts.h>  /* ioctl() */
#include <sys/mman.h> /* mmap() msync() */
#include <stdlib.h>   /* malloc() */
#include <stdint.h>   /* uint32_t typedefs etc */
#include <stdbool.h>  /* bool_t */

#include "ucos.h"
#include "hdicore.h" /* driver_sync_sem */
#include "hditype.h"
#include "hdiosd.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "hdievent.h" /* HDI_EV_OSD_FLIP */
#include "blitter.h"
#include "contig_mem.h"
#include "hdistill.h"


/* UNUSED is used to prevent compiler warnings for unused variables */
#define UNUSED(x)    x = x

#define NUM_REAL_HD_OSD_SURFACES     (2) /* CDI OSD (visible) surfaces (in the blender Z-List) */
#define MAX_VIRTUAL_HD_OSD_SURFACES (10) /* Faked up surfaces created in memory - not visible */
#define TOTAL_HD_OSD_SURFACES       (NUM_REAL_HD_OSD_SURFACES + MAX_VIRTUAL_HD_OSD_SURFACES)

#define SD_OSD_ONSCREEN              (0) /* CDI OSD Surface 0 as the ONSCREEN Surface  */
#define SD_OSD_OFFSCREEN             (1) /* CDI OSD Surface 1 as the OFFSCREEN Surface */

#define HD_OSD_SURFACE_0             (0) /* CDI OSD Surface 0 */
#define HD_OSD_SURFACE_1             (1) /* CDI OSD Surface 1 */
#define HD_OSD_VIRTUAL_SURFACE_START (2) /* Reserve 0 and 1 for Real Surfaces */
#define HD_OSD_BB_NOT_LINKED      (0xFF)

#define MAX_LOCAL_SD_OSD_SURFACES   (20) /* SD HDI OSD Areas (sub-sections of a CDI Surface) */

#define PALETTE_ENTRY_FOR_CLEAR (0)

/***********************************************
 * ARGB32 PACKED Palette of Direct TV - UI CLUT
 ***********************************************/
#define PALETTE_SIZE_256 (256)
#define PALETTE_SIZE_16   (16)
#define PALETTE_SIZE_4     (4)

#define BYTES_PER_PIXEL_CLUT8  (1)
#define BYTES_PER_PIXEL_ARGB32 (4)
#define BYTES_PER_PIXEL_ARGB1555 (2)
#define BYTES_PER_PIXEL_RGB565   (2)
#define BYTES_PER_PIXEL_ARGB4444 (2)
#define BYTES_PER_PIXEL_ABGR4444 (2)
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
#define BYTES_PER_PIXEL_RGBA4444 (2)
#endif
#define BYTES_PER_PIXEL_AYUV     (4)

typedef struct
   {
      UBYTE  alpha;
      UBYTE  r;
      UBYTE  g;
      UBYTE  b;
   } alpha_rgb_entry;


HDI_STATUS HDIOSDGetVRAM(UBYTE surface_no,
                         OSD_FORMATS format,
                         USHORT width,
                         USHORT height,
                         HDI_SURFACE_FLAGS surface_f)
{

   HDI_STATUS status = OK;
   printf("**** ALERT::: HDIOSDGetVRAM called - Stubbed now \n");
   return status;

}

HDI_STATUS HDIOSDFreeVRAM(UBYTE surface_no)
{


/* do parameter checking here */
/*
    Need to check:
    surface_no is a valid one
*/
   HDI_STATUS status = OK;
   return status;

}


HDI_STATUS HDIOSDSetSurfacePalette(UBYTE surface_no, OSDYUVCOLOUR *palette_p)
{

   HDI_STATUS result = OK;
   
   printf("**** ALERT::: HDIOSDSetSurfacePalette called - Stubbed now \n");
   return result;

}

HDI_STATUS HDIOSDBlt(HDI_RECT *dest_p,
                     HDI_RECT *source_p,
                     void *colour_p)
{

   HDI_STATUS status = OK;
   printf("**** ALERT::: HDIOSDBlt called - Stubbed now \n");
   return status;
}


/******************************************************************************
* HDI_STATUS HDIOSDRetrieveSurfacelinePointerXt(UBYTE surface_no,
*                                               ULONG line_no,
*                                               void **rpointer)
*
* INPUTS:   ?
* OUTPUTS:  ?
* RETURNS:  HDI status code
* FUNCTION: ?
*
******************************************************************************/
HDI_STATUS HDIOSDRetrieveSurfacelinePointerXt(
                            UBYTE surface_no,
                            ULONG line_no,
                            void **rpointer)
{

   HDI_STATUS status = OK;
   printf("**** ALERT::: HDIOSDRetrieveSurfacelinePointerXt called - Stubbed now \n");
    return status;

}


/******************************************************************************
* HDI_STATUS HDIOSDSetActiveSurfaceXt(DEVICE_NO device,
*                                     UBYTE surface_no,
*                                     BOOLEAN surface,
*                                     BOOLEAN follow_vw)
*
* NOTE: follow_vw is ignored
*       TODO - if follow_vw needs to be implemented, there's
*              a lot of spagetti needed between OSD and Video.
*
* INPUTS:   ?
* OUTPUTS:  ?
* RETURNS:  HDI status code
* FUNCTION: ?
*
******************************************************************************/
HDI_STATUS HDIOSDSetActiveSurfaceXt(DEVICE_NO device,
                      UBYTE surface_no,
                      BOOLEAN surface,
                      BOOLEAN follow_vw)
{

    HDI_STATUS hdi_status = OK;
   printf("**** ALERT::: HDIOSDSetActiveSurfaceXt called - Stubbed now \n");
    return hdi_status;

}

/******************************************************************************
* HDI_STATUS HDIOSDSurfaceFlip(UBYTE old_surface,
*                              UBYTE new_surface,
*                              HDI_OSD_FLIP_TIME  flip_time)
*
* NOTE: flip_time ignored - flip occurs immediately.
*       It is not possible for CDI to wait a number of VSYNCs before
*       flipping.
*
* WARNING: This Flip mechanism - using msync() only works for the
*          Broadcom CDI Drivers. For other CDI Drivers, this may not work !!!
*
*
* INPUTS:   ?
* OUTPUTS:  ?
* RETURNS:  HDI status code
* FUNCTION: ?
*
******************************************************************************/
HDI_STATUS HDIOSDSurfaceFlip(UBYTE old_surface,
                      UBYTE new_surface,
                      HDI_OSD_FLIP_TIME  flip_time)
{

/* do parameter checking here */

   HDI_STATUS status = OK;
   printf("**** ALERT::: HDIOSDSurfaceFlip called - Stubbed now \n");
    return status;

}



/******************************************************************************
* HDI_STATUS HDIHideOSDArea (TAG area_tag)
*
* INPUTS:   area_tag = Tag of area to be hidden
* OUTPUTS:  None
* RETURNS:  HDI status code
* FUNCTION: This allows a previously created OSD area to be hidden.
******************************************************************************/
HDI_STATUS HDIHideOSDArea (TAG area_tag)
{
return FEATURE_NOT_SUPPORTED;


}


/******************************************************************************
* HDI_STATUS HDIShowOSDArea (TAG area_tag)
*
* INPUTS:   area_tag = Tag of area to be shown
* OUTPUTS:  None
* RETURNS:  HDI status code
* FUNCTION: Ths allows a previously created OSD area to be shown.
******************************************************************************/
HDI_STATUS HDIShowOSDArea (TAG area_tag)
{

return FEATURE_NOT_SUPPORTED;

}

HDI_STATUS HDISlideOSDArea( TAG area_tag,
                            BOOLEAN direction_down,
                            USHORT slide_duration )
{


/* do parameter checking here */
    if(area_tag == NULL)
    {
        return PARAMETER_ERROR;
    }
    if ((direction_down != TRUE) && (direction_down != FALSE))
    {
        return PARAMETER_ERROR;
    }

    DBG_MSG(("HDISlideOSDArea(%X) - FEATURE_NOT_SUPPORTED\n",(int)area_tag));

    return FEATURE_NOT_SUPPORTED;

}

/******************************************************************************
* HDI_STATUS HDIFadeOSDArea(TAG area_tag,
*                           BOOLEAN fade_out
*                           USHORT fade_duration )
*
* INPUTS:   area_tag = Tag of area to be faded in our out
*           fade_out = TRUE to fade the area out, FALSE to fade the area in
*           fade_duration = Dration (in units of 10 ms) to complete the fade
* OUTPUTS:  None
* RETURNS:  HDI status code
* FUNCTION: This allows the core to gradually fade an OSD area or out of view
*           by mixing it with the other planes behine the OSD plan.
******************************************************************************/
HDI_STATUS HDIFadeOSDArea( TAG area_tag,
                           BOOLEAN fade_out,
                           USHORT fade_duration )
{

/* do parameter checking here */
    if(area_tag == NULL)
    {
        return PARAMETER_ERROR;
    }
    if ((fade_out != TRUE) && (fade_out != FALSE))
    {
        return PARAMETER_ERROR;
    }

    DBG_MSG(("HDIFadeOSDArea(%X) - FEATURE NOT SUPPORTED\n",(int)area_tag));

    return FEATURE_NOT_SUPPORTED;
}

/******************************************************************************
* HDI_STATUS HDIOSDDisplay (BOOLEAN display_OSD)
*
* INPUTS:   display_OSD = Indicates whether or not OSD should be displayed
* OUTPUTS:  None
* RETURNS:  HDI status code
* FUNCTION: This alows the core to globally turn the OSD on or off.
******************************************************************************/
HDI_STATUS HDIOSDDisplay (BOOLEAN display_OSD)
{

    return FEATURE_NOT_SUPPORTED;
}


HDI_STATUS HDIDecodeToStillXt (DEVICE_NO decoder,
                            STILL_PLANE_PAGES page_id,
                            USHORT  x_offset,
                            USHORT  y_offset)
{
    HDI_STATUS result = OK;
    return result;
}
