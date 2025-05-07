#define DAVINCI_SINGLEPROCESS_STUBS
#define DAVINCI_GLOB_STUBS
#define CORE_STUBS

#ifdef DAVINCI_SINGLEPROCESS_STUBS
/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciAPI_SingleProcess.c,v 1.21 2005/10/12 07:41:23 dykes Exp $

*************************************************************************** */

#define DAVINCI_DEBUG_TRACE_ERRORS
/* #define DAVINCI_DEBUG_TRACE_CALLS */
/* #define DAVINCI_DEBUG_PROFILE_CALLS */

#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "type.h"

#include "daVinciAPI.h"
#include "daVinciCONFIG.h"
#include "daVinciGLOB.h"
#include "daVinci2D.h"
#include "daVinciWM.h"
#include "daVinciFM.h"
#include "davinciapi_type.h"
#include "daVinciHEAP.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"

#include "daVinciAPI.h"
#include "legacygraphics.h"
#include "corefont.h"
#include "osdobj.h"
/******************************************************************************
 * Local Prototypes
 ******************************************************************************/


typedef struct {
    char    *res_str;
    int      format;
} COLDEPTH;


static void osd_update( void *mem, int size );
static int32_t daVinci3_String_Value_Match (char *str, COLDEPTH *array, int entries);

static const char *daVinci_errors[] = {
    "OK",
    "NOMEM",
    "BADPARAM",
    "BADDRIVER",
    "SCREENSIZE",
    "NOFONT",
    "IMAGE_DECODE",
    "BLIT_ROTATION_NOT_SUPPORTED",
    "BLIT_SOURCE_SIZE_ERROR",
    "BLIT_SCALING_NOT_SUPPORTED",
    "UNIMPLEMENTED",
    "READPOINTER_ALLREADY_SET",
    "NOT_EXCLUSIVE",
    "NO_ACTION",
    "BLOCKED_BY_EXCLUSIVE_APP",
    "BAD_LAYER_CELL_SIZE",
    "BAD_LAYER_SEQUENCE",
    "BAD_WINDOW_HANDLE",
    "GLYPH_TOO_BIG",
    "NOT_SUPPORTED",
    "BUSY",
    "NOACCESS",
    "TOO_MANY_WINDOWS",
    "IS_PAINTING",
    "ILLEGAL_POSITION",
    "ILLEGAL_SIZE",
    "ILLEGAL_RESIZE",
    "WINDOW_AS_SOURCE_ILLEGAL",
    "TOO_MANY_CLIENTS",
};

const char *daVinci3_errorstr(int32_t err)
{
    if(err == ERR_DAVINCI_OK)
        return "OK";
    else if(err == ERR_DAVINCI_FAILED)
        return "FAILED";
    else if(err > ERR_DAVINCI && err <= ERR_DAVINCI_TOO_MANY_CLIENTS)
        return daVinci_errors[err - ERR_DAVINCI];
    return "UNKNOWN";
}

