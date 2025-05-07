/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: window.c,v 1.11 2005/07/20 09:17:48 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciwm.h"

#include "cdi.h"

#define OPT_ENABLE
#define SPECIAL_ZCASE

extern DavinciDriver davinciDriver_osd2;

static DavinciCanvas *onscreenCanvas;
static DavinciCanvas *zbufferCanvas;

#define ZSTATE_COMPLETE		(1) /* scanline is completely visible */
#define ZSTATE_PARTIAL		(2) /* scanline is partially obscured */
#define ZSTATE_OBSCURED		(3) /* scanline is completely obscured */
#define ZSTATE_HOLE			(4) /* scanline is visible except for a
                                   hole in the middle. holelist stores
                                   left/right visible margins */

typedef struct tagDriverData
{
	COMMON_DRIVER_DATA_FIELDS
	struct tagDriverData	*ddprev, *ddnext;
	int32_t				zvalue;
	BOOLEAN				zfields_uptodate;
	BOOLEAN				zallokay;
	uint8_t				*zstate;
	int32_t				*holelist;
} DriverData;

static DriverData *dd_list		=	NULL;

static
int32_t zchanged(DavinciCanvas *null_pointer)
{
	DriverData *d;
    int			wc = 0;
	int			i;

   	/* Initially reset uptodate flags, and count entries */
	d	= dd_list;
	while (d != NULL)
	{
		d->zfields_uptodate = FALSE;
		wc++;
		d = d->ddnext;
	}

#ifdef SPECIAL_ZCASE
	/* Now some special case processing */
	if (wc == 2)
	{
		DriverData *root, *me;

		if (dd_list->zvalue == 0)
		{
			root = dd_list;
			me = root->ddnext;
		} else {
			me = dd_list;
			root = me->ddnext;
		}

		/* Actual window is visible */
		me->zfields_uptodate = TRUE;
		me->zallokay = TRUE;

		if ((me->x > root->x) || (me->y > root->y) ||
		   ((me->x+me->width-1) < (root->x+root->width-1)) ||
		   ((me->y+me->height-1) < (root->y+root->height-1)))
		{
			/* Root needs a hole */
			root->zfields_uptodate = TRUE;
			root->zallokay = FALSE;

			for (i = 0; i < me->height; i ++)
			{
                DAVINCI_ASSERT(i + me->y < root->height);
				root->zstate[ i+me->y ] = ZSTATE_HOLE;
				root->holelist[((i+me->y)*2)+0] = me->x;
				root->holelist[((i+me->y)*2)+1] = root->width - me->x - me->width;
			}
		} else {
			/* Root completly obscured */
			for (i = 0; i < root->height; i ++)
			{
				root->zstate[i] = ZSTATE_OBSCURED;
			}
			root->zfields_uptodate = TRUE;
			root->zallokay = FALSE;
			me->zfields_uptodate = TRUE;
			me->zallokay = TRUE;
		}

	} else if (wc == 3)
	{
		/* Two windows, maybe both okay, maybe one overlap the other */
		DriverData *low, *high, *root, *tmp;
		int left, right;
		uint8_t state[2];

		root = dd_list;
		low  = root->ddnext;
		high = low->ddnext;

		if (root->zvalue == 0)
		{
		} else if (low->zvalue == 0)
		{
			tmp = low; low = root; root = tmp;
		} else if (high->zvalue == 0)
		{
			tmp = high; high = root; root = tmp;
		}

		if (low->zvalue > high->zvalue)
		{
             low = high; high = low;
		}

		/* High window mark as okay */
		high->zfields_uptodate = TRUE;
		high->zallokay = TRUE;

		low->zfields_uptodate = TRUE;
		low->zallokay = FALSE;

		left = high->x - low->x;
		if (left < 0) left = 0;

		right = (low->x + low->width - 1) - (high->x + high->width - 1);
		if (right < 0) right = 0;

		for (i = 0; i < high->height; i ++)
		{
			int screen_y = high->y + i;
			int low_y = screen_y - low->y;

			if ((low_y < 0) || (low_y > (low->height - 1)))
			{
				/* doesn't intersect */
			} else {
				low->zstate[ low_y ] = ZSTATE_HOLE;
				low->holelist[ (low_y*2)+0 ]		=	left;
				low->holelist[ (low_y*2)+1 ]		=	right;
			}
		}

		/* We need to cut a pair of "holes" in the root window. For
           now we'll just "partialise any scanline */
		root->zfields_uptodate = TRUE;
		root->zallokay = FALSE;


		if ((low->x == 0)  && (low->width == root->width))
            state[0] = ZSTATE_OBSCURED; else state[0] = ZSTATE_PARTIAL;
		if ((high->x == 0) && (high->width == root->width))
            state[1] = ZSTATE_OBSCURED; else state[1] = ZSTATE_PARTIAL;

		for (i = 0; i < root->height; i ++)
		{
			if ((i >= low->y) && (i <= (low->y+low->height-1)))
			{
				root->zstate[i] = state[0];
			} else if ((i >= high->y) && (i <= (high->y+high->height-1)))
			{
				root->zstate[i] = state[1];
			} else {
				root->zstate[i] = ZSTATE_COMPLETE;
			}
		}

	}
#endif
	return ERR_DAVINCI_OK;
}

