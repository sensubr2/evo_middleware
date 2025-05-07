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
*  File Name       : dynamicdriver4444common.c
*  Description     : Contains definition for functions common to dynamicdriverARGB4444,dynamicdriverABGR4444,
                     dynamicdriverRGBA4444....subset of dynamicdriverxxxx4444.
*  Author          : MHC_GRAPHICS
*  Module/Component: Graphics
*  Date            : 24-10-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include "type.h"
#include "davinciapi.h"
#include "davinciheap.h"

#include "davinci2d.h"
#include "dynamic16bitcommon.h"
#include "dynamic4444common.h"

/****************************************************************************************************/
int32_t bytesPerPixel4444(void)
{
	return 2;
}

int32_t create4444(	DavinciCanvas *canvas,
				int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_SCREENSIZE;
    Dynamic16bitDriverData *dd = NULL;

    if ((x >= 0 && y >= 0) && (width >= 0) && (height >= 0))
    {
        /* seems to fit! */
        dd = (Dynamic16bitDriverData*)daVinciHEAP_allocate(sizeof(Dynamic16bitDriverData),
                                                            DAVINCI_HEAP_USER_CANVAS_DRIVER);
        canvas->driverData = (DavinciDriverData*)dd;

        if (canvas->driverData == NULL)
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {

            dd->bmHandle = (uint16_t*)daVinciHEAP_allocateMoveableBlock(height*width*sizeof(uint16_t),
                                                          DAVINCI_HEAP_USER_CANVAS_BITMAP);

            if (dd->bmHandle == NULL)
            {
                daVinciHEAP_free(dd);
                rc = ERR_DAVINCI_NOMEM;
            } else {
                dd->readCache = NULL;
                dd->readLine = NULL;
                dd->getPointerCount = 0;
                dd->lockCount = 0;
                dd->x = 0;   /*x,y coordinates are irrelavent.Since it is dynamic canvas*/
                dd->y = 0;
                dd->width = width;
                dd->height = height;
                dd->referenceCount = 1;
                dd->implementationData = NULL ;

                rc = ERR_DAVINCI_OK;
            }
        }
    }
    return rc;
}

/* ************************************************************************ */

int32_t destroy4444(DavinciCanvas *canvas)
{
    Dynamic16bitDriverData *dd = (Dynamic16bitDriverData *)(canvas->driverData);

    daVinciHEAP_releaseMoveableBlock(dd->bmHandle);

	if (dd->readLine != NULL) daVinciHEAP_free(dd->readLine);

    daVinciHEAP_free(dd);
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */
int32_t swFill2D4444(DavinciCanvas *canvas, int32_t x, int32_t y,
				uint32_t width, uint32_t height, uint32_t color)
{
    uint16_t *address = ((Dynamic16bitDriverData*)(canvas->driverData))->bitmap;
    uint32_t pitch = ((Dynamic16bitDriverData*)(canvas->driverData))->width;
    uint32_t i = 0;

    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;

    address = address + (y*pitch) + x;

    while (height != 0)
    {
    	for (i = 0; i < width; i++) address[i] = color;
    	address += pitch;
    	height--;
    }

    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */
int32_t getPointer4444(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
					void **result, DavinciCanvas *target)
{
	int32_t rc = ERR_DAVINCI_FAILED;
	Dynamic16bitDriverData *dd = NULL;

	dd = (Dynamic16bitDriverData*)canvas->driverData;

	dd->cachePtrX = x;
	dd->cachePtrY = y;

	if ((dd->readLine != NULL) && (dd->readLine != dd->readCache))
	{
		rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
	} else {
		/* Obtain memory pointer to requested scanline */

		dd->readCache = (void *)&dd->bitmap[ (y * dd->width) + x ];

		/* If the pixel encoding is the same as the requested we can set the cache
		   as the read buffer, otherwise we need to malloc() a read buffer and
		   convert the cache to the required pixel format */

		if (canvas->driver->pfGetPixelFormat() == target->driver->pfGetPixelFormat())
		{
			dd->readLine = dd->readCache;
			*result = dd->readLine;
			rc = ERR_DAVINCI_OK;
		} else {
			uint32_t	numpixels	=	dd->width - x;
			uint32_t	size;

			size		=	numpixels * target->driver->pfBytesPerPixel();

			dd->readLine = daVinciHEAP_allocate(size,
								DAVINCI_HEAP_USER_CANVAS_LINE_CACHE);

			if (dd->readLine == NULL)
			{
				rc = ERR_DAVINCI_NOMEM;
				DBG((CVR_ERR, MOD_DV3, "getPointer4444 :No Heap memory\n"));
			} else {
				daVinci2D_DriverHook_pixelEncodingTranslation(canvas, dd->readCache, numpixels,
																target, dd->readLine);
				*result = dd->readLine;
				rc = ERR_DAVINCI_OK;
			}
		}
        dd->getPointerCount++;
	}

	return rc;
}

/* ************************************************************************ */

int32_t writeBackPointer4444(DavinciCanvas *canvas)
{
    /* Only the window manager uses writeback so far - therefore we only need
     * implementation for the visible screen driver */
    DBG((CVR_ERR, MOD_DV3, "Davinci Warning: DynamicRGBA16 WriteBackPointer not implemented\n"));
    return ERR_DAVINCI_FAILED;
}

/* ************************************************************************ */
int32_t releasePointer4444(DavinciCanvas *canvas)
{
	Dynamic16bitDriverData	*dd = (Dynamic16bitDriverData*)canvas->driverData;
	if(dd->getPointerCount == 0)
	{
	    return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
	}
	dd->getPointerCount--;
	if (dd->readLine != NULL && dd->getPointerCount == 0)
	{
		if (dd->readLine != dd->readCache)
		{
			daVinciHEAP_free(dd->readLine);
		}
		dd->readLine = NULL;
	}
	return ERR_DAVINCI_OK;
}