int32_t daVinci3_DrawLine(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2 )
{
    DBG((CVR_API, MOD_DV3, " "));

    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        //status = daVinci2D_DrawLine( (DavinciCanvas*)canvas, x1, y1, x2, y2 );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}


int32_t daVinci3_FontStringWidth(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, uint16_t *string, int32_t *result )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
   //     status = daVinci2D_FontStringWidth( (DavinciFont *)font, string, result );
		if(string == NULL)
		{
			*result = 0;
			return ERR_DAVINCI_BADPARAM;
		}
		*result = strlen(string) * 2;
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_SetFont(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, hDavinciFont font )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
 //       status = daVinci2D_SetFont( (DavinciCanvas *)canvas, (DavinciFont*)font );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_SetTextColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t rgba )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
 //       status = daVinci2D_SetTextColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_SetTextMode(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, uint32_t mode )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
//        status = daVinci2D_SetTextMode( (DavinciCanvas *)canvas, mode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_SetClip(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t w, int32_t h )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
 //       status = daVinci2D_SetClip( (DavinciCanvas *)canvas, x, y, w, h );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_DrawText(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
//        status = daVinci2D_DrawText( (DavinciCanvas*)canvas, string, x, y );
		if( NULL == canvas || string == NULL)
			status = ERR_DAVINCI_BADPARAM;
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

int32_t daVinci3_ResetClipArea( WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
  //      status = daVinci2D_ResetClipArea( (DavinciCanvas *)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}




int32_t daVinci3_SetTextBackColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint32_t rgba )
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
  //      status = daVinci2D_SetTextBackColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}

LGDavinciFont *LGFindFont(CORE_FONT *cf, int pointsize)
{
	LGDavinciFont lgdf;
    LGDavinciFont *df = &df;
    return df;
}

int32_t daVinci3_DrawImage(WINDOW_MANAGER_CLIENT_ID clientID,
                           hDavinciCanvas canvas, uint8_t *data, int32_t len,
                           int32_t x, int32_t y, int32_t w, int32_t h,
                           uint32_t mode)
{
    DBG((CVR_API, MOD_DV3, " "));
    int32_t status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
//        status = daVinci2D_DrawImage(canvas, data, len, x, y, w, h, mode);
		if (canvas == NULL || data == NULL)
			status = ERR_DAVINCI_BADPARAM;
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "    - status:0x%0X", status)); 
    return status;
}
#endif

#ifdef DAVINCI_GLOB_STUBS
/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciGLOB.c,v 1.2 2005/08/17 08:57:56 james Exp $

*************************************************************************** */

#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "daVinciAPI.h"
#include "daVinciGLOB.h"
#include "daVinciCONFIG.h"

/**
 * Currently active client id - who owns the engine lock?
 */
static
WINDOW_MANAGER_CLIENT_ID		current	=	INVALID_WINDOW_MANAGER_CLIENT_ID;

/* Global data associated with each window manager client. Currently only features mask */
static
uint32_t f_WindowManagerClientFeaturesMask[DAVINCI_MAX_CLIENTS];

static OS_EVENT *dv_lock;

/**
 * Initialisation code.
 */
int32_t daVinciGLOB_Boot( void )
{
    int32_t err = ERR_DAVINCI_OK;
    //dv_lock = OSSemCreate(1);
    //if(dv_lock == NULL)
    //{
    //    err = ERR_DAVINCI_FAILED;
    //}
	return err;
}

/**
 * Lock the engine for a given client.
 */
int32_t daVinciGLOB_Lock( WINDOW_MANAGER_CLIENT_ID id )
{
    UBYTE err = OK;
 //   OSSemPend(dv_lock, OS_NO_TIMEOUT, &err);
	//current = id;
	return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

/**
 * Unlock the engine.
 */
int32_t daVinciGLOB_Unlock( void )
{
	//current = INVALID_WINDOW_MANAGER_CLIENT_ID;
 //   OSSemPost(dv_lock);
	return ERR_DAVINCI_OK;
}

/**
 * Who has the engine locked?
 */
WINDOW_MANAGER_CLIENT_ID daVinciGLOB_CurrentClient( void )
{
	return current;
}

/**
 * Update features mask for this window manager client
 */
int32_t daVinciGLOB_SetFeaturesMask( WINDOW_MANAGER_CLIENT_ID id, uint32_t featuresMask )
{
 //   int32_t rc;
 //   if (id < DAVINCI_MAX_CLIENTS)
 //   {
 //       f_WindowManagerClientFeaturesMask[id] = featuresMask;
 //       rc = ERR_DAVINCI_OK;
 //   }
 //   else
 //   {
 //       rc = ERR_DAVINCI_BADPARAM;
 //   }
	//return rc;
	return ERR_DAVINCI_OK;
}

/**
 * Query features mask for current window manager client
 */
uint32_t daVinciGLOB_GetFeaturesMask(void)
{
    //return f_WindowManagerClientFeaturesMask[current];
	return ERR_DAVINCI_OK;
}


#endif

#ifdef CORE_STUBS
 void APIFree(void* ptr)
{
	if(ptr)
		free(ptr);
}
void *APIMalloc(size_t size)
{
	return malloc(size);

}
#endif