static
int32_t window_connect(int32_t width, int32_t height)
{
	daVinciWM_GetExclusiveMode();
	daVinci2D_CreateCanvas((uint8_t*)"OSD2", 0, 0,
                           width, height, &onscreenCanvas);
	daVinci2D_CreateCanvas((uint8_t*)"DYNAMIC_MEMORY_PIXEL_256_PALETTE",
                           0, 0, width, height, &zbufferCanvas);
	daVinciWM_ReleaseExclusiveMode();
	return ERR_DAVINCI_OK;
}

static
int32_t window_disconnect(void)
{
	daVinci2D_DestroyCanvas(&onscreenCanvas);
	daVinci2D_DestroyCanvas(&zbufferCanvas);
	return ERR_DAVINCI_OK;
}

static
int32_t bytesPerPixel(void)
{
	return onscreenCanvas->driver->pfBytesPerPixel();
}

static
uint32_t getPixelFormat(void)
{
	return onscreenCanvas->driver->pfGetPixelFormat();
}

static
int32_t create(DavinciCanvas *canvas, int32_t x, int32_t y,
               int32_t width, int32_t height)
{
	DriverData *dd = daVinciHEAP_allocate(sizeof(DriverData),
                                          DAVINCI_HEAP_USER_CANVAS_DRIVER);
	if (dd == NULL)
        return ERR_DAVINCI_NOMEM;

	dd->zstate = daVinciHEAP_allocate(sizeof(uint8_t) * height,
                                      DAVINCI_HEAP_USER_CANVAS_DRIVER);

	if (dd->zstate == NULL)
	{
		daVinciHEAP_free(dd);
		return ERR_DAVINCI_NOMEM;
	}

	dd->holelist = daVinciHEAP_allocate(sizeof(int32_t) * 2 * height,
                                        DAVINCI_HEAP_USER_CANVAS_DRIVER);
	if (dd->holelist == NULL)
	{
		daVinciHEAP_free(dd->zstate);
		daVinciHEAP_free(dd);
		return ERR_DAVINCI_NOMEM;
	}

	dd->x			=	x;
	dd->y			=	y;
	dd->width		=	width;
	dd->height		=	height;
	dd->readCache	=	NULL;
	dd->readLine	=	NULL;
	dd->implementationData = NULL;
	canvas->driverData = (DavinciDriverData*) dd;
	dd->zfields_uptodate = FALSE;

	dd->ddnext 		=	dd_list;
	dd->ddprev		=	NULL;
	dd_list			=	dd;
	if (dd_list->ddnext)
        dd_list->ddnext->ddprev = dd;
	return ERR_DAVINCI_OK;
}

static
int32_t destroy(DavinciCanvas *canvas)
{
	DriverData *dd = (DriverData*)canvas->driverData;

	if (dd->ddprev == NULL)
	{
		dd_list = dd->ddnext;
	} else {
		dd->ddprev->ddnext = dd->ddnext;
	}
	if (dd->ddnext)
        dd->ddnext->ddprev = dd->ddprev;

    daVinciHEAP_free(dd->zstate);
    daVinciHEAP_free(dd->holelist);
    daVinciHEAP_free(canvas->driverData);

	return ERR_DAVINCI_OK;
}

static int32_t
move(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h)
{
    DriverData *dd = (DriverData*)canvas->driverData;

    dd->x = x;
    dd->y = y;
    dd->width = w;
    dd->height = h;
    dd->zstate = daVinciHEAP_reallocate(dd->zstate, h * sizeof(*dd->zstate));
    dd->holelist = daVinciHEAP_reallocate(dd->holelist,
                                          2 * h * sizeof(*dd->holelist));

    return ERR_DAVINCI_OK;
}

static
int32_t lock(DavinciCanvas *canvas)
{
	DriverData *dd = (DriverData*)canvas->driverData;

	daVinci2D_LockCanvas(zbufferCanvas);
	daVinci2D_LockCanvas(onscreenCanvas);

	if (dd->zfields_uptodate == FALSE)
	{
		int32_t yloop, xloop;

        dd->zallokay = TRUE;
        for (yloop = 0; yloop < dd->height; yloop ++)
        {
            int32_t left = 0, middle = 0, middle_vs = 0, middle_hd = 0, right = 0;
            uint8_t *zbuffer;

            zbufferCanvas->driver->pfGetPointer(zbufferCanvas, dd->x, dd->y + yloop, (void**)&zbuffer, zbufferCanvas);

            for (xloop = 0; xloop < dd->width; xloop ++)
            {
                if (zbuffer[xloop] != dd->zvalue)
                {
                    break;
                }
                left++;
            }
            if (xloop != dd->width)
            {
                for (xloop = dd->width-1; xloop > left; xloop--)
                {
                    if (zbuffer[xloop] != dd->zvalue)
                    {
                        break;
                    }
                    right++;
                }
            }
            middle = dd->width - left - right;

            for (xloop = left; xloop < (left+middle); xloop++)
            {
                if (zbuffer[xloop] != dd->zvalue)
                {
                    middle_hd++;
                } else {
                    middle_vs++;
                    break;
                    /* NOTE: This line breaks the comments
                       below, but currently, because I'm only
                       interested in a whole or not, then any
                       count here is valid */
                }
            }

            /* 	left		is the left margin width of visible pixels
             *  right		is the right margin width of visible pixels
             *  middle_hd	number of pixels between any margin which are nonvisible
             *  middle_vs	number of pixels between any margin which are visible
             **/

            if (left == dd->width)
            {
                dd->zstate[yloop] = ZSTATE_COMPLETE;
            } else if ((left == 0) && (right == 0) && (middle_vs == 0))
            {
                dd->zstate[yloop] = ZSTATE_OBSCURED;
                dd->zallokay = FALSE;
            } else {
                /* There are all sorts of states here which
                 *could* be acted upon. For now I'm going to
                 optimise specifically for the case where we
                 have a "hole" where a single popup is in
                 the middle of our area */
                if (middle_vs == 0)
                {
                    dd->zstate[yloop] = ZSTATE_HOLE;
                    dd->holelist[ (yloop*2)+0 ] = left;
                    dd->holelist[ (yloop*2)+1 ] = right;
                } else {
                    dd->zstate[yloop] = ZSTATE_PARTIAL;
                }
                dd->zallokay = FALSE;
            }

            zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
        }
		dd->zfields_uptodate = TRUE;
	}

	return ERR_DAVINCI_OK;
}

static
int32_t unLock(DavinciCanvas *canvas)
{
	daVinci2D_UnlockCanvas(zbufferCanvas);
	daVinci2D_UnlockCanvas(onscreenCanvas);

	return ERR_DAVINCI_OK;
}

static
uint32_t toDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
	return onscreenCanvas->driver->pfToDriverColor(canvas, argb);
}

static
uint32_t fromDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
	return onscreenCanvas->driver->pfToARGBColor(canvas, argb);
}

static
int32_t window_fill2D(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t driverColor)
{
	if ((x & 0x80000000) && (y & 0x80000000) && (width & 0x80000000) && (height & 0x80000000))
	{
		/* Warning! Zbuffer filling entered without lock, do it
		 * yourself if required (atm. we don't require it and indeed
		 * dont want it. Since LOCK performs z calculations for
		 * visible surfaces, and the zbuffer itself is never visible.
		 */
        daVinci2D_LockCanvas(zbufferCanvas);
		zbufferCanvas->driver->pfFill2D(zbufferCanvas, canvas->driverData->x, canvas->driverData->y, canvas->driverData->width, canvas->driverData->height, driverColor);
        daVinci2D_UnlockCanvas(zbufferCanvas);
		((DriverData*)canvas->driverData)->zvalue = driverColor;
	} else {

		DriverData *dd = (DriverData*)canvas->driverData;
#ifdef OPT_ENABLE
		if (dd->zallokay)
		{
			return onscreenCanvas->driver->pfFill2D(onscreenCanvas, x+canvas->driverData->x, y+canvas->driverData->y, width, height, driverColor);
		}
#endif
		x+=canvas->driverData->x;
		y+=canvas->driverData->y;

		switch(onscreenCanvas->driver->pfBytesPerPixel())
		{
		case 1:
			{
				uint32_t i;
				uint8_t *scanline, *zbuffer;
				int32_t zvalue = ((DriverData*)canvas->driverData)->zvalue;
				while (height)
				{
					if (dd->zstate[ y-dd->y ] != ZSTATE_OBSCURED)
					{
						onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
						zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

						for (i = 0; i < width; i ++)
						{
							if (zbuffer[i] == zvalue) scanline[i]=driverColor;
						}

						onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
						zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
					}
					height--; y++;
				}
				break;
			}
		case 2:
			{
				uint32_t i;
				uint16_t *scanline;
				uint32_t zvalue = (uint32_t)((DriverData*)canvas->driverData)->zvalue;
                uint8_t *zbuffer;

				while (height)
				{
					if (dd->zstate[ y-dd->y ] != ZSTATE_OBSCURED)
					{
						onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
						zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

						for (i = 0; i < width; i ++)
						{
							if (zbuffer[i] == zvalue) scanline[i]=driverColor;
						}

						onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
						zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
					}
					height--; y++;
				}
				break;
			}
		case 4:
			{
				uint32_t i;
				uint32_t *scanline;
				uint32_t zvalue = (uint32_t)((DriverData*)canvas->driverData)->zvalue;
                uint8_t *zbuffer;

				while (height)
				{
					if (dd->zstate[ y-dd->y ] != ZSTATE_OBSCURED)
					{
						onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
						zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

						for (i = 0; i < width; i ++)
						{
							if (zbuffer[i] == zvalue) scanline[i]=driverColor;
						}

						onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
						zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
					}
					height--; y++;
				}
				break;
			}
		default:
			DBG((CVR_FRQ, MOD_DV3, "Unhandled: bpp = %d, during window - fill2d\n", onscreenCanvas->driver->pfBytesPerPixel()));
			break;
		}
	}
	return ERR_DAVINCI_OK;
}

static
uint16_t argb8888_to_argb4444(uint32_t argb)
{
	uint16_t rc = ((argb >> 28) & 0x000F) << 12;
	rc = rc | ((argb >> 20) & 0x000F) << 8;
	rc = rc | ((argb >> 12) & 0x000F) << 4;
	rc = rc | ((argb >> 4) & 0x000F);
	return rc;
}

static
int32_t writeScanLine8BPP(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                          void *data, uint32_t dataLen,
                          uint8_t *translationTable, uint32_t *palette,
                          int32_t mode)
{
	DriverData *dd = (DriverData*)canvas->driverData;

	uint8_t		*d		=	(uint8_t*)data;
	uint8_t		*ed		=	d + dataLen;

#ifdef OPT_ENABLE
	if ((dd->zstate[y] == ZSTATE_COMPLETE) || (dd->zallokay))
	{
		return onscreenCanvas->driver->pfWriteScanLine8BPP(onscreenCanvas, x+canvas->driverData->x, y+canvas->driverData->y, data, dataLen, translationTable, palette, mode);
	} else if (dd->zstate[y] == ZSTATE_OBSCURED)
	{
		return ERR_DAVINCI_OK;
	}
#endif

	x+=canvas->driverData->x;
	y+=canvas->driverData->y;

	if (palette != NULL)
	{
		DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: writeScanLine8BPP (Window Driver) cannot deal with custom palette\n"));
        return ERR_DAVINCI_BADPARAM;
	}

	switch(onscreenCanvas->driver->pfBytesPerPixel())
	{
	case 1:
		{
			uint32_t i = 0;
			uint32_t pix;
			uint8_t *scanline, *zbuffer;
			int32_t zvalue = ((DriverData*)canvas->driverData)->zvalue;
			uint8_t *dest;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (translationTable == NULL)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(d[0]);
						if (pix & 0xFF000000) dest[0] = pix;
					}
					i++;
					d++;
					dest++;
				}
			} else {
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[ d[0] ]);
						if (pix & 0xFF000000) dest[0] = pix;
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	case 2:
		{
			uint32_t i = 0;
			uint32_t pix;
			uint16_t *scanline;
			uint16_t zvalue = (uint16_t)((DriverData*)canvas->driverData)->zvalue;
            uint8_t *zbuffer;
			uint16_t *dest;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (translationTable == NULL)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(d[0]);
						if (pix & 0xFF000000)
						{
							dest[0] = argb8888_to_argb4444(pix);
						}
					}
					i++;
					d++;
					dest++;
				}
			} else {
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[ d[0] ]);
						if (pix & 0xFF000000)
						{
							dest[0] = argb8888_to_argb4444(pix);
						}
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	case 4:
		{
			uint32_t i = 0;
			uint32_t pix;
			uint32_t *scanline;
			uint32_t zvalue = (uint32_t)((DriverData*)canvas->driverData)->zvalue;
            uint8_t *zbuffer;
			uint32_t *dest;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (translationTable == NULL)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(d[0]);
						if (pix & 0xFF000000) dest[0] = pix;
					}
					i++;
					d++;
					dest++;
				}
			} else {
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[ d[0] ]);
						if (pix & 0xFF000000) dest[0] = pix;
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	default:
		DBG((CVR_FRQ, MOD_DV3, "Unhandled: bpp = %d, during window - writeScanLine8BPP\n", onscreenCanvas->driver->pfBytesPerPixel()));
		break;
	}

	return ERR_DAVINCI_OK;
}

static
int32_t getPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                   void **result, DavinciCanvas *destCanvas)
{
	return ERR_DAVINCI_WINDOW_AS_SOURCE_ILLEGAL;
}

static
int32_t writebackPointer(DavinciCanvas *canvas)
{
	/* just ignore this - you cannot get a pointer */
	return ERR_DAVINCI_OK;
}

static
int32_t releasePointer(DavinciCanvas *canvas)
{
	/* just ignore this - you cannot get a pointer */
	return ERR_DAVINCI_OK;
}

static
int32_t writeImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                       uint32_t w, void *data, int32_t mode, uint32_t param)
{
	DriverData *dd = (DriverData*)canvas->driverData;

#ifdef OPT_ENABLE
	if ((dd->zstate[y] == ZSTATE_COMPLETE) || (dd->zallokay))
	{
		return onscreenCanvas->driver->pfWriteImageLine(onscreenCanvas, x+canvas->driverData->x, y+canvas->driverData->y, w, data, mode, param);
	} else if (dd->zstate[y] == ZSTATE_OBSCURED)
	{
		return ERR_DAVINCI_OK;
	} else if (dd->zstate[y] == ZSTATE_HOLE)
	{
        int bpp = onscreenCanvas->driver->pfBytesPerPixel();
		int32_t n;

		x+=canvas->driverData->x;

		if (x < dd->holelist[ (y*2)+0 ])
		{
			/* intersect with left */
			n = dd->holelist[ (y*2)+0 ] - x;
			if (n > w) n = w;
			onscreenCanvas->driver->pfWriteImageLine(onscreenCanvas, x, y+canvas->driverData->y, n, data, mode, param);
			x+=n;
			w-=n;
			data = (uint8_t*)data + bpp * n;
		}

		/* skip middle -- the "hole" */
		n = dd->width - dd->holelist[(y*2)+1] - dd->holelist[(y*2)+0];
		if (n > w) n = w;
		x+=n;
		w-=n;
		data = (uint8_t*)data + bpp * n;
		if (w > 0)
		{
			onscreenCanvas->driver->pfWriteImageLine(onscreenCanvas, x, y+canvas->driverData->y, w, data, mode, param);
		}


		return ERR_DAVINCI_OK;
	}
#endif

	x+=canvas->driverData->x;
	y+=canvas->driverData->y;

	switch(onscreenCanvas->driver->pfBytesPerPixel())
	{
	case 1:
		{
			uint32_t i = 0;
			uint8_t *scanline, *zbuffer;
			int32_t zvalue = ((DriverData*)canvas->driverData)->zvalue;
			uint8_t *dest;
			uint8_t *d = (uint8_t*)data;
			uint8_t *ed = d + w;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (mode == WRITEIMAGELINEMODE_COPY)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						dest[0] = d[0];
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] != 0)
						{
							dest[0] = d[0];
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] != 0)
						{
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] != 0)
						{
							dest[0] = d[0];
						} else {
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	case 2:
		{
			uint32_t i = 0;
			uint16_t *scanline;
            uint8_t *zbuffer;
			uint32_t zvalue = (uint32_t)((DriverData*)canvas->driverData)->zvalue;
			uint16_t *dest;
			uint16_t *d = (uint16_t*)data;
			uint16_t *ed = d + w;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (mode == WRITEIMAGELINEMODE_COPY)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						dest[0] = d[0];
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xF000)
						{
							dest[0] = d[0];
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xF000)
						{
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xF000)
						{
							dest[0] = d[0];
						} else {
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	case 4:
		{
			uint32_t i = 0;
			uint32_t *scanline;
            uint8_t *zbuffer;
			uint32_t zvalue = (uint32_t)((DriverData*)canvas->driverData)->zvalue;
			uint32_t *dest;
			uint32_t *d = (uint32_t*)data;
			uint32_t *ed = d + w;

			onscreenCanvas->driver->pfGetPointer(onscreenCanvas, x, y, (void**)&scanline, onscreenCanvas);
			zbufferCanvas->driver->pfGetPointer(zbufferCanvas, x, y, (void**)&zbuffer, zbufferCanvas);

			dest = scanline;

			if (mode == WRITEIMAGELINEMODE_COPY)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						dest[0] = d[0];
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xFF000000)
						{
							dest[0] = d[0];
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xFF000000)
						{
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			} else if (mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR)
			{
				while (d != ed)
				{
					if (zbuffer[i] == zvalue)
					{
						if (d[0] & 0xFF000000)
						{
							dest[0] = d[0];
						} else {
							dest[0] = param;
						}
					}
					i++;
					d++;
					dest++;
				}
			}

			onscreenCanvas->driver->pfWriteBackPointer(onscreenCanvas);
			zbufferCanvas->driver->pfReleasePointer(zbufferCanvas);
		}
		break;
	default:
		DBG((CVR_FRQ, MOD_DV3, "Unhandled: bpp = %d, during window - writeImageLine\n", onscreenCanvas->driver->pfBytesPerPixel()));
		break;
	}

	return ERR_DAVINCI_OK;
}

static
int32_t writeImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t len, void * data, int32_t copyZeros, uint32_t replaceZeroColor)
{
	DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: writeImageLineVertical (Window Driver) not implemented. Windows cannot support sprites\n"));
	return ERR_DAVINCI_FAILED;
}

static
int32_t writeImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w, void * data, int32_t copyZeros, uint32_t replaceZeroColor)
{
	DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: writeImageLineReverse (Window Driver) not implemented. Windows cannot support sprites\n"));
	return ERR_DAVINCI_FAILED;
}

static
int32_t writeImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t len, void * data, int32_t copyZeros, uint32_t replaceZeroColor)
{
	DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: writeImageLineVerticalReverse (Window Driver) not implemented. Windows cannot support sprites\n"));
	return ERR_DAVINCI_FAILED;
}

DavinciDriver davinciDriver_window = {
    (uint8_t*)"WINDOW",
    DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_UNKNOWN, /* TODO: Need to find out the driver type */
    window_connect,                        /* pfConnect */
    window_disconnect,                     /* pfDisconnect */
    bytesPerPixel,                  /* pfBytesPerPixel */
    getPixelFormat,                 /* pfGetPixelFormat */
    NULL,                           /* pfScreenFlip */
    NULL,                           /* pfRegisterPalette */
    create,                         /* pfCreate */
    destroy,                        /* pfDestroy */
    lock,                           /* pfLock */
    unLock,                         /* pfUnlock */
    toDriverColor,                  /* pfToDriverColor */
    fromDriverColor,                /* pfToARGBColor */
    window_fill2D,                  /* pfFill2D */
    writeScanLine8BPP,              /* pfWriteScanLine8BPP */
    getPointer,                     /* pfGetPointer */
    releasePointer,                 /* pfReleasePointer */
    writebackPointer,
    writeImageLine,                 /* pfWriteImageLine */
    writeImageLineVertical,         /* pfWriteImageLineVertical */
    writeImageLineReverse,          /* pfWriteImageLineReverse */
    writeImageLineVerticalReverse,  /* pfWriteImageLineVerticalReverse */
    NULL,                           /* pfEnable */
    NULL,                           /* pfGetEnableStatus */
    NULL,                           /* pfSetMixWeight */
    NULL,                           /* pfGetMixWeight */
    NULL,                           /* pfSetInputWindow */
    NULL,                           /* pfGetInputWindow */
    NULL,                           /* pfSetOutputWindow */
    NULL,                           /* pfGetOutputWindow */
    NULL,                           /* pfGetDimensions */
    zchanged,                       /* pfSync */
    NULL,                           /* pfDecodeIFrame */
    NULL,                           /* pfBlit */
    NULL,                           /* pfAdjustBrightness */
    move,
	NULL,		  					/* pfShadeRect */
};
